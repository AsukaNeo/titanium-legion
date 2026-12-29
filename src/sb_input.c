/*
 * The Steel Battalion controller, played on a pad and a keyboard.
 *
 * The toolkit plugs a Steel Battalion controller into the first port
 * (RECOMP_USB_SB=0) and asks this file for its 26-byte report on every poll
 * (g_xbox_sb_input_hook). The report layout is in docs/controller.md; the
 * button numbers are the controller's bit order, 0-38 from byte 2.
 *
 * The pad does what you do in a fight: aim, turn, pedals, weapons, gears.
 * The left stick's Y and the arrow keys are the sight-change stick, which
 * is also what moves the game's menus.
 * Holding RB turns the right stick into the sight-change stick and the face
 * buttons into chaff, extinguisher, night scope and override. The keyboard
 * does the rest, the panel you work through before a sortie: hatch,
 * ignition, start, the five toggle switches, comms, the tuner and eject.
 *
 * Start is also "the next start-up step": it works whichever control the
 * game is blinking for (guide_update), so the start-up can be done from the
 * pad alone, and held at the diagnostics bars it presses when they are all
 * past the marker. Tab or RB+Back shows the controls (sb_help.c), F9 or
 * RB+Start the pilot view, F8 turns the prompts on or off until the next run.
 *
 * That is the classic layout. The simple one, Easy Pilot (the default; on the
 * title card, in the F10 settings, F7 or TL_CONTROLS=classic for the other),
 * changes the pad once the engine runs:
 * the left stick walks, with the gears following its travel, and pulled back
 * brakes and then reverses (drive); RT and LT are Main Weapon and Lock On, A
 * is Fire. Easy Pilot brings the prompts with it, and off takes them away.
 * Menus and the start-up keep the classic layout, since the game's
 * menus want the sight-change stick and Main Weapon.
 *
 * The original controller (sb_usb.c) takes over from the pad while it is
 * connected: its report goes to the game as it came, and the pad layouts
 * above are out of the way. The keyboard goes on working beside it.
 *
 * Keys come from the game's window (xbox_FramebufferKeyDown), so they only
 * count while it has the focus. The pad is read with XInput directly, not
 * through the toolkit's pad layer, which would fold the keyboard in as a
 * gamepad on top.
 *
 * TL_SB_SCRIPT drives it without anyone at it, for scripted runs:
 * "<ms>:<control>[+<control>...][:<hold ms>],...", with times from the first
 * report, buttons as bit numbers and the levers by name (see
 * script_token): TL_SB_SCRIPT=20000:0 presses Main Weapon 20 s in, and
 * TL_SB_SCRIPT=@file reads the same from a file.
 */
#include <windows.h>
#include <xinput.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sb_input.h"
#include "sb_usb.h"
#include "fb_game.h"                /* xboxrecomp src/video: the Controls rows */
#include "fb_ui.h"                  /* UI_PAD_* */

extern void (*g_xbox_sb_input_hook)(int pad, uint8_t *report);
extern void (*g_xbox_sb_lamps_hook)(int pad, const uint8_t *lamps, int n);
extern int xbox_FramebufferKeyDown(int vk);
extern void recomp_exit_hook_set(void (*fn)(const char *why));

#define USB_SB_REPORT_IN 26         /* xboxrecomp src/usb/usb_gamepad.h */

/* ---- what the controller is doing ------------------------------------- */

/* The controls that stay where you leave them: the gear lever (-1 R, 0 N,
 * 1-5), the tuner dial and the five toggle switches. */
static int s_gear;
static int s_tuner;
static int s_toggle[5];
static int s_real;                  /* the original controller is connected */

static void set_bit(uint8_t *report, int bit)
{
    report[2 + bit / 8] |= (uint8_t)(1u << (bit % 8));
}

static void put16(uint8_t *report, int at, unsigned v)
{
    report[at] = (uint8_t)(v & 0xFF);
    report[at + 1] = (uint8_t)(v >> 8);
}

/* A press, not a hold: true on the poll the control goes down. */
static int edge(int id, int down)
{
    static uint8_t was[64];
    int pressed = down && !was[id];
    was[id] = (uint8_t)(down != 0);
    return pressed;
}

static int key(int vk)
{
    return xbox_FramebufferKeyDown(vk);
}

/* A stick axis with a dead zone, as -127..127. */
static int stick(SHORT v)
{
    int x = v / 256;
    if (x > -31 && x < 31)
        return 0;
    return x < -127 ? -127 : x;
}

/* The aiming lever on a thumbstick. The original is a flight stick with a
 * hand's worth of travel; a thumbstick has a fraction of that, so the same
 * mapping is either too twitchy for a small correction or too slow to swing
 * round. So:
 * - the dead zone is round and small (both axes together), not a quarter of
 *   each axis, so a diagonal starts where a straight push does;
 * - the stick's distance past it is squared, so a small move is a small
 *   correction, and reaches [controls] aim_sensitivity percent of the lever
 *   at the edge;
 * - with [controls] aim_acceleration on (the default), holding the stick at
 *   its edge ramps that up to the whole lever after a moment, for a fast
 *   turn the short travel can't give.
 * [controls] look: standard (the default) aims up with the stick pushed up;
 * flight is the game's own, like the lever, up to aim down. */
enum { LOOK_FLIGHT, LOOK_STANDARD };
static int s_look = LOOK_STANDARD;
static int s_aim_percent = 70;
static int s_aim_accel = 1;

#define AIM_DEAD       0.12f    /* of full travel, round */
#define AIM_EDGE       0.92f    /* from here the stick is at its edge */
#define AIM_RAMP_WAIT  150      /* ms at the edge before the ramp starts */
#define AIM_RAMP_MS    450      /* and to the whole lever */

static void stick_aim(SHORT sx, SHORT sy, DWORD now, int *ax, int *ay)
{
    static DWORD edge_since;
    float x = (float)sx / 32767.0f, y = (float)sy / 32767.0f;
    float m = sqrtf(x * x + y * y), t, scale, out;

    if (m <= AIM_DEAD) {
        *ax = *ay = 0;
        edge_since = 0;
        return;
    }
    if (m > 1.0f)
        m = 1.0f;
    t = (m - AIM_DEAD) / (1.0f - AIM_DEAD);
    scale = (float)s_aim_percent / 100.0f;
    if (s_aim_accel && m >= AIM_EDGE) {
        if (!edge_since)
            edge_since = now ? now : 1;
        else if (now - edge_since > AIM_RAMP_WAIT) {
            float r = (float)(now - edge_since - AIM_RAMP_WAIT) / AIM_RAMP_MS;
            scale += (1.0f - scale) * (r > 1.0f ? 1.0f : r);
        }
    } else {
        edge_since = 0;
    }
    out = t * t * scale * 127.0f / sqrtf(x * x + y * y);
    *ax = (int)(x * out + (x < 0 ? -0.5f : 0.5f));
    *ay = (int)(y * out + (y < 0 ? -0.5f : 0.5f));
    *ax = *ax > 127 ? 127 : *ax < -127 ? -127 : *ax;
    *ay = *ay > 127 ? 127 : *ay < -127 ? -127 : *ay;
}

/* ---- scripted presses -------------------------------------------------- */

/* A step holds buttons and may also push levers: AXP AXN AYP AYN (aiming
 * lever), ROTP ROTN (rotation lever), SXP SXN SYP SYN (sight change) to
 * full travel (P the positive end), DRP DRN the simple layout's left stick,
 * RT LT its triggers, PL PM PR (left, middle, right pedal) to the floor. GR GN G1-G5
 * put the gear lever there and T<n> turns the tuner to n; both stay. */
enum { AX_AIM_X, AX_AIM_Y, AX_ROT, AX_SIGHT_X, AX_SIGHT_Y, AX_DRIVE, AX_COUNT };

typedef struct {
    uint64_t bits;
    int8_t axis[AX_COUNT];
    uint8_t pedals;                 /* 1 left, 2 middle, 4 right */
    uint8_t step, view, card;       /* STEP VIEW CARD: Start, F9, RB+Back */
    uint8_t rt, lt;                 /* RT LT: the triggers, full */
} ScriptOut;

#define SCRIPT_MAX 256
static struct {
    DWORD at, hold;
    ScriptOut out;
    int gear, tuner;                /* 99: leave alone */
    int announced;
} s_script[SCRIPT_MAX];
static int s_script_len = -1;

static int script_token(const char *p, size_t n, int k)
{
    static const struct { const char *name; int axis, dir; } ax[] = {
        {"AXP", AX_AIM_X, 1}, {"AXN", AX_AIM_X, -1}, {"AYP", AX_AIM_Y, 1},
        {"AYN", AX_AIM_Y, -1}, {"ROTP", AX_ROT, 1}, {"ROTN", AX_ROT, -1},
        {"SXP", AX_SIGHT_X, 1}, {"SXN", AX_SIGHT_X, -1},
        {"SYP", AX_SIGHT_Y, 1}, {"SYN", AX_SIGHT_Y, -1},
        {"DRP", AX_DRIVE, 1}, {"DRN", AX_DRIVE, -1},
    };
    size_t i;
    if (n == 4 && !_strnicmp(p, "STEP", 4)) { s_script[k].out.step = 1; return 1; }
    if (n == 4 && !_strnicmp(p, "VIEW", 4)) { s_script[k].out.view = 1; return 1; }
    if (n == 4 && !_strnicmp(p, "CARD", 4)) { s_script[k].out.card = 1; return 1; }
    if (n == 2 && !_strnicmp(p, "RT", 2)) { s_script[k].out.rt = 1; return 1; }
    if (n == 2 && !_strnicmp(p, "LT", 2)) { s_script[k].out.lt = 1; return 1; }
    if (n && p[0] >= '0' && p[0] <= '9') {
        unsigned long b = strtoul(p, NULL, 10);
        if (b < 39)
            s_script[k].out.bits |= 1ull << b;
        return b < 39;
    }
    for (i = 0; i < sizeof ax / sizeof ax[0]; i++)
        if (strlen(ax[i].name) == n && !_strnicmp(ax[i].name, p, n)) {
            s_script[k].out.axis[ax[i].axis] = (int8_t)(127 * ax[i].dir);
            return 1;
        }
    if (n == 2 && (p[0] == 'P' || p[0] == 'p')) {
        const char *w = strchr("LMR", p[1] & ~0x20);
        if (w) {
            s_script[k].out.pedals |= (uint8_t)(1u << (w - "LMR"));
            return 1;
        }
    }
    if (n == 2 && (p[0] == 'G' || p[0] == 'g')) {
        char c = (char)(p[1] & ~0x20);
        if (c == 'R') { s_script[k].gear = -1; return 1; }
        if (c == 'N') { s_script[k].gear = 0; return 1; }
        if (p[1] >= '1' && p[1] <= '5') { s_script[k].gear = p[1] - '0'; return 1; }
    }
    if (n >= 2 && (p[0] == 'T' || p[0] == 't')) {
        s_script[k].tuner = atoi(p + 1) & 15;
        return 1;
    }
    return 0;
}

/* Append the steps in `p` ("<ms>:<controls>[:<hold>],..."). */
static void script_parse(const char *p)
{
    while (p && *p && s_script_len < SCRIPT_MAX) {
        char *end;
        int k = s_script_len;
        DWORD at;
        while (*p == ',' || *p == ' ' || *p == '\r' || *p == '\n')
            p++;
        if (!*p)
            break;
        at = strtoul(p, &end, 0);
        if (end == p || *end != ':')
            break;
        memset(&s_script[k], 0, sizeof s_script[k]);
        s_script[k].at = at;
        s_script[k].hold = 150;
        s_script[k].gear = s_script[k].tuner = 99;
        p = end;
        do {
            size_t n;
            p++;
            n = strcspn(p, "+:, \r\n");
            if (!script_token(p, n, k))
                fprintf(stderr, "  [SB] script: unknown control \"%.*s\"\n", (int)n, p);
            p += n;
        } while (*p == '+');
        if (*p == ':') {
            s_script[k].hold = strtoul(p + 1, &end, 0);
            p = end;
        }
        s_script_len++;
    }
}

static void script_load(void)
{
    const char *p = getenv("TL_SB_SCRIPT");
    char buf[8192];
    s_script_len = 0;
    if (p && p[0] == '@') {                     /* @file: the same, from a file */
        FILE *f = fopen(p + 1, "rb");
        size_t n = f ? fread(buf, 1, sizeof buf - 1, f) : 0;
        if (f)
            fclose(f);
        buf[n] = 0;
        p = buf;
    }
    script_parse(p);
    if (s_script_len)
        fprintf(stderr, "  [SB] script of %d step(s)\n", s_script_len);
}

/* TL_SB_LIVE=<file>: each line appended to the file while the game runs --
 * "<controls>[:<hold>]", no time -- is pressed as soon as it is read, one
 * line after another with 200 ms between. Look at a screenshot, append a
 * press, look again. */
static void script_live(DWORD t)
{
    static const char *path;
    static int checked;
    static long consumed;
    static DWORD last_poll, next_free;
    static char pending[256];
    static size_t npending;
    FILE *f;
    int c;

    if (!checked) {
        checked = 1;
        path = getenv("TL_SB_LIVE");
        if (path && *path)
            fprintf(stderr, "  [SB] live input from %s\n", path);
    }
    if (!path || !*path || (last_poll && t - last_poll < 50))
        return;
    last_poll = t;
    if (!(f = fopen(path, "rb")))
        return;
    if (fseek(f, consumed, SEEK_SET) == 0) {
        while ((c = fgetc(f)) != EOF) {
            consumed++;
            if (c != '\n' && c != '\r') {
                if (npending < sizeof pending - 1)
                    pending[npending++] = (char)c;
                continue;
            }
            if (!npending)
                continue;
            {
                char line[300];
                DWORD at = t > next_free ? t : next_free;
                int i, n = 0;
                pending[npending] = 0;
                npending = 0;
                /* "CLEAR": let go of everything held, toggles included. */
                if (!_stricmp(pending, "CLEAR")) {
                    s_script_len = 0;
                    next_free = t;
                    fprintf(stderr, "  [SB] live CLEAR at t=%lu ms\n", (unsigned long)t);
                    continue;
                }
                /* Make room: finished steps go. */
                for (i = 0; i < s_script_len; i++)
                    if (t < s_script[i].at + s_script[i].hold)
                        s_script[n++] = s_script[i];
                s_script_len = n;
                snprintf(line, sizeof line, "%lu:%s", (unsigned long)at, pending);
                script_parse(line);
                /* The next line waits for this one's press, but a long hold
                 * is a latch (a toggle switch left on): it holds up the
                 * queue for a second, not for its whole length. */
                if (s_script_len > n) {
                    DWORD hold = s_script[s_script_len - 1].hold;
                    next_free = at + (hold < 1000 ? hold : 1000) + 200;
                }
                fprintf(stderr, "  [SB] live \"%s\" at t=%lu ms\n", pending,
                        (unsigned long)at);
            }
        }
    }
    fclose(f);
}

static void script_apply(ScriptOut *o)
{
    static DWORD t0;
    DWORD t;
    int i, a;

    memset(o, 0, sizeof *o);
    if (s_script_len < 0)
        script_load();
    if (!t0)
        t0 = GetTickCount();
    t = GetTickCount() - t0;
    script_live(t);
    for (i = 0; i < s_script_len; i++) {
        if (t < s_script[i].at || t >= s_script[i].at + s_script[i].hold)
            continue;
        if (!s_script[i].announced) {
            s_script[i].announced = 1;
            fprintf(stderr, "  [SB] t=%lu ms step %d: buttons %llX\n",
                    (unsigned long)t, i, (unsigned long long)s_script[i].out.bits);
            if (s_script[i].gear != 99)
                s_gear = s_script[i].gear;
            if (s_script[i].tuner != 99)
                s_tuner = s_script[i].tuner;
        }
        o->bits |= s_script[i].out.bits;
        o->pedals |= s_script[i].out.pedals;
        o->step |= s_script[i].out.step;
        o->view |= s_script[i].out.view;
        o->card |= s_script[i].out.card;
        o->rt |= s_script[i].out.rt;
        o->lt |= s_script[i].out.lt;
        for (a = 0; a < AX_COUNT; a++)
            if (s_script[i].out.axis[a])
                o->axis[a] = s_script[i].out.axis[a];
    }
}

/* ---- the start-up guide ------------------------------------------------- */

/* Guest addresses: the mode flag (0 in a mission, not in menus), the
 * diagnostics bars, their marker. */
#define G_MODE   0x3B9400
#define G_RUNNING 0x358660    /* set while the mech is running, cleared by a load */
#define G_BARS   0x55D8DC
#define G_MARKER 0x55D984

/* The part of the 640x480 frame that is the main monitor's window, for the
 * pilot view. */
#define VIEW_X 105.0f
#define VIEW_Y 59.0f
#define VIEW_W 430.0f
#define VIEW_H 242.0f

extern void xbox_FramebufferSetCrop(float x, float y, float w, float h);
extern void xbox_FramebufferSetAspect(float aspect);
extern int xbox_FramebufferWindowWidescreen(void);

/* ---- the view ----------------------------------------------------------------
 * Widescreen: the cockpit is a 3D model drawn by one camera (its matrix built
 * from 0x0002D302), and the windshield's HUD and the monitors are part of it.
 * With [display] widescreen that camera widens to COCKPIT_WIDE, as far as the
 * model reaches: at 16:9 its edges run out and the pieces behind them float.
 * The frame is shown at that shape, so the window keeps a thin pillarbox at
 * 16:9. Menus, briefings and films are 2D or their own 4:3 cameras, and are
 * shown at 4:3 rather than stretched.
 *
 * The outside view: the battlefield is drawn by two square cameras (0x00041FE7,
 * 0x000420AF) into a texture on the main monitor, so the windshield shows the
 * same slice of the world at any window shape. The Outside view setting widens
 * their field of view, so more of the battlefield fits the same windshield. */
#define COCKPIT_CAM   0x0002D302u
#define COCKPIT_WIDE  1.5f

static int s_outside_fov;               /* percent wider, 0 = the game's */
/* Cockpit zoom: the frame shown this many hundredths larger around the main
 * monitor, the cockpit's edges going off-screen. Free: it is only where the
 * presenter puts the frame. 100 = the whole cockpit. */
static int s_zoom = 100;
#define ZOOM_CX 320.0f
#define ZOOM_CY 200.0f                  /* a little below the monitor's middle, for the dials */
static volatile int s_cockpit_wide;     /* the cockpit camera was widened */
/* Windshield spread: the frame is shown wider than the cockpit camera's 1.5
 * (up to the window's 16:9), and the toolkit bends the cockpit pass sideways
 * (xbox_GpuSetScreenWarp) so the side panels keep their shape and move out into
 * that room while the middle, the windshield and the monitors above and below
 * it, widens to fill the gap. The outside cameras widen by the same amount, so
 * the battlefield is not stretched: more of it shows. SPREAD_A is the
 * windshield's half-width in the cockpit camera's clip x. 0 = off. */
static int s_spread = 178;              /* hundredths of the shown aspect, 0 = off; Full by default */
#define SPREAD_A 0.6f
/* The bend for a spread: m keeps the side panels' shape once the frame is
 * shown at f instead of 1.5, k widens the middle so the edges still meet, and
 * the windshield ends up k * f / 1.5 wider on screen. */
extern volatile float tl_window_aspect;    /* sb_help.c */

/* The shape the spread shows the frame at: the setting's, but no wider than
 * the window, so a 16:10 window keeps the side panels in view. */
static float spread_shown(void)
{
    float f = (float)s_spread / 100.0f, wa = tl_window_aspect;
    if (wa > 0.0f && wa < f)
        f = wa;
    return f < COCKPIT_WIDE ? COCKPIT_WIDE : f;
}

static void spread_params(float *k, float *m, float *stretch)
{
    float f = spread_shown();
    *m = COCKPIT_WIDE / f;
    *k = (1.0f - (1.0f - SPREAD_A) * *m) / SPREAD_A;
    *stretch = *k * f / COCKPIT_WIDE;
}
extern void xbox_GpuSetScreenWarp(int on, uint32_t w, uint32_t h, float a, float k, float m);

void tl_view_camera(uint32_t ret, float *fovy, float *aspect)
{
    if (ret == COCKPIT_CAM && *aspect > 1.32f && *aspect < 1.34f) {
        s_cockpit_wide = xbox_FramebufferWindowWidescreen() != 0;
        if (s_cockpit_wide)
            *aspect = COCKPIT_WIDE;
    }
    if ((ret == 0x00041FE7u || ret == 0x000420AFu) && *aspect > 0.99f && *aspect < 1.01f
            && s_outside_fov > 0)
        *fovy = 2.0f * atanf(tanf(*fovy * 0.5f) * (1.0f + (float)s_outside_fov / 100.0f));
    /* built once per sortie: widened by the setting, so the world isn't
     * stretched by the spread (from the next sortie, like Outside view) */
    if ((ret == 0x00041FE7u || ret == 0x000420AFu) && *aspect > 0.99f && *aspect < 1.01f
            && s_spread > 0 && xbox_FramebufferWindowWidescreen()) {
        float k, m, stretch;
        spread_params(&k, &m, &stretch);
        *aspect *= stretch;
    }
}

static TlSbGuide s_guide = { TL_STEP_NONE, 0, -1, 0, 1, 0 };
static DWORD s_lamp_seen[40];       /* when each lamp last changed brightness */
static uint8_t s_lamp_last[40];
static enum {
    S_OUTSIDE, S_HATCH, S_IGNITION, S_SWITCHES, S_BOOTING, S_START,
    S_ENGINE, S_RUNNING
} s_stage;
static int s_accelerated, s_engine_fired, s_engine_tried, s_start_pressed;
static unsigned s_flipped;          /* switches turned on during the checklist */
static int s_auto_flip;             /* Start flipping them: next one, or 0 */
static DWORD s_auto_at;

const TlSbGuide *tl_sb_guide(void)
{
    return &s_guide;
}

static const uint8_t *guest(void)
{
    extern ptrdiff_t g_xbox_mem_offset;
    return (const uint8_t *)g_xbox_mem_offset;
}

/* Testing only: TL_TEST_MISSION=n keeps the pilot's mission number at n every
 * frame (recomp_manual.c sets it once more at the sortie start), so later
 * missions can be checked without playing through. It has to hold all the
 * way: the game reloads the pilot (mission number and all) before a sortie
 * and loads the map files from that number, so letting go at the first
 * sortie start put the tutorial map's ground under the chosen mission's
 * stage. Not for players. */
static void test_mission(void)
{
    static int m = -2;
    if (m == -2) {
        const char *e = getenv("TL_TEST_MISSION");
        m = e && *e ? atoi(e) : -1;
    }
    if (m >= 0)
        *(uint16_t *)(guest() + 0x3B90E0) = (uint16_t)m;
}

/* Blinking now: it changed in the last second and is still lit. */
static int lamp_asking(int lamp, DWORD now)
{
    return s_lamp_seen[lamp] && now - s_lamp_seen[lamp] < 1000 && tl_sb_lamp(lamp);
}

static float bars_min(float *marker)
{
    const uint8_t *m = guest();
    float b[5], low;
    int i;
    memcpy(b, m + G_BARS, sizeof b);
    memcpy(marker, m + G_MARKER, sizeof *marker);
    low = b[0];
    for (i = 1; i < 5; i++)
        if (b[i] < low)
            low = b[i];
    return low;
}

/* The start-up only goes forwards: the lamps run across the whole panel while
 * the systems boot, so a lamp alone at some moment means nothing unless it is
 * the one due next. A menu starts it over. */
static void guide_update(DWORD now)
{
    static DWORD ask_until;
    static int ask_held = -1;
    static DWORD hot_since;
    float marker, low;
    int i, asking = 0, only = -1;

    for (i = 0; i < 40; i++) {
        int v = tl_sb_lamp(i);
        if (v != s_lamp_last[i]) {
            s_lamp_last[i] = (uint8_t)v;
            s_lamp_seen[i] = now;
        }
    }
    /* The gear lamps (30 up) only say where the lever is. */
    for (i = 0; i < 30; i++)
        if (lamp_asking(i, now)) {
            asking++;
            only = i;
        }

    if (*(const uint32_t *)(guest() + G_MODE) != 0) {
        s_stage = S_OUTSIDE;
        s_accelerated = s_engine_tried = s_start_pressed = 0;
        s_flipped = 0;
        s_auto_flip = 0;
        ask_held = -1;
    }
    low = bars_min(&marker);

    switch (s_stage) {
    case S_OUTSIDE:
        if (*(const uint32_t *)(guest() + G_MODE) == 0 && asking == 1 && only == 1) {
            /* A new sortie starts in a cold cockpit, as the first one of a
             * run does: not with the last one's gear and switches. */
            s_stage = S_HATCH;
            s_gear = 0;
            memset(s_toggle, 0, sizeof s_toggle);
            hot_since = 0;
        } else if (*(const uint32_t *)(guest() + G_MODE) == 0
                   && *(const uint32_t *)(guest() + G_RUNNING) != 0) {
            /* A sortie that starts with the mech already running (the
             * airdrop of mission 19): no hatch, no start-up, just the
             * cockpit once the intro is over. */
            if (!hot_since)
                hot_since = now ? now : 1;
            else if (now - hot_since > 500) {
                s_stage = S_RUNNING;
                s_gear = 0;
                memset(s_toggle, 0, sizeof s_toggle);
                hot_since = 0;
                fprintf(stderr, "  [SB] sortie started running\n");
            }
        } else
            hot_since = 0;
        break;
    case S_HATCH:
        if (asking == 1 && only == 2)
            s_stage = S_IGNITION;
        break;
    case S_IGNITION:
        if (now - s_lamp_seen[2] > 1500 && !tl_sb_lamp(2)) {
            s_stage = S_SWITCHES;
            s_flipped = 0;
        }
        break;
    case S_SWITCHES:
        /* The lamps start to run across the panel. One of the first four
         * alone is something else: eject lit lamp 0 here, and the guide
         * stopped prompting with the checklist still up. */
        if (asking > 1 || (asking && only > 3))
            s_stage = S_BOOTING;
        break;
    case S_BOOTING:
        if (asking == 1 && only == 3)
            s_stage = S_START;
        break;
    case S_START:
        /* The Start lamp blinks on through the diagnostics, so the bars are
         * what says the first press is over. */
        if (s_start_pressed && marker > 0.3f && low < 0.99f)
            s_stage = S_ENGINE;
        break;
    case S_ENGINE:
        if (s_engine_tried && low >= 0.99f)
            s_stage = S_RUNNING;
        break;
    default:
        break;
    }

    s_guide.step = s_stage == S_HATCH ? TL_STEP_HATCH
                 : s_stage == S_IGNITION ? TL_STEP_IGNITION
                 : s_stage == S_SWITCHES ? TL_STEP_SWITCHES
                 : s_stage == S_START ? TL_STEP_START
                 : s_stage == S_ENGINE ? TL_STEP_ENGINE
                 : s_stage == S_RUNNING && !s_accelerated
                     ? (s_gear < 1 && (s_guide.classic || s_real) ? TL_STEP_SHIFT : TL_STEP_ACCELERATE)
                 : TL_STEP_NONE;

    /* In a fight, one or two lamps blinking is the game asking; the whole
     * panel flashing is an alarm. A lamp fades out between blinks, so the
     * prompt stays up a moment. */
    if (s_stage == S_RUNNING && s_accelerated && asking >= 1 && asking <= 2
        && (only == 0 || only > 3)) {
        ask_held = only;
        ask_until = now + 1500;
    } else if (now > ask_until) {
        ask_held = -1;
    }
    s_guide.ask_lamp = ask_held;
    {
        int n = 0;
        for (i = 0; i < 5; i++)
            n += (s_flipped >> i) & 1;
        s_guide.switches = n;
        {
            static int shown = -1, shown_stage = -1;
            if (s_guide.step != shown || s_stage != shown_stage) {
                shown = s_guide.step;
                shown_stage = s_stage;
                fprintf(stderr, "  [SB] guide stage %d step %d\n", s_stage, shown);
            }
        }
    }
}

/* Start: the control the game is waiting for, or Start itself. Returns the
 * button to press this poll, or -1. */
static int step_button(int start_down, DWORD now)
{
    static int held;
    int pressed = start_down && !held;
    float marker;

    held = start_down;
    switch (s_guide.step) {
    case TL_STEP_HATCH:
        return start_down ? SB_HATCH : -1;
    case TL_STEP_IGNITION:
        return start_down ? SB_IGNITION : -1;
    case TL_STEP_SWITCHES:
        if (pressed && !s_auto_flip && !s_real) {   /* its switches are real */
            s_auto_flip = 1;
            s_auto_at = now;
        }
        return -1;
    case TL_STEP_ENGINE:
        /* Neutral, and only when all five are past the marker. */
        if (!start_down) {
            s_engine_fired = 0;
            return -1;
        }
        s_gear = 0;
        s_engine_tried = 1;
        if (!s_engine_fired && bars_min(&marker) > marker + 0.03f)
            s_engine_fired = 1;
        return s_engine_fired ? SB_START : -1;
    default:
        s_engine_fired = 0;
        if (start_down && s_guide.step == TL_STEP_START)
            s_start_pressed = 1;
        return start_down ? SB_START : -1;
    }
}

/* Start's run through the switches: an already-on one goes off first, since
 * only flipping one on during the checklist counts. */
static void auto_flip(DWORD now)
{
    int k;
    if (!s_auto_flip || now - s_auto_at < 250)
        return;
    s_auto_at = now;
    k = s_auto_flip - 1;
    if (s_guide.step != TL_STEP_SWITCHES || k >= 5) {
        s_auto_flip = 0;
        return;
    }
    if (s_flipped & (1u << k)) {
        s_auto_flip++;
    } else if (s_toggle[k]) {
        s_toggle[k] = 0;
    } else {
        s_toggle[k] = 1;
        s_flipped |= 1u << k;
        s_auto_flip++;
    }
}

/* ---- the simple layout's left stick ------------------------------------- */

#define GEAR_STEP_MS 800            /* a gear at a time, as a hand would */
#define REVERSE_MS   1200           /* pulled back this long: stopped, so reverse */

/* The layout in force on the pad right now. */
static int simple_live(void)
{
    return !s_guide.classic && !s_real && s_stage == S_RUNNING;
}

/* The game's menus, not a mission: its mode flag is 0 only in a mission. */
static int in_menu(void)
{
    return *(const uint32_t *)(guest() + G_MODE) != 0;
}

/* `y` is the stick, -127..127: sets the gear and the pedals. */
static void drive(int y, unsigned *middle, unsigned *right, DWORD now)
{
    static DWORD gear_at, back_since;
    int mag = y < 0 ? -y : y;
    /* stick() leaves nothing under 31, so travel starts there. */
    unsigned travel = mag > 31 ? (unsigned)(mag - 31) * 65535u / 96u : 0;
    int want;

    if (y >= 0)
        back_since = 0;
    else if (!back_since)
        back_since = now;

    if (y < 0 && now - back_since >= REVERSE_MS) {
        s_gear = -1;
        *right = travel;
        return;
    }
    if (y < 0) {
        *middle = travel;               /* the brake, until it has stopped */
        return;
    }
    if (s_gear < 0)
        s_gear = 1;
    if (y == 0 && s_gear == 0)
        return;                         /* still in neutral from the start-up */
    want = travel < 23000 ? 1 : travel < 36000 ? 2 : travel < 46000 ? 3
         : travel < 56000 ? 4 : 5;
    if (s_gear < 1)
        s_gear = 1;
    if (s_gear != want && now - gear_at >= GEAR_STEP_MS) {
        s_gear += s_gear < want ? 1 : -1;
        gear_at = now;
    }
    /* Most of the pedal by half way: the gear is what sets the pace. */
    travel *= 2;
    *right = travel > 65535u ? 65535u : travel;
}

/* The saved layout: [controls] scheme in the ini beside the exe. */
static void ini_path(char *path, size_t n)
{
    const char *v = getenv("RECOMP_INI");
    char *slash;
    if (v && *v) {
        snprintf(path, n, "%s", v);
        return;
    }
    GetModuleFileNameA(NULL, path, (DWORD)n);
    slash = strrchr(path, '\\');
    if (slash)
        snprintf(slash + 1, n - (size_t)(slash + 1 - path), "titaniumlegion.ini");
}

static void scheme_load(void)
{
    const char *v = getenv("TL_CONTROLS");
    char path[MAX_PATH], val[16];
    ini_path(path, sizeof path);
    s_aim_percent = GetPrivateProfileIntA("controls", "aim_sensitivity", s_aim_percent, path);
    s_aim_percent = s_aim_percent < 10 ? 10 : s_aim_percent > 100 ? 100 : s_aim_percent;
    if (v && *v) {
        s_guide.classic = !_stricmp(v, "classic");
        s_guide.hints = !s_guide.classic;
        return;
    }
    GetPrivateProfileStringA("controls", "scheme", "simple", val, sizeof val, path);
    s_guide.classic = !_stricmp(val, "classic");
    s_guide.hints = !s_guide.classic;
}

static void scheme_save(void)
{
    char path[MAX_PATH];
    ini_path(path, sizeof path);
    WritePrivateProfileStringA("controls", "scheme", s_guide.classic ? "classic" : "simple", path);
}

static int easy_get(void)
{
    return !s_guide.classic;
}

static void easy_set(int on)
{
    s_guide.classic = !on;
    s_guide.hints = on;
    scheme_save();
}

/* ---- the Controls page's rows and card ----------------------------------- */

static int look_get(void) { return s_look; }
static void look_set(int v) { s_look = v == LOOK_FLIGHT ? LOOK_FLIGHT : LOOK_STANDARD; }

static const char *const s_look_names[] = { "Flight", "Standard" };
static const char *const s_look_values[] = { "flight", "standard" };

static const FbGameChoice s_look_choice = {
    "Look up/down", "Layout",
    "Standard: push the right stick up to aim up. Flight is the game's own, like its "
    "aiming lever: push up to aim down.",
    "controls", "look", "TL_LOOK",
    2, s_look_names, s_look_values, LOOK_STANDARD, look_get, look_set
};

static const int s_aim_steps[] = { 40, 55, 70, 85, 100 };
static const char *const s_aim_names[] = { "40%", "55%", "70%", "85%", "100%" };
static const char *const s_aim_values[] = { "40", "55", "70", "85", "100" };

static int aim_get(void)
{
    int i, best = 0;
    for (i = 1; i < 5; i++)
        if (abs(s_aim_steps[i] - s_aim_percent) < abs(s_aim_steps[best] - s_aim_percent))
            best = i;
    return best;
}
static void aim_set(int v) { s_aim_percent = s_aim_steps[v < 0 ? 0 : v > 4 ? 4 : v]; }

static const FbGameChoice s_aim_choice = {
    "Aim sensitivity", "Layout",
    "How far the right stick at its edge pushes the aiming lever. Small moves stay "
    "small either way.",
    "controls", "aim_sensitivity", "TL_AIM_SENSITIVITY",
    5, s_aim_names, s_aim_values, 2, aim_get, aim_set
};

static const char *const s_onoff[] = { "Off", "On" };
static const char *const s_onoff_ini[] = { "0", "1" };

static int accel_get(void) { return s_aim_accel; }
static void accel_set(int v) { s_aim_accel = v != 0; }

static const FbGameChoice s_accel_choice = {
    "Aim acceleration", "Layout",
    "Hold the right stick at its edge and the aim speeds up to the lever's full "
    "travel, for the fast turns a thumbstick's short travel can't give.",
    "controls", "aim_acceleration", "TL_AIM_ACCELERATION",
    2, s_onoff, s_onoff_ini, 1, accel_get, accel_set
};

static const FbControlsCard s_card_easy = {
    "Easy Pilot",
    {
        [UI_PAD_LT]     = "Lock on",
        [UI_PAD_LB]     = "Slide step",
        [UI_PAD_BACK]   = "Monitor",
        [UI_PAD_LSTICK] = "Walk and turn",
        [UI_PAD_DPAD]   = "Map, sub monitor, zoom",
        [UI_PAD_RT]     = "Main weapon",
        [UI_PAD_RB]     = "Hold: the second set",
        [UI_PAD_START]  = "Start-up",
        [UI_PAD_Y]      = "Magazine change",
        [UI_PAD_X]      = "Weapon con main",
        [UI_PAD_B]      = "Weapon con sub",
        [UI_PAD_A]      = "Sub weapon",
        [UI_PAD_RSTICK] = "Aim; click: sight change",
    },
    "RB + A B X Y: chaff, extinguisher, night scope, override. RB + right stick: sight change.\n"
    "Keyboard: H hatch, I ignition, 6-0 switches, Shift+Backspace eject. Hold Tab in game for all of it."
};

static const FbControlsCard s_card_classic = {
    "Classic controls",
    {
        [UI_PAD_LT]     = "Brake pedal",
        [UI_PAD_LB]     = "Slide step pedal",
        [UI_PAD_BACK]   = "Monitor",
        [UI_PAD_LSTICK] = "Turn; up/down: sight",
        [UI_PAD_DPAD]   = "Gears; left/right: zoom",
        [UI_PAD_RT]     = "Accelerator",
        [UI_PAD_RB]     = "Hold: the second set",
        [UI_PAD_START]  = "Start-up",
        [UI_PAD_Y]      = "Magazine change",
        [UI_PAD_X]      = "Lock on",
        [UI_PAD_B]      = "Fire",
        [UI_PAD_A]      = "Main weapon",
        [UI_PAD_RSTICK] = "Aim; click: sight change",
    },
    "RB + A B X Y: chaff, extinguisher, night scope, override. RB + right stick: sight change.\n"
    "Keyboard: H hatch, I ignition, 6-0 switches, Page Up/Down gears. Hold Tab in game for all of it."
};

static const FbControlsCard *controls_card(void)
{
    return s_guide.classic ? &s_card_classic : &s_card_easy;
}

const struct FbControlsCard *tl_sb_controls_card(void)
{
    return controls_card();
}

int tl_sb_in_cockpit(void)
{
    return s_stage != S_OUTSIDE;
}

/* The controls on screen while you play: in the bars beside a 4:3 picture
 * when they are wide enough, else a small card in a corner (sb_help.c). */
static int s_onscreen = 1;

int tl_sb_onscreen(void) { return s_onscreen; }
static void onscreen_set(int v) { s_onscreen = v != 0; }

/* Percent wider than the game's own field of view. 40% once made the game
 * slip to 4-10 a second; since the exact GPU fence (RECOMP_FENCE_SEM) every
 * step holds 28-29 a second, 80% included. */
static const int s_fov_steps[] = { 0, 20, 40, 60, 80 };
static const char *const s_fov_names[] = { "Standard", "Wider", "Widest", "Ultra wide", "Super wide" };
static const char *const s_fov_values[] = { "0", "20", "40", "60", "80" };
static int fov_get(void)
{
    int k, cur = 0;
    for (k = 0; k < 5; k++)
        if (s_outside_fov >= s_fov_steps[k])
            cur = k;
    return cur;
}
static void fov_set(int v) { s_outside_fov = s_fov_steps[v < 0 ? 0 : v > 4 ? 4 : v]; }

static const FbGameChoice s_fov_choice = {
    "Outside view", "View",
    "How much of the battlefield the windshield shows. Each step fits more in at the "
    "sides and above, with everything smaller. From the next sortie.",
    "view", "outside", "TL_OUTSIDE_VIEW",
    5, s_fov_names, s_fov_values, 0, fov_get, fov_set
};

static const int s_zoom_steps[] = { 100, 115, 130, 145 };
static const char *const s_zoom_names[] = { "Off", "1.15x", "1.3x", "1.45x" };
static const char *const s_zoom_values[] = { "100", "115", "130", "145" };
static int zoom_get(void)
{
    int k, cur = 0;
    for (k = 0; k < 4; k++)
        if (s_zoom >= s_zoom_steps[k])
            cur = k;
    return cur;
}
static void zoom_set(int v) { s_zoom = s_zoom_steps[v < 0 ? 0 : v > 3 ? 3 : v]; }

static const FbGameChoice s_zoom_choice = {
    "Cockpit zoom", "View",
    "Shows the main screen bigger by letting the cockpit's edges go off-screen; the "
    "side readouts grow with it and the lowest dials are cut. Costs nothing in speed.",
    "view", "zoom", "TL_ZOOM",
    4, s_zoom_names, s_zoom_values, 0, zoom_get, zoom_set
};

static const int s_spread_steps[] = { 0, 164, 178 };
static const char *const s_spread_names[] = { "Off", "Some", "Full" };
static const char *const s_spread_values[] = { "0", "164", "178" };
static int spread_get(void)
{
    int k, cur = 0;
    for (k = 0; k < 3; k++)
        if (s_spread >= s_spread_steps[k])
            cur = k;
    return cur;
}
static void spread_set(int v) { s_spread = s_spread_steps[v < 0 ? 0 : v > 2 ? 2 : v]; }

static const FbGameChoice s_spread_choice = {
    "Windshield spread", "View",
    "With Widescreen on: pushes the cockpit's side panels out into the bars beside the "
    "picture and widens the windshield into the room left, showing more of the battlefield.",
    "view", "spread", "TL_SPREAD",
    3, s_spread_names, s_spread_values, 2, spread_get, spread_set
};

static const FbGameChoice s_onscreen_choice = {
    "Controls on screen", "Layout",
    "In the cockpit, the controls in use beside the picture when there is room either "
    "side of it, or a small card in a corner when there isn't.",
    "controls", "onscreen", "TL_ONSCREEN",
    2, s_onoff, s_onoff_ini, 1, tl_sb_onscreen, onscreen_set
};

/* Before the launcher, which shows the choices. */
void tl_sb_options_init(void)
{
    extern void xbox_LauncherSetOption(const char *label, int (*get)(void), void (*set)(int on));
    scheme_load();
    xbox_LauncherSetOption("Easy Pilot", easy_get, easy_set);
    xbox_FbAddChoice(&s_look_choice);
    xbox_FbAddChoice(&s_aim_choice);
    xbox_FbAddChoice(&s_accel_choice);
    xbox_FbAddChoice(&s_onscreen_choice);
    xbox_FbAddChoice(&s_fov_choice);
    xbox_FbAddChoice(&s_zoom_choice);
    xbox_FbAddChoice(&s_spread_choice);
    tl_sbc_init();
    xbox_FbSetControlsCard(controls_card, "Controls reference",
                           "The controls in use, Easy Pilot or classic, on a controller, with the keyboard under it.");
}

/* ---- the report --------------------------------------------------------- */

/* Pad buttons with and without RB held. */
static const struct { WORD button; int bit, shifted, simple; } s_pad_map[] = {
    { XINPUT_GAMEPAD_A,              SB_MAIN_WEAPON,  SB_CHAFF,        SB_FIRE },
    { XINPUT_GAMEPAD_B,              SB_FIRE,         SB_EXTINGUISHER, SB_WEAPON_SUB },
    { XINPUT_GAMEPAD_X,              SB_LOCK_ON,      SB_NIGHT_SCOPE,  SB_WEAPON_MAIN },
    { XINPUT_GAMEPAD_Y,              SB_MAGAZINE,     SB_OVERRIDE,     SB_MAGAZINE },
    { XINPUT_GAMEPAD_DPAD_UP,        -1,              -1,              SB_MAP_ZOOM },
    { XINPUT_GAMEPAD_DPAD_DOWN,      -1,              -1,              SB_SUB_MONITOR },
    { XINPUT_GAMEPAD_DPAD_LEFT,      SB_ZOOM_IN,      SB_ZOOM_IN,      SB_ZOOM_IN },
    { XINPUT_GAMEPAD_DPAD_RIGHT,     SB_ZOOM_OUT,     SB_ZOOM_OUT,     SB_ZOOM_OUT },
    { XINPUT_GAMEPAD_BACK,           SB_MULTIMON_OPEN, -1,             SB_MULTIMON_OPEN },
    { XINPUT_GAMEPAD_LEFT_THUMB,     SB_WASHING,      SB_WASHING,      SB_WASHING },
    { XINPUT_GAMEPAD_RIGHT_THUMB,    SB_SIGHT_CHANGE, SB_SIGHT_CHANGE, SB_SIGHT_CHANGE },
};

/* Keys held for a button. Eject is Shift+Backspace, below. */
static const struct { int vk, bit; } s_key_map[] = {
    { VK_SPACE, SB_MAIN_WEAPON },
    { 'H', SB_HATCH }, { 'I', SB_IGNITION },
    { 'M', SB_MULTIMON_OPEN }, { 'N', SB_MAP_ZOOM }, { 'B', SB_MODE_SELECT },
    { 'V', SB_SUB_MONITOR }, { 'F', SB_FSS }, { 'G', SB_MANIPULATOR },
    { 'C', SB_LINE_COLOR }, { 'W', SB_WASHING }, { 'X', SB_EXTINGUISHER },
    { 'Z', SB_CHAFF }, { 'T', SB_TANK_DETACH }, { 'O', SB_OVERRIDE },
    { 'L', SB_NIGHT_SCOPE },
    { VK_F1, SB_F1 }, { VK_F2, SB_F2 }, { VK_F3, SB_F3 },
    { 'Q', SB_WEAPON_MAIN }, { 'E', SB_WEAPON_SUB }, { 'R', SB_MAGAZINE },
    { '1', SB_COMM1 }, { '2', SB_COMM2 }, { '3', SB_COMM3 },
    { '4', SB_COMM4 }, { '5', SB_COMM5 },
};

/* The game's own report buffer, not what reached the controller: a report can
 * stay pending for good (status 0x3E5 at 0x4AF800), and then the hook below
 * hears nothing more while the game goes on blinking. */
#define G_LAMPS 0x4AF842

static void sb_fill(int pad, uint8_t *report)
{
    XINPUT_STATE xs;
    const XINPUT_GAMEPAD *g = NULL;
    int shift = 0, aim_x = 0, aim_y = 0, rot = 0, sight_x = 0, sight_y = 0;
    unsigned left = 0, middle = 0, right = 0;
    ScriptOut sc;
    size_t i;
    int b, menu;
    uint8_t real[USB_SB_REPORT_IN];

    if (pad != 0)
        return;
    menu = in_menu();
    test_mission();
    s_real = s_guide.real = tl_sbc_report(real);
    if (s_real) {
        memcpy(report + 2, real + 2, 5);
        left = real[18] | real[19] << 8;
        middle = real[20] | real[21] << 8;
        right = real[22] | real[23] << 8;
        s_tuner = real[24] & 15;
        /* 0 is between two gears: the last one stands. */
        if (real[25] == 0xFE || real[25] == 0xFF || (real[25] >= 1 && real[25] <= 5))
            s_gear = real[25] == 0xFE ? -1 : real[25] == 0xFF ? 0 : real[25];
        /* The guide goes by what was pressed, whoever pressed it. */
        if (real[2] & (1 << SB_START)) {
            if (s_guide.step == TL_STEP_START)
                s_start_pressed = 1;
            else if (s_guide.step == TL_STEP_ENGINE)
                s_engine_tried = 1;
        }
        s_auto_flip = 0;
    }
    memset(&xs, 0, sizeof xs);
    if (!s_real && XInputGetState(0, &xs) == ERROR_SUCCESS)
        g = &xs.Gamepad;
    {   /* "Skip intro movies": the toolkit presses Start once a film is
         * playing (xbox_PathSetIntroSkipByPress), as a player would. */
        extern int xbox_InputPulseActive(void);
        if (xbox_InputPulseActive()) {
            g = &xs.Gamepad;
            xs.Gamepad.wButtons |= XINPUT_GAMEPAD_START;
        }
    }

    if (g) {
        shift = (g->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
        for (i = 0; i < sizeof s_pad_map / sizeof s_pad_map[0]; i++) {
            int bit = shift ? s_pad_map[i].shifted
                    : simple_live() ? s_pad_map[i].simple : s_pad_map[i].bit;
            /* The menus take the d-pad as the stick, below. */
            if (menu && !shift && (s_pad_map[i].button & (XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT)))
                continue;
            if ((g->wButtons & s_pad_map[i].button) && bit >= 0)
                set_bit(report, bit);
        }
        rot = stick(g->sThumbLX);
        /* The left stick's Y is the sight-change stick's, which sits on the
         * left lever: it is also what moves the menus. */
        if (!simple_live())
            sight_y = stick(g->sThumbLY);
        if (shift) {
            sight_x = stick(g->sThumbRX);
            sight_y = stick(g->sThumbRY);
        } else {
            stick_aim(g->sThumbRX, g->sThumbRY, GetTickCount(), &aim_x, &aim_y);
            if (s_look == LOOK_STANDARD)
                aim_y = -aim_y;
        }
        /* The menus move on the sight-change stick, across too: the name
         * grid at pilot entry needs it. */
        if (menu && !shift) {
            sight_x = rot;
            rot = 0;
            if (g->wButtons & XINPUT_GAMEPAD_DPAD_LEFT)  sight_x = -127;
            if (g->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) sight_x = 127;
            if (g->wButtons & XINPUT_GAMEPAD_DPAD_UP)    sight_y = 127;
            if (g->wButtons & XINPUT_GAMEPAD_DPAD_DOWN)  sight_y = -127;
        }
        if (g->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER)
            left = 0xFFFF;
        if (!simple_live()) {
            middle = g->bLeftTrigger * 257u;
            right = g->bRightTrigger * 257u;
        }
    }

    for (i = 0; i < sizeof s_key_map / sizeof s_key_map[0]; i++)
        if (key(s_key_map[i].vk))
            set_bit(report, s_key_map[i].bit);
    if (key(VK_SHIFT) && key(VK_BACK))
        set_bit(report, SB_EJECT);
    else if (menu && key(VK_BACK))
        set_bit(report, SB_LOCK_ON);

    /* The levers and dials that stay put. */
    if (edge(0, (g && !menu && !simple_live() && (g->wButtons & XINPUT_GAMEPAD_DPAD_UP)) || key(VK_PRIOR))
        && s_gear < 5)
        s_gear++;
    if (edge(1, (g && !menu && !simple_live() && (g->wButtons & XINPUT_GAMEPAD_DPAD_DOWN)) || key(VK_NEXT))
        && s_gear > -1)
        s_gear--;
    if (edge(2, key(VK_OEM_6)))                     /* ] */
        s_tuner = (s_tuner + 1) & 15;
    if (edge(3, key(VK_OEM_4)))                     /* [ */
        s_tuner = (s_tuner + 15) & 15;
    for (b = 0; b < 5; b++) {
        static const int vk[5] = { '6', '7', '8', '9', '0' };
        if (s_real) {
            int up = (real[6] >> (SB_TOGGLE_FILTER + b - 32)) & 1;
            if (up && !s_toggle[b] && s_guide.step == TL_STEP_SWITCHES)
                s_flipped |= 1u << b;
            s_toggle[b] = up;
            continue;
        }
        if (edge(4 + b, key(vk[b]))) {
            s_toggle[b] = !s_toggle[b];
            if (s_toggle[b] && s_guide.step == TL_STEP_SWITCHES)
                s_flipped |= 1u << b;
        }
        if (s_toggle[b])
            set_bit(report, SB_TOGGLE_FILTER + b);
    }

    script_apply(&sc);

    /* The window's help: Tab held or RB+Back for the card, F9 or RB+Start
     * for the pilot view, F8 for the prompts. */
    {
        DWORD now = GetTickCount();
        int pad_start = g && (g->wButtons & XINPUT_GAMEPAD_START) != 0;
        int pad_back = g && (g->wButtons & XINPUT_GAMEPAD_BACK) != 0;
        static int card_latched;
        int step;

        guide_update(now);
        auto_flip(now);
        if (edge(10, (shift && pad_back) || sc.card))
            card_latched = !card_latched;
        s_guide.card = card_latched || key(VK_TAB);
        if (edge(11, key(VK_F8)))
            s_guide.hints = !s_guide.hints;
        if (edge(13, key(VK_F7))) {
            easy_set(s_guide.classic);
        }
        if (edge(12, key(VK_F9) || (shift && pad_start) || sc.view))
            s_guide.view = !s_guide.view;
        {
            /* the frame's shape, and the main monitor's window within it,
             * which the widened cockpit camera draws narrower */
            int cockpit = s_stage != S_OUTSIDE, wide = xbox_FramebufferWindowWidescreen();
            float squeeze = cockpit && wide && s_cockpit_wide ? (4.0f / 3.0f) / COCKPIT_WIDE : 1.0f;
            /* windshield spread: on while the cockpit camera is in use */
            float shown = squeeze < 1.0f ? COCKPIT_WIDE : 4.0f / 3.0f;
            int spread = s_spread > 0 && squeeze < 1.0f;
            float k = 1.0f, m = 1.0f, stretch = 1.0f;
            static int spread_was = -1;
            if (spread != spread_was)
                fprintf(stderr, "  [TL] windshield spread %s (%d)\n", spread ? "on" : "off", s_spread);
            spread_was = spread;
            if (spread) {
                spread_params(&k, &m, &stretch);
                shown = spread_shown();
                xbox_GpuSetScreenWarp(1, 640, 480, SPREAD_A, k, m);
            } else
                xbox_GpuSetScreenWarp(0, 0, 0, 0.0f, 1.0f, 1.0f);
            xbox_FramebufferSetAspect(!wide ? 0.0f : shown);
            if (s_guide.view && cockpit)
                xbox_FramebufferSetCrop(320.0f + (VIEW_X - 320.0f) * squeeze * k, VIEW_Y,
                                        VIEW_W * squeeze * k, VIEW_H);
            else if (cockpit && s_zoom > 100) {
                float z = (float)s_zoom / 100.0f, w = 640.0f / z, h = 480.0f / z;
                float y = ZOOM_CY - h * 0.5f;
                if (y < 0.0f) y = 0.0f;
                if (y + h > 480.0f) y = 480.0f - h;
                xbox_FramebufferSetCrop(ZOOM_CX - w * 0.5f, y, w, h);
            } else
                xbox_FramebufferSetCrop(0, 0, 0, 0);
        }
        step = step_button((pad_start && !shift) || key(VK_RETURN) || sc.step, now);
        if (step >= 0)
            set_bit(report, menu && step == SB_START ? SB_MAIN_WEAPON : step);
        if (simple_live()) {
            int y = sc.axis[AX_DRIVE] ? sc.axis[AX_DRIVE] : g && !shift ? stick(g->sThumbLY) : 0;
            drive(y, &middle, &right, now);
            if ((g && g->bRightTrigger > 40) || sc.rt)
                set_bit(report, SB_MAIN_WEAPON);
            if ((g && g->bLeftTrigger > 40) || sc.lt)
                set_bit(report, SB_LOCK_ON);
        }
        if (s_guide.step == TL_STEP_ACCELERATE && (right > 0x4000 || (sc.pedals & 4)))
            s_accelerated = 1;
    }

    for (b = 0; b < 39; b++)
        if (sc.bits & (1ull << b))
            set_bit(report, b);
    if (sc.axis[AX_AIM_X]) aim_x = sc.axis[AX_AIM_X];
    if (sc.axis[AX_AIM_Y]) aim_y = sc.axis[AX_AIM_Y];
    if (sc.axis[AX_ROT]) rot = sc.axis[AX_ROT];
    if (sc.axis[AX_SIGHT_X]) sight_x = sc.axis[AX_SIGHT_X];
    if (sc.axis[AX_SIGHT_Y]) sight_y = sc.axis[AX_SIGHT_Y];
    if (sc.pedals & 1) left = 0xFFFF;
    if (sc.pedals & 2) middle = 0xFFFF;
    if (sc.pedals & 4) right = 0xFFFF;

    /* The arrows are the sight-change stick too, for the menus. */
    if (key(VK_LEFT))  sight_x = -127;
    if (key(VK_RIGHT)) sight_x = 127;
    if (key(VK_UP))    sight_y = 127;
    if (key(VK_DOWN))  sight_y = -127;

    /* The title reads the aiming lever's Y as (0x7FFF - v) >> 8 and the
     * sight-change stick's second axis as (0xFFFF - v) >> 8. Its X runs the
     * other way: the verification screen moves the lever right for a value
     * above 0x7FFF. */
    if (s_real) {
        /* Its own levers, dials and pedals, bit for bit; only the keyboard's
         * arrows (and a script) come on top. */
        memcpy(report + 7, real + 7, USB_SB_REPORT_IN - 7);
        if (aim_x) put16(report, 8, (unsigned)(0x7FFF + aim_x * 256));
        if (aim_y) put16(report, 10, (unsigned)(0x7FFF - aim_y * 256));
        if (rot) report[13] = (uint8_t)(int8_t)rot;
        if (sight_x) report[15] = (uint8_t)(int8_t)sight_x;
        if (sight_y) put16(report, 16, ((unsigned)(uint8_t)~(uint8_t)(int8_t)sight_y << 8) | 0xFF);
        if (sc.pedals & 1) put16(report, 18, left);
        if (sc.pedals & 2) put16(report, 20, middle);
        if (sc.pedals & 4) put16(report, 22, right);
    } else {
        put16(report, 8, (unsigned)(0x7FFF + aim_x * 256));
        put16(report, 10, (unsigned)(0x7FFF - aim_y * 256));
        report[13] = (uint8_t)(int8_t)rot;
        report[15] = (uint8_t)(int8_t)sight_x;
        put16(report, 16, ((unsigned)(uint8_t)~(uint8_t)(int8_t)sight_y << 8) | 0xFF);
        put16(report, 18, left);
        put16(report, 20, middle);
        put16(report, 22, right);
        report[24] = (uint8_t)s_tuner;
        report[25] = s_gear < 0 ? 0xFE : s_gear == 0 ? 0xFF : (uint8_t)s_gear;
    }

    /* The lamps, from the game's own copy (G_LAMPS says why). */
    if (guest())
        tl_sbc_lamps(guest() + G_LAMPS);
    {   /* by now the toolkit has set its own hook, which this one runs too */
        static int hooked;
        if (s_real && !hooked) {
            hooked = 1;
            recomp_exit_hook_set(tl_sbc_at_window_exit);
        }
    }

    /* TL_SB_PEEK=1: what the game made of it, every 2 s -- its gear
     * (0x351C58), its mode flag (0x3B9400, 1 in menus) and the first 14
     * bytes of the virtual pad sub_00049DD0 builds from the report
     * (0x4AFBC0: buttons, analog bytes, then LX LY RX RY, gear in LY). */
    {
        static int peek = -1;
        static DWORD last;
        extern ptrdiff_t g_xbox_mem_offset;
        if (peek < 0)
            peek = getenv("TL_SB_PEEK") != NULL;
        if (peek && GetTickCount() - last > 2000) {
            const uint8_t *m = (const uint8_t *)g_xbox_mem_offset;
            int i;
            last = GetTickCount();
            fprintf(stderr, "  [SB] game: gear %d mode %u pad", *(const int32_t *)(m + 0x351C58),
                    *(const uint32_t *)(m + 0x3B9400));
            for (i = 0; i < 14; i++)
                fprintf(stderr, " %02X", m[0x4AFBC0 + i]);
            fprintf(stderr, " | report gear %02X pedals %04X %04X %04X\n", report[25],
                    report[18] | report[19] << 8, report[20] | report[21] << 8,
                    report[22] | report[23] << 8);
        }
    }
}

/* ---- the lamps ---------------------------------------------------------- */

static uint8_t s_lamps[20];

int tl_sb_lamp(int lamp)
{
    if (lamp < 0 || lamp >= 40 || !guest())
        return 0;
    return (guest()[G_LAMPS + lamp / 2] >> ((lamp & 1) * 4)) & 15;
}

/* TL_SB_LAMP_LOG=1 prints the lamps whenever they change, as 40 hex
 * digits (lamp 0 first), for working out which lamp is which. */
static void sb_lamps(int pad, const uint8_t *lamps, int n)
{
    static int log = -1;
    if (pad != 0)
        return;
    if (n > 20)
        n = 20;
    if (log < 0)
        log = getenv("TL_SB_LAMP_LOG") != NULL;
    if (log && memcmp(s_lamps, lamps, (size_t)n)) {
        char line[41];
        int i;
        memcpy(s_lamps, lamps, (size_t)n);
        for (i = 0; i < 40; i++)
            line[i] = "0123456789ABCDEF"[(s_lamps[i / 2] >> ((i & 1) * 4)) & 15];
        line[40] = 0;
        fprintf(stderr, "  [SB] lamps %s\n", line);
    }
    memcpy(s_lamps, lamps, (size_t)n);
}

void tl_sb_input_init(void)
{
    g_xbox_sb_input_hook = sb_fill;
    g_xbox_sb_lamps_hook = sb_lamps;
    tl_sb_help_init();
}
