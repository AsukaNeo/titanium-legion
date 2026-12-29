TITANIUM LEGION {version}
A recompilation of Steel Battalion for the original Xbox, running natively on
Windows.
https://github.com/AsukaNeo/titanium-legion

This is a BETA of a port that is still in progress. The first mission plays on
a normal pad; later ones have only been started, not played through. Expect
problems, and expect things to change from one build to the next. Report them at
https://github.com/AsukaNeo/titanium-legion/issues (describe what happened, and
attach xbox_kernel.log from this folder; never attach game files).

WHAT YOU NEED
  - Your own copy of Steel Battalion for the original Xbox, USA release
    (version 1): its disc image (.iso), or its files (default.xbe and the media
    folder). Nothing from the game is included in this download.
  - Windows 10 or 11, 64-bit, and a graphics card with Vulkan 1.3 or Direct3D 11.
  - An Xbox-style controller is recommended. The original controller can be
    tried too (below).

FIRST START
  1. Unzip this folder anywhere you like.
  2. Double-click titanium_legion.exe and choose your copy when it asks.
     It checks that this is the supported release.

EASY PILOT (on by default)
  The game was built for a 40-button controller. Easy Pilot plays it on a normal
  pad, with prompts through the start-up. Turn it off on the title card, in the
  F10 settings or with F7, for the classic layout and no prompts.

  1. Choose Play, then press A or Start at the game's title.
  2. Choose CAMPAIGN, then LIST AS NEW or LISTED PILOT. In menus the left stick
     or d-pad moves, A or Start accepts, X goes back.
  3. New pilot: pick each letter and accept it, go down to COMPLETE, then accept
     the birth date and YES, and pick the mission. The pilot is only saved once
     you pick the mission. With all 8 slots taken the game asks you to delete
     one first (DELETE PILOT), and COMPLETE does nothing until the name has
     at least one letter.
  4. Press Start to skip the intro movie.
  5. In the cockpit, follow the prompt and press Start for each step.
  6. When the five diagnostics bars rise and fall, HOLD Start until the engine
     starts.
  7. Left stick up walks, further for a higher gear. Pull back to brake, and keep
     it back to reverse.
  8. Right stick aims, RT fires, LT locks on.

  Hold Tab or press RB+Back for a card of every control. Settings > Controls
  has a drawn Controls reference too.

THE ORIGINAL CONTROLLER (experimental)
  Got the Steel Battalion controller and an Xbox-to-USB adapter? It needs a
  driver set up once. In the game, press F10 and go to Controls > Steel Battalion
  controller: "Setup guide" opens the steps and "Get the driver tool" opens the
  free tool they use. Or go straight to them:
    https://github.com/AsukaNeo/titanium-legion#the-original-controller
    https://zadig.akeo.ie/
  Only change the driver of the device with USB ID 0A7B D000.
  Please report how it goes, with steel_battalion_controller.log from this folder.

AIMING
  Aiming is tuned for a thumbstick rather than the original flight-stick lever:
  small moves stay small, and holding the stick at its edge speeds the aim up for
  fast turns. Push up to aim up. In Settings > Controls: Look up/down (Standard,
  or Flight for the game's own direction), Aim sensitivity (40-100%) and Aim
  acceleration.

KNOWN PROBLEMS
  - The frame rate is about 30 in the cockpit; it hasn't been measured in a
    heavy fight.
  - Only Mission 00 has really been played, by one person on one controller.
    The original Steel Battalion controller hasn't been tested on a real one.
  - With the wider windshield, the HUD and the centre monitors are stretched
    sideways. Windshield spread: Off undoes it.
  - The cockpit looks squashed for about a second after you eject.

SETTINGS AND SAVES
  - F10: settings, with Exit to Windows. F11 or Alt+Enter: windowed / full
    screen. F12: screenshot.
  - Renderer: Vulkan (the default) or Direct3D 11 on the GPU, or Software.
  - Widescreen (Settings > Display): the cockpit fills a 16:9 screen; menus and
    films stay 4:3. Windshield spread (Off, Some, Full) sets how far the side
    panels move out. Outside view shows more of the battlefield, up to 80%
    wider, from the next sortie. Cockpit zoom makes the main screen bigger.
  - Line width (Settings > Graphics): how thick the HUD's lines are.
  - Skip intro movies: off unless you turn it on.
  - PlayStation pads: the on-screen prompts name their buttons.
  - titaniumlegion.ini, next to the exe, holds the settings. Delete it to go
    back to the defaults.
  - Saved pilots are kept in the "saves" folder here.

LEGAL
  Titanium Legion is MIT-licensed open source (see the licenses folder). It is
  an independent fan project, not affiliated with the rights holders of Steel
  Battalion, or with Microsoft. It contains no game data and works only with your
  own copy. Parts of the xboxrecomp toolkit compiled into it are LGPL-2.1 (from
  xemu); their source is available at https://github.com/sp00nznet/xboxrecomp
  and this project's patch at https://github.com/AsukaNeo/titanium-legion.
  msvcp140.dll, vcruntime140.dll and vcruntime140_1.dll are Microsoft's Visual
  C++ runtime, included unmodified.
