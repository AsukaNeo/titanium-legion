<p align="center">
  <img src="assets/titanium-legion-logo-credit.png" alt="Titanium Legion" width="480">
</p>

<p align="center">
  <b><i>Steel Battalion</i> for the original Xbox, recompiled to run natively on Windows.</b><br>
  You bring your own copy of the game.
</p>

<p align="center">
  <a href="https://github.com/AsukaNeo/titanium-legion/releases"><img alt="Preview builds" src="https://img.shields.io/github/v/release/AsukaNeo/titanium-legion?include_prereleases&label=preview&color=E8A020"></a>
  <img alt="Status: beta, in progress" src="https://img.shields.io/badge/status-beta%2C%20in%20progress-orange">
  <img alt="Platform: Windows" src="https://img.shields.io/badge/platform-Windows-blue">
  <img alt="Original: Xbox" src="https://img.shields.io/badge/original-Xbox-107C10">
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-lightgrey"></a>
</p>

<p align="center">
  <a href="https://decompbuddy.com/games/steel-battalion-titanium-legion-xbox"><img alt="Listed on Decomp Buddy" src="https://decompbuddy.com/badge.svg"></a>
  <a href="https://decompbuddy.com/games/steel-battalion-titanium-legion-xbox?install"><img alt="Install With Decomp Buddy" src="https://decompbuddy.com/install-button.svg"></a>
  <a href="https://recomplauncher.com/game/titanium-legion"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="28"></a>
</p>

<p align="center">
  <a href="#getting-started">Getting started</a>
  &nbsp;·&nbsp; <a href="#the-original-controller">Original controller</a>
  &nbsp;·&nbsp; <a href="#controls-and-settings">Settings</a>
  &nbsp;·&nbsp; <a href="#if-something-goes-wrong">Troubleshooting</a>
  &nbsp;·&nbsp; <a href="https://github.com/AsukaNeo/titanium-legion/issues">Report a bug</a>
  &nbsp;·&nbsp; <a href="https://ko-fi.com/asukaneo">Support on Ko-fi</a>
</p>

> [!WARNING]
> **This is an in-progress beta, not a finished port.** The first mission plays
> on a normal controller, but the later ones have only been started, not played
> through, and has been limited in testing overall. Things
> will change, break and get fixed from one build to the next. If you try it, please
> [open an issue](https://github.com/AsukaNeo/titanium-legion/issues) for
> anything you hit to help get this across the finish line.

## About

*Steel Battalion* (2002) put you in the cockpit of a Vertical
Tank, with a controller made for it alone: two sticks, three pedals, a gear lever
and about 40 buttons, including an eject button under a flip cover that prevented the death of your character and a wipe of your game save if you didn't do it in time. **Titanium
Legion** turns the game's own Xbox code into C and compiles it for a modern PC,
so it runs natively, no emulator. Initial support of the original controller is implemented,
and it can be played on an ordinary pad and the keyboard instead, with
[Easy Pilot](#easy-pilot) to make the game playable without the original controller. If you do have one,
[you can try it](#the-original-controller). Nothing from the game is included
here, provide your own copy.

## What you get

Intro movies, first mission seem to work fine until the end. Later missions when skipping around have some graphics/completion issues as well to resolve. This is a beta working
towards a fully playable release. Enhancements are all in progress work and can break some aspects of the game's graphics.

### Enhancements

- Up to 8x the Xbox resolution, with the cockpit's depth, shadows and HUD lines
- The game's 30 fps, with frame generation up to your display's refresh rate
- Anisotropic filtering, sharpening, SMAA or FXAA, AMD FSR 1 and HUD upscaling
- A widescreen cockpit that fills a 16:9 screen, with a wider windshield that shows more of the battlefield, and wider still with **Outside view**
- Thicker HUD lines that are easier to read, and a **Cockpit zoom**
- Easy Pilot: the cockpit on a normal pad and the keyboard (below)
- Saves in a `saves` folder next to the exe

### In progress and known issues

- The frame rate is about 30 in the cockpit; it can drop in busy scenes.
- Only Mission 00 has really been played. About a dozen later missions have been started and looked at, not finished
- With the wider windshield, the HUD and the centre monitors are stretched sideways (Windshield spread: Off undoes it)
- Dev has only tested with the easy pilot settings.
- The [original Steel Battalion controller](#the-original-controller) is supported as an experiment, tested on at least one real one.
- It has only been tested on an NVIDIA GeForce RTX 5080. Reports from other graphics cards are very welcome.

## Getting started

**What you need:**

- *Steel Battalion* for the original Xbox, the **North American release**, as a
  disc image (`.iso`) or its files (`default.xbe` and the media folder)
- 64-bit Windows 10 or 11 and a graphics card that does Vulkan 1.3 or Direct3D 11
- An Xbox-style controller (recommended), or the [original controller](#the-original-controller)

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
3. You'll land on the title card: choose Play. Easy Pilot is on or off there too.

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

## The original controller

If you have the *Steel Battalion* controller and an Xbox-to-USB adapter, you can
try it. **It's an experiment:** I don't have one to try with yet, but I have at least one report of it working. 
Still under development. Windows has no default driver ready for it, so you set one up once:

1. Plug the controller straight into the PC, not into a hub.
2. Download **[Zadig](https://zadig.akeo.ie/)**, a free tool, and run it. In
   **Options**, tick **List All Devices**.
3. Pick the controller in the list. Its **USB ID** must read `0A7B` `D000`.
   **Don't change the driver of anything else**, or that device stops working.
4. Choose **WinUSB** (a driver that comes with Windows) and press the big
   install or replace button.
5. Start Titanium Legion and press **F10**. **Controls > Use the original
   controller** says whether it was found.

This guide and Zadig are also one press away in the game, under **F10 >
Controls > Steel Battalion controller**.

Then try CONFIG > CONTROLLER SETTINGS > CONTROLLER FUNCTION VERIFICATION in the
game, which shows each control as you use it. Whether it works or not, please
[tell me how it went](https://github.com/AsukaNeo/titanium-legion/issues/2):
close the game and attach `steel_battalion_controller.log`, which sits next to
`titanium_legion.exe`. [More about it](docs/controls.md#the-original-controller-experimental),
including how to undo the driver.

## Controls and settings

Any Xbox-style controller works, and so do the DualShock 4 and DualSense, with rumble. The keyboard works too.

Press **F10** at any time. It opens on a card of the controls; A or Enter goes on to the settings. Everything is there, including the controls for your pad or keyboard, and it's saved in `titaniumlegion.ini` next to the game. **F11** switches between windowed and fullscreen, and **F12** takes a screenshot. **F9** switches to the pilot view, where the main monitor fills the window.

## If something goes wrong

**Windows or my antivirus warns about the exe.** The exe isn't code signed, so
SmartScreen may say it's from an unknown publisher (More info → Run anyway).
Windows 11's Smart App Control blocks unsigned programs outright, so you'd have
to turn it off. You can always [build it yourself](#building-it-yourself).

**"Not the supported version".** Only the North American release works,
because Titanium Legion is built from that exact program.

**"The number of pilots you can enlist has exceeded the limit".** All 8 pilot
slots are full: choose DELETE PILOT first. If COMPLETE does nothing on the name
screen, the name is empty; pick at least one letter.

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

## More from me

All of my other ports are listed on my [GitHub page](https://github.com/AsukaNeo).
If you'd like to support them, you can buy me a coffee on
[Ko-fi](https://ko-fi.com/asukaneo).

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
