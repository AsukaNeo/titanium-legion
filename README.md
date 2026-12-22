<p align="center">
  <img src="assets/titanium-legion-logo-credit.png" alt="Titanium Legion" width="480">
</p>

<p align="center">
  <b>A recompilation of <i>Steel Battalion</i> for the original Xbox, running natively on Windows.</b><br>
  You bring your own copy of the game.
</p>

<p align="center">
  <a href="https://github.com/AsukaNeo/titanium-legion/releases"><img alt="Preview builds" src="https://img.shields.io/github/v/release/AsukaNeo/titanium-legion?include_prereleases&label=preview&color=E8A020"></a>
  <img alt="Status: alpha, in progress" src="https://img.shields.io/badge/status-alpha%2C%20in%20progress-orange">
  <img alt="Platform: Windows" src="https://img.shields.io/badge/platform-Windows-blue">
  <img alt="Original: Xbox" src="https://img.shields.io/badge/original-Xbox-107C10">
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-lightgrey"></a>
</p>

<p align="center">
  <a href="https://decompbuddy.com/games/steel-battalion-titanium-legion-xbox"><img alt="Listed on Decomp Buddy" src="https://decompbuddy.com/badge.svg"></a>
  <a href="https://decompbuddy.com/games/steel-battalion-titanium-legion-xbox?install"><img alt="Install With Decomp Buddy" src="https://decompbuddy.com/install-button.svg"></a>
</p>

<p align="center">
  <a href="https://github.com/AsukaNeo/titanium-legion/releases"><b>Preview builds</b></a>
  &nbsp;·&nbsp; <a href="#status">Status</a>
  &nbsp;·&nbsp; <a href="#getting-started">Getting started</a>
  &nbsp;·&nbsp; <a href="#easy-pilot">Easy Pilot</a>
  &nbsp;·&nbsp; <a href="#if-something-goes-wrong">Troubleshooting</a>
  &nbsp;·&nbsp; <a href="https://github.com/AsukaNeo/titanium-legion/issues">Report a bug</a>
  &nbsp;·&nbsp; <a href="#more-ports">More ports</a>
  &nbsp;·&nbsp; <a href="https://ko-fi.com/asukaneo">Support on Ko-fi</a>
</p>

> [!WARNING]
> **This is an in-progress alpha, not a finished port.** The first mission plays
> on a normal controller, but expect rough edges: the cockpit's top map draws in
> the wrong colours, the frame rate dips into the low 20s, and only one person
> has played it by hand, on one controller. Things will change, break and get
> fixed from one build to the next. If you try it, please
> [open an issue](https://github.com/AsukaNeo/titanium-legion/issues) for
> anything you hit.

## About

*Steel Battalion* (2002) put you in the cockpit of a walking tank, a Vertical
Tank, with a controller made for it alone: two sticks, three pedals, a gear lever
and about 40 buttons, including an eject button under a flip cover. **Titanium
Legion** turns the game's own Xbox code into C and compiles it for a modern PC,
so it runs natively, no emulator. Since few people still have that controller,
it plays on an ordinary pad and the keyboard instead, with
[Easy Pilot](#easy-pilot) to make the cockpit manageable. Nothing from the game
is included here.

## What you get

| | Xbox | Titanium Legion |
|---|---|---|
| Resolution | 640x480 | Up to 8x (5120x3840) |
| Frame rate | 30 in the cockpit | The game's 30, with frame generation up to your display's refresh rate |
| Image options | None | Anisotropic filtering, sharpening, SMAA or FXAA, AMD FSR 1 upscaling, HUD upscaling |
| Display | Your TV | Windowed or fullscreen, 4:3 or a wider cockpit |
| Controls | The Steel Battalion controller | An Xbox-style pad and the keyboard, with Easy Pilot |
| Saves | The console's hard drive | A `saves` folder next to the exe |

## Status

- ✅ Campaign: create or load a pilot, and Mission 00 from the start-up to its end, into the story scenes and the next sortie
- ✅ The cockpit start-up, walking, aiming, the weapons, Bink movies, the dialogue boxes
- ✅ GPU renderer (Vulkan, or Direct3D 11 from the settings) with the cockpit's float depth, shadows and HUD lines, up to 8x the Xbox's resolution
- ✅ Easy Pilot: the cockpit on a normal pad, with prompts through the start-up
- ✅ A title screen and a settings menu (also over the game on F10) shared by every AsukaNeo port
- ✅ Widescreen: the cockpit widens to 3:2, as far as its model goes, with menus and films at 4:3; an **Outside view** setting shows more of the battlefield through the windshield
- ✅ The top monitor's radar map in its own dim green
- 🚧 The frame rate: about 25-30 in the cockpit (the game draws 30), dipping into the low 20s
- 🚧 With all 8 pilot slots full, or a blank pilot name, the screen dims and nothing says why
- 🚧 Only Mission 00 has really been played; little beyond it has been tried
- 🚧 Hand-tested by one person on one controller; the classic layout and most of the keyboard panel only by script
- ⛔ The original Steel Battalion controller isn't supported yet

It has only been tested on an NVIDIA GeForce RTX 5080. Reports from other
graphics cards are very welcome.

## Getting started

**What you need:**

- *Steel Battalion* for the original Xbox, the **North American release**, as a
  disc image (`.iso`) or its files (`default.xbe` and the media folder)
- 64-bit Windows 10 or 11 and a graphics card that does Vulkan 1.3 or Direct3D 11
- An Xbox-style controller (recommended)

Only this release works, because Titanium Legion is built from its exact
program. You can check your copy before downloading:

| | |
|---|---|
| Region | North America |
| Title ID | 43430002 |
| `default.xbe` SHA-1 | `338b3e1022f6e4e6a55aee430e091af8113f660e` |

**Then:**

1. Grab the latest preview, `TitaniumLegion-…-windows-x64.zip`, from
   [Releases](https://github.com/AsukaNeo/titanium-legion/releases) and unzip it
   wherever you like (not Program Files). Each preview is a snapshot of work in
   progress, so expect the next one to change things.
2. Run `titanium_legion.exe` and point it at your disc image or `default.xbe`,
   or drop either onto the exe. It checks that it's the right release first.
3. You'll land on the title card: Play, Easy Pilot, Settings or Exit.

## Easy Pilot

Easy Pilot is on by default. The left stick walks and picks the gears for you,
the triggers fire and lock on, and prompts take you through the start-up, one
**Start** press a step. From the title card to walking:

1. Choose **Play**, then press **A** or **Start** at the game's title.
2. Choose **CAMPAIGN**, then **LIST AS NEW** for a new pilot or **LISTED PILOT**
   for a saved one. In menus the left stick or d-pad moves, **A** or **Start**
   accepts, and **X** goes back.
3. For a new pilot, pick each letter of the name and accept it, go down to
   **COMPLETE**, then accept the birth date and **YES**. Pick the mission: the
   pilot is only saved at this point, so quitting earlier loses it.
4. Press **Start** to skip the intro movie.
5. In the cockpit, follow the prompt at the bottom of the screen and press
   **Start** for each step: hatch, ignition, switches and systems.
6. When the five diagnostics bars rise and fall, **hold Start**. It presses for
   you the moment all five are past the marker, and the engine starts.
7. Push the **left stick** up to walk, further for a higher gear. Pull it back to
   brake, and keep it back to reverse.
8. Aim with the **right stick**, fire with **RT** and lock on with **LT**.

Hold **Tab**, or press **RB+Back**, for a card of every control in the game.
To play the original way, without the prompts, turn Easy Pilot off on the title
card, in the settings or with **F7**.

## Controls

| Pad | Easy Pilot |
|---|---|
| Left stick | Walk (the gears follow it), brake and reverse, turn |
| Right stick | Aim; click: sight change |
| RT / LT / LB | Main weapon / Lock on / Slide step |
| A / X / B / Y | Sub weapon / Weapon con main / sub / Magazine change |
| D-pad | Map zoom, sub monitor mode, main monitor zoom |
| RB + A / B / X / Y | Chaff / Extinguisher / Night scope / Override |
| Start | The next start-up step |
| Back | Multi-monitor open-close |

Aiming is tuned for a thumbstick rather than the original's flight-stick lever:
small moves stay small, and holding the stick at its edge speeds the aim up for
fast turns. Push up to aim up; the game's own flight-stick direction is one
setting away.

The keyboard works the rest of the cockpit panel: **H** hatch, **I** ignition,
**6-0** the toggle switches, **1-5** comms, **Shift+Backspace** eject, and more.
[docs/controls.md](docs/controls.md) has every control, the classic layout, and
how to start the VT by hand.

| Key | What it does |
|---|---|
| F10 | Settings menu |
| Tab (hold) | The controls card |
| F9 | Pilot view: the main monitor fills the window |
| Alt+Enter or F11 | Windowed or fullscreen |
| F12 | Screenshot |

## Settings

Press **F10** at any time, or choose Settings on the title card:

- **Fullscreen**, **VSync**, **Scale** (fit, integer or stretch) and the
  **Filter** used to scale the picture to your window
- **Widescreen**: the cockpit drawn wider (3:2, as far as its model goes;
  a 16:9 screen keeps thin bars), menus and films at 4:3, and **Outside view**
  (Standard, Wider or Widest) for more of the battlefield through the
  windshield, with or without widescreen
- **Renderer**: Vulkan or Direct3D 11 on the GPU, or the console's way on the
  CPU. Vulkan is the default, and falls back to Direct3D 11 if it won't start
- **Render resolution**: up to 8x the Xbox's (5120x3840)
- **Anisotropic filtering** up to 16x, **Sharpening**, **Anti-aliasing** (SMAA
  or FXAA), **FSR 1** as the window filter, **HUD and menu upscaling** and
  **Brightness**
- **Frame generation** (on by default: the game runs at its own 30 a second and
  the window shows made frames up to your display's refresh) and an **FPS
  counter**
- **Controls**: **Easy Pilot**, **Look up/down**, **Aim sensitivity**, **Aim
  acceleration**, a **Controls reference** card, **Controls on screen**, **Rumble**, **stick dead zone**,
  **square stick** and **PlayStation pads**
- **Master volume**, **Take screenshot**, **Save settings**, **Exit to Windows**

Settings that only take effect when the game starts offer a restart.
Everything is saved to `titaniumlegion.ini` next to the exe.

## If something goes wrong

**Windows or my antivirus warns about the exe.** The exe isn't code signed, so
SmartScreen may say it's from an unknown publisher (More info → Run anyway).
Windows 11's Smart App Control blocks unsigned programs outright, so you'd have
to turn it off. You can always [build it yourself](#building-it-yourself).

**"Not the supported version".** Only the North American release works,
because Titanium Legion is built from that exact program.

**The screen dims at pilot entry and nothing happens.** All 8 pilot slots are
full, or the pilot has no name. Delete a pilot (DELETE PILOT), or give it a name.

**The start-up won't go on.** Make sure the prompt is showing (F8 turns it back
on) and press Start once a step; at the diagnostics bars, hold it.

**It won't start, or it crashes.** Open an
[issue](https://github.com/AsukaNeo/titanium-legion/issues) and attach
`xbox_kernel.log`, which sits next to `titanium_legion.exe`. Each start replaces
it, so grab it before you run the game again. Please don't attach game files.

**I want to go back to the default settings.** Delete `titaniumlegion.ini`.

**Where are my saves?** In the `saves` folder next to the exe. Copy it along
when you move or update.

## Building it yourself

You need [Build Tools for Visual Studio 2022](https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022)
with **Desktop development with C++**, [CMake](https://cmake.org/download/),
[Python 3.8+](https://www.python.org/downloads/) with `capstone`
(`py -3 -m pip install capstone`) and [Git for Windows](https://git-scm.com/download/win).
The Vulkan renderer builds with or without the Vulkan SDK.

1. Clone this repository, and next to it the toolkit at its supported version,
   with this project's patch:
   ```bash
   git clone --branch v0.19.0 https://github.com/sp00nznet/xboxrecomp.git
   cd xboxrecomp && git apply ../titanium-legion/patches/xboxrecomp-local.patch
   ```
2. Put your game in `titanium-legion/game` (`default.xbe` and `Media`).
3. In Git Bash, in `titanium-legion`: `./lift.sh` turns the game's code into C
   in `src/recomp/gen/`. It is made from your copy and never committed.
4. `cmake -S . -B build -A x64`, then
   `cmake --build build --config Release --parallel`.
5. Run `build/Release/titanium_legion.exe`.

[docs/development.md](docs/development.md) has the toolkit patch, the
scripted-input switches for testing, and notes on how this game works under the
hood. Release zips come from `tools/make_release.py`, which builds with
`TL_RELEASE=ON` and checks that no piece of the game's program is inside the
exe. [docs/from-other-ports.md](docs/from-other-ports.md) lists ideas taken
from other Xbox recomps.

## More ports

The other Xbox games I've recompiled to run natively on Windows. Each one
needs your own copy of the game.

| Port | Plays |
|---|---|
| [Exonerated](https://github.com/AsukaNeo/Exonerated) | *Deathrow* |
| [Aggro Royale](https://github.com/AsukaNeo/aggro-royale) | *Aggressive Inline* |
| [Famous Biker 2](https://github.com/AsukaNeo/famous-biker-2) | *Dave Mirra Freestyle BMX 2* |
| [BMX After Dark](https://github.com/AsukaNeo/bmx-after-dark) | *BMX XXX* |
| [AgesGT Offline](https://github.com/AsukaNeo/agesgt-offline) | *Sega GT Online* |
| [IronWing](https://github.com/AsukaNeo/ironwing) | *GunValkyrie* (beta) |
| [Swords to a Gunfight 2](https://github.com/AsukaNeo/swordstoagunfight2) | *Unreal Championship 2* (beta) |

All of them, new ones included, are listed at
[github.com/AsukaNeo](https://github.com/AsukaNeo). In the game,
**Settings > About** has the same links.

## Credits

- **[xboxrecomp](https://github.com/sp00nznet/xboxrecomp)** by sp00nz and
  contributors, the base this project is built on
- **[xemu](https://github.com/xemu-project/xemu)**, the reference for Xbox
  hardware behaviour
- Takedawn's toolkit, for the critical-section table fix, and apexJCL's, for the
  square stick
- AMD's FidelityFX CAS and FSR 1, and SMAA
- **[Exonerated](https://github.com/AsukaNeo/Exonerated)**, the *Deathrow* port
  this one follows, and the other AsukaNeo ports, whose toolkits it shares
- A professional coder's input throughout

Licences and details for all of these are in [NOTICE](NOTICE).

## Support

If you'd like to support this and the other ports, you can buy me a coffee on
[Ko-fi](https://ko-fi.com/asukaneo).

## AI assistance

AI (**Claude Opus 5.5**) was used as a development assistant for the intensely time-consuming recompilation work, to make this project a reality sooner. Human-made decompilation projects are the gold standard. View the use of AI in this project in whatever way feels most appropriate to you.

## Legal

Titanium Legion is an unofficial, free fan project. It isn't affiliated with,
endorsed by or sponsored by the rights holders of *Steel Battalion*, or by
Microsoft. *Steel Battalion* and Xbox belong to their owners and are named only
to say what this works with. No logo, box art or other artwork from the game is
used; the Titanium Legion logo was made for this project.

**This repo** holds no game code, data or assets: only original source,
scripts and a patch against xboxrecomp.

**The download** holds the program, which contains code translated from the
game's executable, and no textures, models, sound, music, movies or disc files.
It does nothing without your own copy of the game, which it checks at every
start. Please don't ask for game files or disc images, and don't share them.

The MIT licence ([LICENSE](LICENSE), [NOTICE](NOTICE)) covers this project's
own code. The software comes as is, without warranty of any kind.

<p align="center">
  <img src="assets/asukaneo-mark.png" alt="AsukaNeo" width="96">
</p>
