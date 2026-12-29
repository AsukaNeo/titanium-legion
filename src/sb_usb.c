/*
 * The original Steel Battalion controller, plugged into the PC with an
 * Xbox-to-USB adapter.
 *
 * It is USB 0A7B:D000, an Xbox (XID) device and not a HID one, so Windows has
 * no driver of its own for it. WinUSB, which ships with Windows, will carry
 * its reports once it has been bound to the controller (docs/controller.md,
 * "The real one"): 26 bytes on the interrupt IN endpoint, the lamps' 22 on
 * the interrupt OUT one. Those are the reports the game's own XPP exchanges
 * with it, so both go through untouched, and there is nothing to calibrate
 * here: the game has its own calibration.
 *
 * One thread does it all: looks for the controller, reads it, sends the lamps
 * when they change, and starts again when it is unplugged. Nobody here has the
 * controller, so steel_battalion_controller.log, beside the game, says what
 * was found at each step, and what it sent by the time it closed. (A player's
 * build has no stderr, and xbox_kernel.log opens later than this starts.)
 * Without a controller there is no such file.
 *
 * TL_SBC=0 leaves the controller alone. In a development build TL_SBC_PIPE
 * names a pipe that stands in for it (tools/debug/fake_sbc.py).
 */
#include <windows.h>
#include <winusb.h>
#include <initguid.h>
#include <cfgmgr32.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sb_usb.h"
#include "fb_game.h"                /* xboxrecomp src/video: the Controls rows */

#define SBC_ID       "USB\\VID_0A7B&PID_D000"
#define REPORT_IN    26
#define REPORT_OUT   22
#define READ_MS      50             /* how long a lamp change can wait on a read */
#define LOOK_MS      1500

/* {A5DCBF10-6530-11D2-901F-00C04FB951ED}: every USB device has this one. */
static const GUID s_usb_device_guid =
    { 0xA5DCBF10, 0x6530, 0x11D2, { 0x90, 0x1F, 0x00, 0xC0, 0x4F, 0xB9, 0x51, 0xED } };

static SRWLOCK s_lock = SRWLOCK_INIT;
static uint8_t s_report[REPORT_IN];
static uint8_t s_want[20];
static volatile LONG s_state = TL_SBC_ABSENT;
static volatile LONG s_on = 1, s_quit;
static HANDLE s_thread;

/* What the thread has open. */
static HANDLE s_file = INVALID_HANDLE_VALUE;
static WINUSB_INTERFACE_HANDLE s_usb;
static UCHAR s_in, s_out;
static int s_is_pipe;

/* ---- the settings row --------------------------------------------------- */

static const char *const s_onoff[] = { "Off", "On" };
static const char *const s_onoff_ini[] = { "0", "1" };

static int on_get(void) { return s_on != 0; }
static void on_set(int v) { InterlockedExchange(&s_on, v != 0); }

#define GROUP    "Steel Battalion controller"
#define ROW_HELP "Play with the original 40-button controller, on an Xbox-to-USB adapter. " \
                 "Experimental: it hasn't been tried on a real one yet.\n\n"
#define GUIDE    "https://github.com/AsukaNeo/titanium-legion#the-original-controller"

static const char *const s_help[] = {
    ROW_HELP "Now: not found on USB.",
    ROW_HELP "Now: found, but it needs its driver. Open the setup guide below.",
    ROW_HELP "Now: found, but it wouldn't open. Another program may be using it.",
    ROW_HELP "Now: connected. Move a control to start it.",
    ROW_HELP "Now: connected and working.",
};

static FbGameChoice s_choice = {
    "Use the original controller", GROUP, ROW_HELP,
    "controls", "steel_battalion_controller", "TL_SBC",
    2, s_onoff, s_onoff_ini, 1, on_get, on_set
};

/* Setting it up, from the menu: the steps, and the tool they need. */
static const FbGameLink s_guide = {
    "Setup guide", GROUP,
    "Opens the steps in your browser. The controller needs a driver set up once: WinUSB, which "
    "comes with Windows. It takes a few minutes and a free tool, Zadig.",
    "Open", GUIDE
};
static const FbGameLink s_zadig = {
    "Get the driver tool (Zadig)", GROUP,
    "Opens zadig.akeo.ie, the home of the free tool that sets up the driver. Follow the setup "
    "guide: it must be used on the Steel Battalion controller only (USB ID 0A7B D000).",
    "Open", "https://zadig.akeo.ie/"
};

static void set_state(LONG st)
{
    if (InterlockedExchange(&s_state, st) != st)
        s_choice.help = s_help[st];
}

int tl_sbc_state(void) { return (int)s_state; }

int tl_sbc_report(uint8_t *report)
{
    int ok;
    AcquireSRWLockShared(&s_lock);
    ok = s_state == TL_SBC_ACTIVE;
    if (ok)
        memcpy(report, s_report, REPORT_IN);
    ReleaseSRWLockShared(&s_lock);
    return ok;
}

void tl_sbc_lamps(const uint8_t *lamps)
{
    AcquireSRWLockExclusive(&s_lock);
    memcpy(s_want, lamps, sizeof s_want);
    ReleaseSRWLockExclusive(&s_lock);
}

/* ---- finding and opening it --------------------------------------------- */

/* To the log, which starts over with each run. This thread only. */
static void note(const char *fmt, ...)
{
    static FILE *f;
    static int tried;
    char line[300];
    SYSTEMTIME t;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    fprintf(stderr, "  [SBC] %s\n", line);
    if (!tried) {
        char path[MAX_PATH], *slash;
        tried = 1;
        GetModuleFileNameA(NULL, path, sizeof path);
        slash = strrchr(path, '\\');
        if (slash) {
            snprintf(slash + 1, sizeof path - (size_t)(slash + 1 - path), "steel_battalion_controller.log");
            f = fopen(path, "w");
        }
    }
    if (f) {
        GetLocalTime(&t);
        fprintf(f, "%02u:%02u:%02u  %s\n", t.wHour, t.wMinute, t.wSecond, line);
        fflush(f);
    }
}

/* Say it once, not on every look. */
static void say(const char *what)
{
    static char last[200];
    if (strcmp(last, what)) {
        snprintf(last, sizeof last, "%s", what);
        note("%s", what);
    }
}

static int find_pipes(void)
{
    USB_INTERFACE_DESCRIPTOR d;
    UCHAR i;
    s_in = s_out = 0;
    if (!WinUsb_QueryInterfaceSettings(s_usb, 0, &d))
        return 0;
    for (i = 0; i < d.bNumEndpoints; i++) {
        WINUSB_PIPE_INFORMATION p;
        if (!WinUsb_QueryPipe(s_usb, 0, i, &p) || p.PipeType != UsbdPipeTypeInterrupt)
            continue;
        if (USB_ENDPOINT_DIRECTION_IN(p.PipeId))
            s_in = p.PipeId;
        else
            s_out = p.PipeId;
        note("endpoint %02X, %u bytes, interval %u", p.PipeId, p.MaximumPacketSize, p.Interval);
    }
    return s_in != 0;
}

static int open_path(const char *path)
{
    ULONG ms = READ_MS;
    s_file = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                         OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED, NULL);
    if (s_file == INVALID_HANDLE_VALUE)
        return 0;
    if (WinUsb_Initialize(s_file, &s_usb)) {
        if (find_pipes()) {
            WinUsb_SetPipePolicy(s_usb, s_in, PIPE_TRANSFER_TIMEOUT, sizeof ms, &ms);
            if (s_out)
                WinUsb_SetPipePolicy(s_usb, s_out, PIPE_TRANSFER_TIMEOUT, sizeof ms, &ms);
            return 1;
        }
        WinUsb_Free(s_usb);
        SetLastError(ERROR_NOT_SUPPORTED);
    }
    s_usb = NULL;
    {
        DWORD err = GetLastError();
        CloseHandle(s_file);
        s_file = INVALID_HANDLE_VALUE;
        SetLastError(err);
    }
    return 0;
}

/* Every present path of one interface class on this device. */
static int open_class(const char *dev, const GUID *guid)
{
    char list[1024];
    const char *p;
    list[0] = list[1] = 0;
    if (CM_Get_Device_Interface_ListA((LPGUID)guid, (DEVINSTID_A)dev, list, sizeof list,
                                      CM_GET_DEVICE_INTERFACE_LIST_PRESENT) != CR_SUCCESS)
        return 0;
    for (p = list; *p; p += strlen(p) + 1)
        if (open_path(p))
            return 1;
    return 0;
}

/* The interface classes whoever bound WinUSB gave the device: Zadig makes a
 * new one each time, so they are read from the device's own key. */
static int open_registered(const char *dev, DEVINST inst)
{
    static const char *const names[] = { "DeviceInterfaceGUIDs", "DeviceInterfaceGUID" };
    HKEY k;
    int n, ok = 0;
    if (CM_Open_DevNode_Key(inst, KEY_READ, 0, RegDisposition_OpenExisting, &k,
                            CM_REGISTRY_HARDWARE) != CR_SUCCESS)
        return 0;
    for (n = 0; n < 2 && !ok; n++) {
        char val[512];
        DWORD size = sizeof val - 2, type = 0;
        const char *p;
        if (RegQueryValueExA(k, names[n], NULL, &type, (BYTE *)val, &size) != ERROR_SUCCESS
            || (type != REG_SZ && type != REG_MULTI_SZ))
            continue;
        val[size] = val[size + 1] = 0;
        for (p = val; *p && !ok; p += strlen(p) + 1) {
            unsigned d[11];
            GUID g;
            int i;
            if (sscanf(p, "{%8x-%4x-%4x-%2x%2x-%2x%2x%2x%2x%2x%2x}", &d[0], &d[1], &d[2], &d[3], &d[4],
                       &d[5], &d[6], &d[7], &d[8], &d[9], &d[10]) != 11)
                continue;
            g.Data1 = d[0];
            g.Data2 = (unsigned short)d[1];
            g.Data3 = (unsigned short)d[2];
            for (i = 0; i < 8; i++)
                g.Data4[i] = (unsigned char)d[3 + i];
            ok = open_class(dev, &g);
        }
    }
    RegCloseKey(k);
    return ok;
}

static int open_controller(void)
{
    char ids[1024], service[64], line[200];
    const char *dev;
    DEVINST inst;
    ULONG size = sizeof service;

#ifndef TL_RELEASE
    {
        const char *pipe = getenv("TL_SBC_PIPE");
        if (pipe && !strcmp(pipe, "nodriver")) {    /* to see the notice */
            set_state(TL_SBC_NO_DRIVER);
            return 0;
        }
        if (pipe && *pipe) {
            s_file = CreateFileA(pipe, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
            s_is_pipe = s_file != INVALID_HANDLE_VALUE;
            if (s_is_pipe)
                say("a pipe stands in for the controller");
            return s_is_pipe;
        }
    }
#endif
    ids[0] = 0;
    if (CM_Get_Device_ID_ListA(SBC_ID, ids, sizeof ids,
                               CM_GETIDLIST_FILTER_ENUMERATOR | CM_GETIDLIST_FILTER_PRESENT) != CR_SUCCESS
        || !ids[0]) {
        set_state(TL_SBC_ABSENT);
        return 0;
    }
    for (dev = ids; *dev; dev += strlen(dev) + 1) {
        if (CM_Locate_DevNodeA(&inst, (DEVINSTID_A)dev, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS)
            continue;
        SetLastError(0);
        if (open_registered(dev, inst) || open_class(dev, &s_usb_device_guid)) {
            snprintf(line, sizeof line, "opened %s", dev);
            say(line);
            return 1;
        }
        {
            DWORD err = GetLastError();
            service[0] = 0;
            size = sizeof service;
            if (CM_Get_DevNode_Registry_PropertyA(inst, CM_DRP_SERVICE, NULL, service, &size, 0) != CR_SUCCESS)
                service[0] = 0;
            snprintf(line, sizeof line, "%s is there, but didn't open: driver %s, error %lu", dev,
                     service[0] ? service : "none", err);
            say(line);
            set_state(_stricmp(service, "WinUSB") ? TL_SBC_NO_DRIVER : TL_SBC_BUSY);
        }
    }
    return 0;
}

static void close_controller(void)
{
    if (s_usb)
        WinUsb_Free(s_usb);
    s_usb = NULL;
    if (s_file != INVALID_HANDLE_VALUE)
        CloseHandle(s_file);
    s_file = INVALID_HANDLE_VALUE;
    s_is_pipe = 0;
}

/* ---- talking to it ------------------------------------------------------ */

/* Bytes read, 0 when nothing came in time, -1 when it has gone. */
static int read_report(uint8_t *buf, ULONG max)
{
    ULONG n = 0;
    if (s_is_pipe) {
        DWORD got = 0, waiting = 0;
        if (!PeekNamedPipe(s_file, NULL, 0, NULL, &waiting, NULL))
            return -1;
        if (waiting < REPORT_IN) {
            Sleep(4);
            return 0;
        }
        return ReadFile(s_file, buf, REPORT_IN, &got, NULL) ? (int)got : -1;
    }
    if (WinUsb_ReadPipe(s_usb, s_in, buf, max, &n, NULL))
        return (int)n;
    return GetLastError() == ERROR_SEM_TIMEOUT ? 0 : -1;
}

/* What the console sends: 00 16, then a nibble a lamp. */
static int send_lamps(const uint8_t *lamps)
{
    uint8_t out[REPORT_OUT] = { 0, REPORT_OUT };
    ULONG n = 0;
    memcpy(out + 2, lamps, 20);
    if (s_is_pipe)
        return WriteFile(s_file, out, sizeof out, &n, NULL);
    return s_out && WinUsb_WritePipe(s_usb, s_out, out, sizeof out, &n, NULL);
}

/* What it has sent so far: enough to see from a player's log whether every
 * control arrives, where the levers rest and how far they reach. */
static struct {
    unsigned reports;
    uint8_t first[REPORT_IN], buttons[5];
    int low[8], high[8];            /* bytes 8-23, a word each, the top byte */
    unsigned gears, tuner;          /* a bit for each position */
} s_seen;

static void seen(const uint8_t *r)
{
    int i;
    if (!s_seen.reports++) {
        memcpy(s_seen.first, r, REPORT_IN);
        for (i = 0; i < 8; i++)
            s_seen.low[i] = 999, s_seen.high[i] = -999;
    }
    for (i = 0; i < 5; i++)
        s_seen.buttons[i] |= r[2 + i];
    for (i = 0; i < 8; i++) {
        int v = i >= 2 && i <= 4 ? (int8_t)r[9 + 2 * i] : r[9 + 2 * i];
        if (v < s_seen.low[i]) s_seen.low[i] = v;
        if (v > s_seen.high[i]) s_seen.high[i] = v;
    }
    s_seen.gears |= 1u << ((r[25] + 2) & 31);       /* R N - 1 2 3 4 5 */
    s_seen.tuner |= 1u << (r[24] & 15);
}

static void seen_note(void)
{
    static const char *const name[8] = { "aim X", "aim Y", "rotation", "sight X", "sight Y",
                                         "left pedal", "middle pedal", "right pedal" };
    int i, at[8];
    if (!s_seen.reports)
        return;
    for (i = 0; i < 8; i++)
        at[i] = i >= 2 && i <= 4 ? (int8_t)s_seen.first[9 + 2 * i] : s_seen.first[9 + 2 * i];
    note("%u reports; buttons seen %02X %02X %02X %02X %02X, gears %02X, tuner %04X", s_seen.reports,
         s_seen.buttons[0], s_seen.buttons[1], s_seen.buttons[2], s_seen.buttons[3], s_seen.buttons[4],
         s_seen.gears, s_seen.tuner);
    for (i = 0; i < 8; i++)
        note("%-12s %4d to %4d, at first %d", name[i], s_seen.low[i], s_seen.high[i], at[i]);
}

static void run_controller(void)
{
    uint8_t buf[64], lit[20], want[20];
    int first = 1, known = 0, lamp_errors = 0;

    set_state(TL_SBC_WAITING);
    while (!s_quit && s_on) {
        int n = read_report(buf, sizeof buf);
        if (n < 0) {
            char line[80];
            snprintf(line, sizeof line, "the controller has gone (error %lu)", GetLastError());
            say(line);
            seen_note();
            return;
        }
        if (n > 0 && first) {
            char hex[sizeof buf * 3 + 1] = "";
            int i;
            first = 0;
            for (i = 0; i < n; i++)
                snprintf(hex + 3 * i, 4, " %02X", buf[i]);
            note("first report, %d bytes:%s", n, hex);
            if (n != REPORT_IN)
                say("that isn't the 26 bytes the game reads: ignoring those");
        }
        if (n == REPORT_IN) {
            AcquireSRWLockExclusive(&s_lock);
            memcpy(s_report, buf, REPORT_IN);
            ReleaseSRWLockExclusive(&s_lock);
            set_state(TL_SBC_ACTIVE);
            seen(buf);
        }
        AcquireSRWLockShared(&s_lock);
        memcpy(want, s_want, sizeof want);
        ReleaseSRWLockShared(&s_lock);
        if (lamp_errors < 5 && (!known || memcmp(want, lit, sizeof want))) {
            if (send_lamps(want)) {
                memcpy(lit, want, sizeof lit);
                known = 1;
                lamp_errors = 0;
            } else if (++lamp_errors == 5) {
                char line[80];
                snprintf(line, sizeof line, "the lamps don't take (error %lu): leaving them", GetLastError());
                say(line);
            }
        }
    }
    memset(want, 0, sizeof want);           /* leave it dark */
    if (lamp_errors < 5)
        send_lamps(want);
    seen_note();
}

static DWORD WINAPI sbc_thread(void *arg)
{
    (void)arg;
    while (!s_quit) {
        int i;
        if (s_on && open_controller()) {
            run_controller();
            set_state(TL_SBC_ABSENT);
            close_controller();
        } else if (!s_on)
            set_state(TL_SBC_ABSENT);
        for (i = 0; i < LOOK_MS / 50 && !s_quit; i++)
            Sleep(50);
    }
    return 0;
}

static void sbc_stop(void)
{
    InterlockedExchange(&s_quit, 1);
    if (s_thread)
        WaitForSingleObject(s_thread, 400);
}

void tl_sbc_init(void)
{
    if (s_thread)
        return;
    xbox_FbAddChoice(&s_choice);
    xbox_FbAddLink(&s_guide);
    xbox_FbAddLink(&s_zadig);
    s_thread = CreateThread(NULL, 0, sbc_thread, NULL, 0, NULL);
    atexit(sbc_stop);
}

/* The window ends the process with ExitProcess, which skips atexit; the
 * toolkit has one hook for that, and its owner's summary still has to run. */
void tl_sbc_at_window_exit(const char *why)
{
    extern void xbox_missing_summary(const char *why);
    sbc_stop();
    xbox_missing_summary(why);
}
