/*
 * The help over the frame: a prompt for the start-up step the game is
 * waiting on, a card of the controls while Tab is held (or RB+Back), and in
 * the cockpit the controls in use on screen: beside the picture when the
 * window leaves bars either side of it (a 4:3 picture in a wider window),
 * else a small card in a corner ([controls] onscreen).
 * Painted with GDI into the window's layer (g_xbox_fb_layer_hook), on the
 * presenting thread, only when what it shows changes.
 */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#include "sb_input.h"
#include "sb_usb.h"
#include "fb_game.h"                /* xboxrecomp src/video: FbControlsCard */
#include "fb_ui.h"                  /* UI_PAD_* */

/* xboxrecomp src/input/xinput_xbox.h: the port's last read came from a
 * DualShock 4 or DualSense. */
int xbox_InputPortIsPlayStation(DWORD dwPort);

void xbox_FramebufferPictureRect(int cw, int ch, int *x, int *y, int *w, int *h);

extern int (*g_xbox_fb_layer_hook)(HDC dc, uint32_t *bits, int w, int h);

#define INK      RGB(226, 232, 214)
#define DIM      RGB(150, 165, 140)
#define ACCENT   RGB(120, 240, 170)

/* What the game's lamps stand for: lamp n is button n + 3. */
static const struct { const char *name, *how; } s_lamps[30] = {
    {"EJECT", "Shift+Backspace"},          {"Cockpit hatch", "H"},
    {"Ignition", "I"},                     {"Start", "Enter / Start"},
    {"Multi-monitor", "M / Back"},         {"Map zoom", "N"},
    {"Mode select", "B"},                  {"Sub monitor", "V"},
    {"Monitor zoom in", "D-pad left"},     {"Monitor zoom out", "D-pad right"},
    {"FSS", "F"},                          {"Manipulator", "G"},
    {"Line colour", "C"},                  {"Washing", "W / left stick click"},
    {"Extinguisher", "X / RB+B"},          {"Chaff", "Z / RB+A"},
    {"Tank detach", "T"},                  {"Override", "O / RB+Y"},
    {"Night scope", "L / RB+X"},           {"F1", "F1"},
    {"F2", "F2"},                          {"F3", "F3"},
    {"Main weapon select", "Q"},           {"Sub weapon select", "E"},
    {"Magazine change", "R / Y"},          {"Comm 1", "1"},
    {"Comm 2", "2"},                       {"Comm 3", "3"},
    {"Comm 4", "4"},                       {"Comm 5", "5"},
};

typedef struct { const char *what, *pad, *keys; } Row;

static const Row s_simple[] = {
    {"Walk (gears follow)", "Left stick up", "-"},
    {"Brake, then reverse", "Left stick down", "-"},
    {"Turn", "Left stick left / right", "-"},
    {"Aim", "Right stick", "-"},
    {"Main weapon", "RT", "Space"},
    {"Lock on", "LT", "-"},
    {"Sub weapon (fire)", "A", "-"},
    {"Slide step", "LB", "-"},
    {"Main weapon select", "X", "Q"},
    {"Sub weapon select", "B", "E"},
    {"Magazine change", "Y", "R"},
    {"Monitor zoom in / out", "D-pad left / right", "-"},
    {"Map zoom", "D-pad up", "N"},
    {"Sub monitor mode", "D-pad down", "V"},
    {"Sight change stick", "RB + right stick", "Arrow keys"},
    {"Chaff", "RB + A", "Z"},
    {"Extinguisher", "RB + B", "X"},
    {"Night scope", "RB + X", "L"},
    {"Override", "RB + Y", "O"},
    {"Washing", "Left stick click", "W"},
};

static const Row s_fight[] = {
    {"Walk (accelerator)", "RT", "-"},
    {"Brake", "LT", "-"},
    {"Slide step", "LB", "-"},
    {"Gear up / down", "D-pad up / down", "Page Up / Down"},
    {"Turn", "Left stick left / right", "-"},
    {"Aim", "Right stick", "-"},
    {"Sight up / down", "Left stick up / down", "Arrow keys"},
    {"Sight change stick", "RB + right stick", "Arrow keys"},
    {"Main weapon", "A", "Space"},
    {"Sub weapon (fire)", "B", "-"},
    {"Lock on", "X", "-"},
    {"Magazine change", "Y", "R"},
    {"Monitor zoom in / out", "D-pad left / right", "-"},
    {"Chaff", "RB + A", "Z"},
    {"Extinguisher", "RB + B", "X"},
    {"Night scope", "RB + X", "L"},
    {"Override", "RB + Y", "O"},
    {"Washing", "Left stick click", "W"},
    {"Sight change press", "Right stick click", "-"},
    {"Multi-monitor", "Back", "M"},
};

static const Row s_panel[] = {
    {"Next start-up step", "Start", "Enter"},
    {"Hatch / Ignition", "-", "H / I"},
    {"Five switches", "-", "6 7 8 9 0"},
    {"Weapon main / sub", "-", "Q / E"},
    {"Comm 1-5", "-", "1 2 3 4 5"},
    {"Tuner dial", "-", "[ and ]"},
    {"Map zoom / mode", "-", "N / B"},
    {"Sub monitor mode", "-", "V"},
    {"FSS / Manipulator", "-", "F / G"},
    {"Line colour / Tank detach", "-", "C / T"},
    {"F1-F3", "-", "F1 F2 F3"},
    {"Eject", "-", "Shift+Backspace"},
    {"This card", "RB + Back", "Tab (hold)"},
    {"Pilot view", "RB + Start", "F9"},
    {"Prompts on / off", "-", "F8"},
    {"Easy Pilot on / off", "-", "F7"},
    {"Menus: move", "Left stick, D-pad", "Arrows"},
    {"Menus: OK / back", "A, Start / X", "Enter, Space / Bksp"},
    {"Settings", "-", "F10"},
};

static void fill_alpha(uint32_t *bits, int w, int h, const RECT *r, uint32_t rgb, unsigned a)
{
    int x, y;
    for (y = r->top < 0 ? 0 : r->top; y < r->bottom && y < h; y++)
        for (x = r->left < 0 ? 0 : r->left; x < r->right && x < w; x++)
            bits[(size_t)y * w + x] = rgb | (a << 24);
}

/* GDI text clears alpha: give back the box's opacity. */
static void seal_alpha(uint32_t *bits, int w, int h, const RECT *r, unsigned a)
{
    int x, y;
    GdiFlush();
    for (y = r->top < 0 ? 0 : r->top; y < r->bottom && y < h; y++)
        for (x = r->left < 0 ? 0 : r->left; x < r->right && x < w; x++)
            bits[(size_t)y * w + x] = (bits[(size_t)y * w + x] & 0xFFFFFFu) | (a << 24);
}

static HFONT font(int px, int bold)
{
    return CreateFontA(-px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                       DEFAULT_PITCH | FF_SWISS, "Segoe UI");
}

/* Text is UTF-8, for the PlayStation buttons' shapes. */
static int draw_utf8(HDC dc, const char *s, RECT *r, UINT fmt)
{
    WCHAR w[1024];
    if (!MultiByteToWideChar(CP_UTF8, 0, s, -1, w, 1024))
        return DrawTextA(dc, s, -1, r, fmt);
    return DrawTextW(dc, w, -1, r, fmt);
}

static void text(HDC dc, const char *s, int x, int y, int w, int h, UINT fmt, COLORREF c)
{
    RECT r;
    SetRect(&r, x, y, x + w, y + h);
    SetTextColor(dc, c);
    draw_utf8(dc, s, &r, fmt | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
}

/* ---- PlayStation names --------------------------------------------------- */

/* Whether the buttons are named for a PlayStation pad: while one drives the
 * game, as the menus' prompts do (RECOMP_UI_PROMPTS=ps or xbox forces it,
 * for screenshots). Set at the top of each repaint. */
static int s_ps;

static int pad_is_ps(void)
{
    const char *force = getenv("RECOMP_UI_PROMPTS");
    if (force && !_stricmp(force, "ps"))
        return 1;
    if (force && !_stricmp(force, "xbox"))
        return 0;
    return xbox_InputPortIsPlayStation(0) != 0;
}

#define PS_CROSS    "\xE2\x9C\x95"        /* U+2715 */
#define PS_CIRCLE   "\xE2\x97\x8B"        /* U+25CB */
#define PS_SQUARE   "\xE2\x97\xBB"        /* U+25FB, as big as the others */
#define PS_TRIANGLE "\xE2\x96\xB3"        /* U+25B3 */

static const struct { const char *xbox, *ps; } s_names[] = {
    {"RB", "R1"}, {"LB", "L1"}, {"RT", "R2"}, {"LT", "L2"},
    {"Back", "Create"}, {"Start", "Options"},
    {"A", PS_CROSS}, {"B", PS_CIRCLE}, {"X", PS_SQUARE}, {"Y", PS_TRIANGLE},
};

/* Pad text with each button named for the pad in use: whole words only, so
 * "Aim" keeps its A. Only for text that names pad buttons, never keys. */
static const char *padw(const char *s, char *out, size_t n)
{
    size_t o = 0;
    if (!s_ps || !s)
        return s;
    while (*s && o + 1 < n) {
        size_t len = 0, k;
        const char *rep = NULL;
        if (isalnum((unsigned char)*s)) {
            while (isalnum((unsigned char)s[len]))
                len++;
            for (k = 0; k < sizeof s_names / sizeof s_names[0]; k++)
                if (strlen(s_names[k].xbox) == len && !strncmp(s, s_names[k].xbox, len))
                    rep = s_names[k].ps;
        } else {
            len = 1;
        }
        if (rep) {
            size_t rl = strlen(rep);
            if (o + rl >= n)
                break;
            memcpy(out + o, rep, rl);
            o += rl;
        } else {
            if (o + len >= n)
                break;
            memcpy(out + o, s, len);
            o += len;
        }
        s += len;
    }
    out[o] = 0;
    return out;
}

/* A hint "Pad: ...  Keyboard: ...": only the pad part renamed. */
static void pad_hint(char *how, size_t n)
{
    char tmp[256], *kb;
    if (!s_ps)
        return;
    kb = strstr(how, "Keyboard:");
    if (kb) {
        char pad[256], named[256];
        snprintf(pad, sizeof pad, "%.*s", (int)(kb - how), how);
        snprintf(tmp, sizeof tmp, "%s%s", padw(pad, named, sizeof named), kb);
    } else {
        padw(how, tmp, sizeof tmp);
    }
    snprintf(how, n, "%s", tmp);
}

static void table(HDC dc, const char *title, const Row *rows, int n, int x, int y, int w,
                  int row, HFONT plain, HFONT bold)
{
    int i, c1 = w * 37 / 100, c2 = w * 36 / 100, c3 = w - c1 - c2;
    SelectObject(dc, bold);
    text(dc, title, x, y, c1, row, DT_LEFT, ACCENT);
    text(dc, "Pad", x + c1, y, c2, row, DT_LEFT, ACCENT);
    text(dc, "Keyboard", x + c1 + c2, y, c3, row, DT_LEFT, ACCENT);
    y += row;
    SelectObject(dc, plain);
    for (i = 0; i < n; i++, y += row) {
        text(dc, rows[i].what, x, y, c1, row, DT_LEFT, INK);
        char pad[96];
        text(dc, padw(rows[i].pad, pad, sizeof pad), x + c1, y, c2, row, DT_LEFT,
             strcmp(rows[i].pad, "-") ? INK : DIM);
        text(dc, rows[i].keys, x + c1 + c2, y, c3, row, DT_LEFT, strcmp(rows[i].keys, "-") ? INK : DIM);
    }
}

static void paint_card(HDC dc, uint32_t *bits, int w, int h)
{
    int nf = (int)(sizeof s_fight / sizeof s_fight[0]);
    int side = w / 40, top = h / 30;
    int row = (h - 2 * top) / (nf + 3), px = row * 7 / 10;
    int col = (w - 3 * side) / 2;
    HFONT plain, bold, old;
    RECT all;

    if (px > 26) px = 26;
    if (px * 31 > col) px = col / 31;       /* a narrow window */
    plain = font(px, 0);
    bold = font(px, 1);
    SetRect(&all, 0, 0, w, h);
    fill_alpha(bits, w, h, &all, 0x0A100C, 0xE6);
    SetBkMode(dc, TRANSPARENT);
    old = (HFONT)SelectObject(dc, bold);
    text(dc, tl_sb_guide()->classic ? "CONTROLS: CLASSIC" : "CONTROLS: EASY PILOT",
         side, top, w - 2 * side, row, DT_LEFT, INK);
    if (tl_sb_guide()->classic)
        table(dc, "The fight", s_fight, nf, side, top + row + row / 2, col, row, plain, bold);
    else
        table(dc, "The fight", s_simple, (int)(sizeof s_simple / sizeof s_simple[0]),
              side, top + row + row / 2, col, row, plain, bold);
    table(dc, "The panel", s_panel, (int)(sizeof s_panel / sizeof s_panel[0]),
          side * 2 + col, top + row + row / 2, col, row, plain, bold);
    SelectObject(dc, old);
    DeleteObject(plain);
    DeleteObject(bold);
    seal_alpha(bits, w, h, &all, 0xE6);
}

static void paint_prompt(HDC dc, uint32_t *bits, int w, int h, const char *head, const char *how)
{
    int px = h / 28, bw = w * 3 / 5, bh;
    HFONT big, small, old;
    RECT box;

    if (px < 14) px = 14;
    bh = px * 7 / 2;
    SetRect(&box, (w - bw) / 2, h - bh - h / 40, (w + bw) / 2, h - h / 40);
    fill_alpha(bits, w, h, &box, 0x0A100C, 0xD0);
    big = font(px, 1);
    small = font(px * 3 / 4, 0);
    SetBkMode(dc, TRANSPARENT);
    old = (HFONT)SelectObject(dc, big);
    text(dc, head, box.left, box.top + px / 4, bw, px * 3 / 2, DT_CENTER, ACCENT);
    SelectObject(dc, small);
    text(dc, how, box.left, box.top + px * 7 / 4, bw, px * 3 / 2, DT_CENTER, INK);
    SelectObject(dc, old);
    DeleteObject(big);
    DeleteObject(small);
    seal_alpha(bits, w, h, &box, 0xD0);
}

/* ---- the controls on screen ---------------------------------------------- */

/* Each side of the pad in its own bar: the button and what it does now, from
 * the Controls reference card's labels (sb_input.c), so it follows Easy
 * Pilot or classic. */
typedef struct { int part; const char *chip; COLORREF fill; } Part;

#define CHIP     RGB(58, 66, 54)
static const Part s_left_parts[] = {
    {UI_PAD_LT, "LT", CHIP}, {UI_PAD_LB, "LB", CHIP}, {UI_PAD_LSTICK, "L stick", CHIP},
    {UI_PAD_DPAD, "D-pad", CHIP}, {UI_PAD_BACK, "Back", CHIP},
};
static const Part s_right_parts[] = {
    {UI_PAD_RT, "RT", CHIP}, {UI_PAD_RB, "RB", CHIP}, {UI_PAD_RSTICK, "R stick", CHIP},
    {UI_PAD_Y, "Y", RGB(196, 156, 24)}, {UI_PAD_X, "X", RGB(40, 110, 200)},
    {UI_PAD_B, "B", RGB(190, 50, 46)}, {UI_PAD_A, "A", RGB(60, 150, 60)},
    {UI_PAD_START, "Start", CHIP},
};

/* A button: a pill with its name, or a disc for A B X Y; for a PlayStation
 * pad, its names (L2, R1, Options) and its shapes in their colours on a dark
 * disc, as the menus draw them. */
static void chip(HDC dc, const Part *p, int x, int y, int w, int h)
{
    int disc = p->chip[1] == 0;
    HBRUSH br = CreateSolidBrush(disc && s_ps ? CHIP : p->fill), ob;
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(110, 124, 104)), op;
    char name[32];
    ob = (HBRUSH)SelectObject(dc, br);
    op = (HPEN)SelectObject(dc, pen);
    if (disc)
        Ellipse(dc, x, y, x + h, y + h);
    else
        RoundRect(dc, x, y, x + w, y + h, h, h);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(br);
    DeleteObject(pen);
    if (disc && s_ps) {
        /* The shape drawn in lines, the same size whatever the font has. */
        static const struct { char xbox; COLORREF c; } face[] = {
            {'A', RGB(120, 160, 236)}, {'B', RGB(232, 90, 90)},
            {'X', RGB(222, 130, 200)}, {'Y', RGB(70, 196, 160)},
        };
        int k, cx = x + h / 2, cy = y + h / 2, r = h * 3 / 10, lw = h / 11 < 1 ? 1 : h / 11;
        for (k = 0; k < 4; k++)
            if (face[k].xbox == p->chip[0]) {
                HPEN sp = CreatePen(PS_SOLID, lw, face[k].c);
                HGDIOBJ op2 = SelectObject(dc, sp), ob2 = SelectObject(dc, GetStockObject(NULL_BRUSH));
                if (k == 0) {                       /* cross */
                    MoveToEx(dc, cx - r * 4 / 5, cy - r * 4 / 5, NULL); LineTo(dc, cx + r * 4 / 5, cy + r * 4 / 5);
                    MoveToEx(dc, cx + r * 4 / 5, cy - r * 4 / 5, NULL); LineTo(dc, cx - r * 4 / 5, cy + r * 4 / 5);
                } else if (k == 1) {                /* circle */
                    Ellipse(dc, cx - r, cy - r, cx + r + 1, cy + r + 1);
                } else if (k == 2) {                /* square */
                    Rectangle(dc, cx - r * 4 / 5, cy - r * 4 / 5, cx + r * 4 / 5 + 1, cy + r * 4 / 5 + 1);
                } else {                            /* triangle */
                    POINT t[3] = {{cx, cy - r}, {cx + r, cy + r * 7 / 10}, {cx - r, cy + r * 7 / 10}};
                    Polygon(dc, t, 3);
                }
                SelectObject(dc, op2);
                SelectObject(dc, ob2);
                DeleteObject(sp);
            }
        return;
    }
    text(dc, padw(p->chip, name, sizeof name), x, y, disc ? h : w, h, DT_CENTER, INK);
}

/* Text wrapped into a box, centred on `mid`; returns its height. */
static int wrapped(HDC dc, const char *s, int x, int mid, int w, COLORREF c, int draw)
{
    RECT r;
    SetRect(&r, x, 0, x + w, 0);
    draw_utf8(dc, s, &r, DT_WORDBREAK | DT_NOPREFIX | DT_CALCRECT);
    if (draw) {
        int hgt = r.bottom;
        SetRect(&r, x, mid - hgt / 2, x + w, mid - hgt / 2 + hgt);
        SetTextColor(dc, c);
        draw_utf8(dc, s, &r, DT_WORDBREAK | DT_NOPREFIX);
    }
    return r.bottom;
}

/* One bar: its heading, its side's buttons, then one line of the card's
 * notes (the RB combinations on the right, the keyboard on the left). The
 * text is sized to the bar, and each row is as tall as its label wraps to;
 * it shrinks until the whole panel fits the window's height. */
static int side_layout(HDC dc, const FbControlsCard *card, int bw, int px, const Part *parts, int n,
                       const char *notes, int draw, int x0, int y0, const char *heading)
{
    int m = bw / 12, row = px * 3, chh = px * 3 / 2, chw = px * 4, gap = m / 2 + px / 3;
    int lw = bw - 2 * m - chw - gap, y = y0, i;
    HFONT plain = font(px, 0), bold = font(px, 1), small = font(px * 5 / 6, 0);
    HFONT old = (HFONT)SelectObject(dc, bold);

    if (draw)
        text(dc, heading, x0 + m, y, bw - 2 * m, row, DT_LEFT, ACCENT);
    y += row + px / 2;
    for (i = 0; i < n; i++) {
        const char *label = card ? card->label[parts[i].part] : NULL;
        int lh, rh;
        if (!label)
            continue;
        SelectObject(dc, plain);
        lh = wrapped(dc, label, 0, 0, lw, INK, 0);
        rh = lh + px > row ? lh + px : row;
        if (draw) {
            SelectObject(dc, bold);
            chip(dc, &parts[i], x0 + m, y + (rh - chh) / 2, chw, chh);
            SelectObject(dc, plain);
            wrapped(dc, label, x0 + m + chw + gap, y + rh / 2, lw, INK, 1);
        }
        y += rh;
    }
    if (notes && *notes) {
        int nh;
        SelectObject(dc, small);
        y += px;
        nh = wrapped(dc, notes, 0, 0, bw - 2 * m, DIM, 0);
        if (draw)
            wrapped(dc, notes, x0 + m, y + nh / 2, bw - 2 * m, DIM, 1);
        y += nh;
    }
    SelectObject(dc, old);
    DeleteObject(plain);
    DeleteObject(bold);
    DeleteObject(small);
    return y - y0;
}

static void paint_side(HDC dc, uint32_t *bits, int w, int h, int x0, int bw,
                       const Part *parts, int n, const char *heading, const char *notes)
{
    const FbControlsCard *card = (const FbControlsCard *)tl_sb_controls_card();
    int px = h / 44, top = h / 10;
    RECT bar;

    if (px > bw / 13) px = bw / 13;
    while (px > 9 && top + side_layout(dc, card, bw, px, parts, n, notes, 0, 0, 0, heading) > h - h / 20)
        px--;
    if (px < 9) px = 9;
    SetRect(&bar, x0, 0, x0 + bw, h);
    fill_alpha(bits, w, h, &bar, 0x080C0A, 0xF0);
    SetBkMode(dc, TRANSPARENT);
    side_layout(dc, card, bw, px, parts, n, notes, 1, x0, top, heading);
    seal_alpha(bits, w, h, &bar, 0xF0);
}

/* Without room beside the picture: the few controls a fight needs, small, in
 * the picture's top-left corner. */
static void paint_corner(HDC dc, uint32_t *bits, int w, int h, int px0, int py0, int pw)
{
    static const Part parts[] = {
        {UI_PAD_RT, "RT", CHIP}, {UI_PAD_LT, "LT", CHIP}, {UI_PAD_A, "A", RGB(60, 150, 60)},
        {UI_PAD_RSTICK, "R stick", CHIP}, {UI_PAD_START, "Start", CHIP},
    };
    const FbControlsCard *card = (const FbControlsCard *)tl_sb_controls_card();
    int px = h / 60, row, chw, chh, bw, i, n = 0, y;
    HFONT plain, bold, old;
    RECT box;

    if (px < 10) px = 10;
    row = px * 2;
    chh = px * 3 / 2;
    chw = px * 4;
    bw = pw / 4 < px * 18 ? px * 18 : pw / 4;
    for (i = 0; i < (int)(sizeof parts / sizeof parts[0]); i++)
        n += card && card->label[parts[i].part] != NULL;
    SetRect(&box, px0 + px, py0 + px, px0 + px + bw, py0 + px + row * (n + 1) + px);
    fill_alpha(bits, w, h, &box, 0x080C0A, 0xB8);
    plain = font(px, 0);
    bold = font(px, 1);
    SetBkMode(dc, TRANSPARENT);
    old = (HFONT)SelectObject(dc, bold);
    y = box.top + px / 2;
    for (i = 0; i < (int)(sizeof parts / sizeof parts[0]); i++) {
        const char *label = card ? card->label[parts[i].part] : NULL;
        if (!label)
            continue;
        SelectObject(dc, bold);
        chip(dc, &parts[i], box.left + px / 2, y + (row - chh) / 2, chw, chh);
        SelectObject(dc, plain);
        text(dc, label, box.left + px / 2 + chw + px / 2, y, bw - chw - px * 3 / 2, row,
             DT_LEFT | DT_END_ELLIPSIS, INK);
        y += row;
    }
    text(dc, s_ps ? "Hold Tab or R1+Create: every control" : "Hold Tab or RB+Back: every control",
         box.left + px / 2, y, bw - px, row,
         DT_LEFT | DT_END_ELLIPSIS, DIM);
    SelectObject(dc, old);
    DeleteObject(plain);
    DeleteObject(bold);
    seal_alpha(bits, w, h, &box, 0xB8);
}

/* The window's shape, for the windshield spread (sb_input.c). */
volatile float tl_window_aspect;

/* The same prompts for the original controller, whose panel has a control for
 * each of them. */
static void real_hint(const TlSbGuide *g, int lamp, char *head, size_t nh, char *how, size_t n)
{
    const char *s = NULL;
    switch (g->step) {
    case TL_STEP_HATCH:      s = "The COCKPIT HATCH button, on the right block"; break;
    case TL_STEP_IGNITION:   s = "The IGNITION button, on the right block"; break;
    case TL_STEP_SWITCHES:   s = "Up, one after another. One that is already up: down, then up."; break;
    case TL_STEP_START:
        snprintf(head, nh, "Press Start");
        s = "The START button, on the right block";
        break;
    case TL_STEP_ENGINE:
        snprintf(head, nh, "Start the engine: press Start");
        s = "When all five bars are past the marker. Neutral, pedals up.";
        break;
    case TL_STEP_SHIFT:      s = "The gear lever, from N to 1"; break;
    case TL_STEP_ACCELERATE:
        snprintf(head, nh, "Press the accelerator to walk");
        s = "The right pedal";
        break;
    default:
        if (lamp)
            s = "The button that is blinking";
        break;
    }
    if (s)
        snprintf(how, n, "%s", s);
}

/* For 20 seconds after it is first seen. */
static int driver_notice(void)
{
    static ULONGLONG since;
    if (tl_sbc_state() != TL_SBC_NO_DRIVER) {
        since = 0;
        return 0;
    }
    if (!since)
        since = GetTickCount64();
    return GetTickCount64() - since < 20000;
}

static int layer(HDC dc, uint32_t *bits, int w, int h)
{
    static int last_key = -1, last_w, last_h, last_px, last_pw, last_mode;
    const TlSbGuide *g = tl_sb_guide();
    char head[80], how[120];
    int key, px, py, pw, ph, mode = 0, lamp = 0, notice = 0;

    if (h > 0)
        tl_window_aspect = (float)w / (float)h;
    head[0] = 0;
    how[0] = 0;
    s_ps = pad_is_ps();
    if (g->hints && !g->card) {
        switch (g->step) {
        case TL_STEP_HATCH:
            strcpy(head, "Close the cockpit hatch");
            strcpy(how, "Pad: Start     Keyboard: H or Enter");
            break;
        case TL_STEP_IGNITION:
            strcpy(head, "Turn on the ignition");
            strcpy(how, "Pad: Start     Keyboard: I or Enter");
            break;
        case TL_STEP_SWITCHES:
            snprintf(head, sizeof head, "Flip the five switches (%d of 5)", g->switches);
            strcpy(how, "Pad: Start flips them all     Keyboard: 6 7 8 9 0, or Enter");
            break;
        case TL_STEP_START:
            strcpy(head, s_ps ? "Press Options" : "Press Start");
            strcpy(how, "Pad: Start     Keyboard: Enter");
            break;
        case TL_STEP_ENGINE:
            strcpy(head, s_ps ? "Start the engine: hold Options" : "Start the engine: hold Start");
            strcpy(how, "It fires when all five bars are past the marker. Pedals up.");
            break;
        case TL_STEP_SHIFT:
            strcpy(head, "Shift to gear 1");
            strcpy(how, "Pad: D-pad up     Keyboard: Page Up");
            break;
        case TL_STEP_ACCELERATE:
            strcpy(head, g->classic ? "Hold the accelerator to walk" : "Push the left stick up to walk");
            strcpy(how, g->classic ? "Pad: RT.  Hold Tab or press RB+Back for all the controls."
                                   : "RT fires.  Hold Tab or press RB+Back for all the controls.");
            break;
        default:
            if (g->ask_lamp >= 0 && g->ask_lamp < 30) {
                /* "key / pad": only the pad part renamed */
                lamp = 1;
                const char *lh = s_lamps[g->ask_lamp].how, *slash = strstr(lh, " / ");
                char pad[64];
                strcpy(head, s_lamps[g->ask_lamp].name);
                if (slash)
                    snprintf(how, sizeof how, "%.*s / %s", (int)(slash - lh), lh, padw(slash + 3, pad, sizeof pad));
                else
                    strcpy(how, lh);
            }
            break;
        }
        if (g->real)
            real_hint(g, lamp, head, sizeof head, how, sizeof how);
        else if (!lamp)
            pad_hint(how, sizeof how);
    }
    /* The original controller is plugged in, but it can't work yet: say so
     * at the menus, where there is time to do something about it. */
    if (!head[0] && !g->card && !tl_sb_in_cockpit() && driver_notice()) {
        notice = 1;
        strcpy(head, "Steel Battalion controller found: it needs its driver");
        strcpy(how, "Press F10, then Controls > Setup guide");
    }
    /* The controls on screen: 1 beside the picture, 2 in a corner. */
    xbox_FramebufferPictureRect(w, h, &px, &py, &pw, &ph);
    if (!g->card && !g->real && tl_sb_onscreen() && tl_sb_in_cockpit() && tl_sb_controls_card())
        mode = px >= 150 && px * 100 >= w * 7 ? 1 : 2;
    if (!g->card && !head[0] && !mode) {
        last_key = -1;
        return 0;
    }
    key = g->card ? 1000000 + g->classic : g->step * 2 + g->classic + 100 * g->step * 100 + g->switches * 10000 + g->ask_lamp + 1;
    key = (key * 2 + s_ps) * 4 + (g->real != 0) * 2 + notice;
    if (key == last_key && w == last_w && h == last_h && px == last_px && pw == last_pw && mode == last_mode)
        return 1;
    last_key = key;
    last_w = w;
    last_h = h;
    last_px = px;
    last_pw = pw;
    last_mode = mode;
    memset(bits, 0, (size_t)w * h * 4);
    if (g->card) {
        paint_card(dc, bits, w, h);
        return 2;
    }
    if (mode == 1) {
        const FbControlsCard *card = (const FbControlsCard *)tl_sb_controls_card();
        char left[512] = "", right[512] = "";
        const char *nl = card->notes ? strchr(card->notes, '\n') : NULL;
        if (card->notes) {                  /* line 1 on the right, line 2 on the left */
            char line[512], named[512];
            snprintf(line, sizeof line, "%.*s", nl ? (int)(nl - card->notes) : (int)strlen(card->notes), card->notes);
            snprintf(right, sizeof right, "%s", padw(line, named, sizeof named));
            if (nl)
                snprintf(left, sizeof left, "%s", nl + 1);
        }
        paint_side(dc, bits, w, h, 0, px, s_left_parts, (int)(sizeof s_left_parts / sizeof s_left_parts[0]),
                   g->classic ? "CLASSIC" : "EASY PILOT", left);
        paint_side(dc, bits, w, h, px + pw, w - px - pw, s_right_parts,
                   (int)(sizeof s_right_parts / sizeof s_right_parts[0]), "CONTROLS", right);
    } else if (mode == 2) {
        paint_corner(dc, bits, w, h, px < 0 ? 0 : px, py < 0 ? 0 : py, pw > w ? w : pw);
    }
    if (head[0])
        paint_prompt(dc, bits, w, h, head, how);
    return 2;
}

void tl_sb_help_init(void)
{
    g_xbox_fb_layer_hook = layer;
}
