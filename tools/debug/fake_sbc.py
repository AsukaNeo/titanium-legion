"""A stand-in for the original Steel Battalion controller, for src/sb_usb.c.

    py -3 fake_sbc.py <pipe name> <command file> <log file>

Serves \\\\.\\pipe\\<pipe name>; start the game (a development build) with
TL_SBC_PIPE set to that path. It sends a 26-byte report 125 times a second,
as the controller would, and logs each 22-byte lamp report it gets back.
Lines appended to the command file work the controls:

    <control>[+<control>...][:<hold ms>]     press, 150 ms unless given
    toggle <n> <0|1>    gear <R|N|1-5|0>     tuner <0-15>
    pedal <L|M|R> <0-65535>                  unplug   plug   quit

Controls are button numbers (0-38, src/sb_input.h) or AXP AXN AYP AYN ROTP
ROTN SXP SXN SYP SYN for a lever at full throw. Windows only.
"""
import ctypes as C, struct, sys, time

k = C.WinDLL("kernel32", use_last_error=True)
k.CreateNamedPipeW.restype = C.c_void_p
k.CreateNamedPipeW.argtypes = [C.c_wchar_p] + [C.c_uint32] * 6 + [C.c_void_p]
for f in ("ConnectNamedPipe", "WriteFile", "ReadFile", "PeekNamedPipe", "CloseHandle"):
    getattr(k, f).argtypes = {"ConnectNamedPipe": [C.c_void_p, C.c_void_p],
        "WriteFile": [C.c_void_p, C.c_char_p, C.c_uint32, C.c_void_p, C.c_void_p],
        "ReadFile": [C.c_void_p, C.c_void_p, C.c_uint32, C.c_void_p, C.c_void_p],
        "PeekNamedPipe": [C.c_void_p, C.c_void_p, C.c_uint32, C.c_void_p, C.c_void_p, C.c_void_p],
        "CloseHandle": [C.c_void_p]}[f]

name, cmdfile, logfile = sys.argv[1:4]
log = open(logfile, "w", buffering=1)
toggles, gear, tuner, pedal = [0] * 5, 0xFF, 0, {"L": 0, "M": 0, "R": 0}
held = {}                       # control -> time it is let go
queue, pos, free, plugged, quit_ = [], 0, 0.0, True, False
t0 = time.time()


def say(s):
    log.write(f"{time.time() - t0:8.3f} {s}\n")


def report(now):
    bits = sum(1 << (34 + i) for i, v in enumerate(toggles) if v)
    ax = {}
    for c, end in list(held.items()):
        if now >= end:
            del held[c]
        elif c.isdigit():
            bits |= 1 << int(c)
        else:
            ax[c[:-1]] = 1 if c[-1] == "P" else -1
    r = bytearray(26)
    r[1] = 26
    r[2:7] = bits.to_bytes(5, "little")
    # 10-bit converters, in the top of each word, resting a little off centre
    # as worn potentiometers do.
    struct.pack_into("<H", r, 8, (0x1FD + 0x1F0 * ax.get("AX", 0)) << 6)
    struct.pack_into("<H", r, 10, (0x203 - 0x1F0 * ax.get("AY", 0)) << 6)
    struct.pack_into("<h", r, 12, (2 + 0x1F0 * ax.get("ROT", 0)) << 6)
    struct.pack_into("<h", r, 14, (-3 + 0x1F0 * ax.get("SX", 0)) << 6)
    struct.pack_into("<h", r, 16, (1 - 0x1F0 * ax.get("SY", 0)) << 6)
    struct.pack_into("<HHH", r, 18, pedal["L"] & 0xFFC0, pedal["M"] & 0xFFC0, pedal["R"] & 0xFFC0)
    r[24] = tuner
    r[25] = gear
    return bytes(r)


def commands(now):
    global pos, free, gear, tuner, plugged, quit_
    try:
        with open(cmdfile, "rb") as f:
            f.seek(pos)
            data = f.read()
    except OSError:
        return
    end = data.rfind(b"\n") + 1
    pos += end
    queue.extend(s for s in data[:end].decode().split("\n") if s.strip())
    while queue and now >= free:
        s = queue.pop(0).strip()
        w = s.split()
        say("> " + s)
        if w[0] == "toggle":
            toggles[int(w[1])] = int(w[2])
        elif w[0] == "gear":
            gear = {"R": 0xFE, "N": 0xFF}.get(w[1]) or int(w[1])
        elif w[0] == "tuner":
            tuner = int(w[1])
        elif w[0] == "pedal":
            pedal[w[1]] = int(w[2])
        elif w[0] in ("plug", "unplug"):
            plugged = w[0] == "plug"
        elif w[0] == "quit":
            quit_ = True
        else:
            c, _, ms = s.partition(":")
            ms = int(ms or 150)
            for x in c.split("+"):
                held[x] = now + ms / 1000
            free = now + ms / 1000 + 0.2


while not quit_:
    if not plugged:
        commands(time.time())
        time.sleep(0.05)
        continue
    h = k.CreateNamedPipeW("\\\\.\\pipe\\" + name, 3, 1, 1, 26 * 4, 22 * 64, 0, None)   # no-wait
    n = C.c_uint32()
    while plugged and not quit_:
        k.ConnectNamedPipe(h, None)
        if C.get_last_error() == 535:
            break
        commands(time.time())
        time.sleep(0.05)
    say("connected")
    sent, last = 0, None
    while plugged and not quit_:
        now = time.time()
        commands(now)
        ok = k.WriteFile(h, report(now), 26, C.byref(n), None)
        sent += bool(ok) and n.value == 26
        avail = C.c_uint32()
        k.PeekNamedPipe(h, None, 0, None, C.byref(avail), None)
        while avail.value >= 22:
            b = C.create_string_buffer(22)
            k.ReadFile(h, b, 22, C.byref(n), None)
            avail.value -= 22
            if b.raw != last:
                last = b.raw
                say("lamps " + b.raw.hex())
        if not ok:                              # what it said last is read by now
            break
        time.sleep(0.008)
    say(f"disconnected after {sent} reports")
    k.CloseHandle(h)
