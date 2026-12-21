# Development notes

For working on Titanium Legion itself. Playing it needs only the
[README](../README.md).

## The toolkit and its patch

The toolkit sits next to this folder in `../xboxrecomp`: upstream
[xboxrecomp](https://github.com/sp00nznet/xboxrecomp) v0.19.0 with
`patches/xboxrecomp-local.patch` applied. The patch is Aggro Royale's, plus
the Steel Battalion controller in `src/usb/usb_gamepad.c` (and a guard in
`ohci.c` so its lamp report isn't taken for rumble), cooperative thread
suspend, FATX overwrite semantics, the infinite-w clamp for the Bink movies,
16-bit colour targets, float depth, depth-only passes and the shadow compare
on the GPU, and the neighbouring-texture case in `nv2a_gpu_d3d11.cpp`. Two
fixes from other ports' toolkits too: a thread created suspended waits for
`NtResumeThread`, and the critical-section shadow table frees idle slots when it
fills (Takedawn's, MIT) instead of letting every later lock go unlocked.
From the other AsukaNeo ports' toolkits: the Vulkan renderer, SMAA, FSR 1 and
HUD upscaling (AgesGT Offline's), the window icon, and IronWing's fixes for a
freeze in D3D's fence wait (DMA GET follows the pushbuffer walker, the fence is
published before a software interrupt, events count their sets), its
thread-suspend and heap fixes, and the CPU rasteriser's composite matrix.

The Vulkan renderer builds with or without the Vulkan SDK: without it, CMake
fetches the Vulkan headers and glslang (`-DXBOXRECOMP_VULKAN=OFF` leaves it
out). Vulkan is the default renderer (`[display] renderer=vulkan`); Direct3D 11
is `renderer=gpu`. Vulkan used to hold 20 fps in Mission 00 where Direct3D 11
held 25-30: it waited on every visibility test. With those answered later (and
`RECOMP_VIS_SYNC=1` for the old wait) both hold 28-30 against the game's 30.
Vulkan falls back to Direct3D 11 if it won't start; `software` is the CPU.

```bash
git clone -b v0.19.0 https://github.com/sp00nznet/xboxrecomp ../xboxrecomp
```

```bash
git -C ../xboxrecomp apply ../titanium-legion/patches/xboxrecomp-local.patch
```

The game goes in `game/` (`default.xbe` and `Media`), from your own disc.

In Git Bash:

```bash
./lift.sh
```

```bash
cmake -S . -B build -A x64
```

```bash
cmake --build build --config Release --parallel
```

`./run.sh <name> [watchdog s] [kill after s]` runs the build with its log in
`logs/<name>.log`. For screenshots, set `RECOMP_SCREENSHOT_EVERY=<seconds>`;
they land in `screenshots/`.

## Scripted input

For scripted runs, `TL_SB_SCRIPT="<ms>:<control>[+<control>][:<hold>],..."`
(or `@file`) works the controller on a timeline. Controls are bit numbers,
`AXP AXN AYP AYN` (aiming lever), `ROTP ROTN`, `SXP SXN SYP SYN` (sight
change), `PL PM PR` (pedals), `GR GN G1`-`G5` (gear) and `T<n>` (tuner).
`TL_SB_LAMP_LOG=1` logs the lamps. `TL_SB_LIVE=<file>` presses each line
appended to the file while the game runs (`CLEAR` lets go of everything
held; a hold over a second is a latch and doesn't hold up the next line).

The game blinks the lamp of the button it wants next (`TL_SB_LAMP_LOG=1`
shows them: lamp 1 is the hatch, 2 Ignition, 3 Start). `TL_SB_PEEK=1` prints
what the game made of the controller every 2 s (its gear, and the virtual
pad it builds from the report).

## Notes for this title

- `RECOMP_ASYNC_IO=1` is built in. The loader reads its first archive through an
  asynchronous handle and only finishes if the read went pending. A read
  answered synchronously hangs it forever at `0x000C84C1`.
- D3D's device pointer is `0x0021AFE0`; the fence fields are at +0x30/+0x34
  (XDK 4627, as in Aggressive Inline). BlockOnFence starts at `0x00211E11`.
- `seg00`-`seg50` are mission data loaded with `XeLoadSection`, not code.
- The engine-start check is `sub_0008A970`: bars at `0x55D8DC` (five
  floats) swing between a floor (`0x55D8B4`) and a jittering cap
  (`0x55D8C8`); Start succeeds when all five are at or above the marker at
  `0x55D984`.
- `0x000B0B30`/`B50`/`B70` are thunks that jump through a five-state table
  (`[obj+0x15E]`) at `0x2DCE28`/`3C`/`50`. They're reached only through an
  object's update pointer (`+0x14C`), so the sweep misses them; they're
  seeded.
- The whole depth buffer is float Z16 (control0 bit 12, range 0-511.9375). The
  shadow map is one too, 2048x2048 with no colour target, sampled as format
  0x31 in a projective stage with `SET_SHADOW_DEPTH_FUNC` 4: lit where the
  map's depth is greater than the coordinate's. The back end holds float Z16
  as z/511.9375 in D32_FLOAT and never reads it back to guest memory. The
  pass biases itself with polygon offset, so `RECOMP_POFS=1` is built in.
- The HUD is drawn with lines. `RECOMP_GPU_LINES=1` (built in) sends them to
  the GPU; on the CPU each batch wrote every GPU surface back to guest memory.
- The main monitor is composited into a 512x512 target from the view
  (another 512x512 target) and a 200x200 noise target whose last rows run
  into the composite target's first ones (pitch 832, packed 0x28000 bytes
  apart). The toolkit's D3D11 back end used to refuse that as feedback and
  send the composite to the CPU, which drew grey static; it now lets a
  texture that only runs into a target's first rows through. Whether the
  two land next to each other depends on the heap, so it came and went
  between runs.
- The dialogue boxes, the continue menu's question and the menus' help line
  are XFONT text. `sub_0004F500` makes a 1024x1024 surface (`*0x4CA120`) the
  render target, clears it, and XFONT's TextOut (`sub_00195455`) draws each
  line into it with the CPU, through the tiled alias (`0xF0000000 |
  physical`, the same bytes as the contiguous address). The GPU clear made the
  surface a D3D11 target, newer than guest memory, so the text was never
  reloaded and the boxes came up empty. `recomp_manual.c` now does that one
  clear in guest memory instead, and the GPU samples the surface as a texture.
  Publishing the surface from the game's thread instead removed the D3D11
  device: the back end's calls belong to its own thread.
- Each sortie's start-up begins with the gear in neutral and the switches off,
  and only lamps past the first four (or two at once) count as the systems
  booting: an eject press lit lamp 0 at the checklist, and the prompt went
  away with the checklist still up.
