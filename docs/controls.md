# Controls in full

*Steel Battalion* was built for its own controller: two sticks, three pedals, a
gear lever, a tuner dial, five toggle switches and about 40 buttons. Titanium
Legion plays it on an Xbox-style pad and the keyboard instead: the pad flies the
VT and the keyboard works the panel. A virtual Steel Battalion controller sits
on port 1, and every button bit and axis has been checked on the game's
CONTROLLER FUNCTION VERIFICATION screen ([controller.md](controller.md)). The
original controller can take its place (below), as an experiment.

In the game, hold **Tab** or press **RB+Back** for a card of all of it.
Settings > Controls has a drawn **Controls reference** too.

## The original controller (experimental)

It needs an Xbox-to-USB adapter and a driver set up once: the steps are in the
[README](../README.md#the-original-controller). In the game, F10 > Controls >
**Steel Battalion controller** opens them, and says whether the controller was
found.

Its own cable is already near USB's length limit, so keep the adapter short.
A program that uses the controller itself (a mapper, for example) has to be
closed first, since only one can have it at a time.

While it is connected, the whole panel goes to the game as it is: every button,
the levers, pedals, gear lever, tuner dial and switches, and the game lights its
lamps. The pad and Easy Pilot are out of the way, and the keyboard still works
beside it. If a lever drifts or falls short, calibrate it in the game: CONFIG >
CONTROLLER SETTINGS. CONTROLLER FUNCTION VERIFICATION there shows every
control as you use it. Unplugged, the pad and keyboard take over again.

Whether or not it works, `steel_battalion_controller.log` next to the game helps:
it says what was found, and once the game is closed, which controls arrived.

To undo it, uninstall the device in Device Manager and tick the box that
removes its driver. The setting is saved as
`[controls] steel_battalion_controller`.

## Easy Pilot (the default)

Once the engine is running. Turn it off for the classic layout below, without
the prompts, on the title card, in the settings or with F7; the choice is saved
as `[controls] scheme` in `titaniumlegion.ini`.

| Pad | Controller |
|---|---|
| Left stick up | Walk: the gears follow the stick's travel, a gear at a time |
| Left stick down | Brake, then after about a second reverse |
| Left stick left / right | Rotation lever |
| Right stick | Aiming lever |
| RT / LT / LB | Main weapon / Lock on / Slide step |
| A | Sub weapon (Fire) |
| X / B / Y | Weapon con main / sub / Magazine change |
| D-pad up / down | Map zoom / Sub monitor mode |
| D-pad left / right | Main monitor zoom in / out |
| RB + right stick | Sight change |
| RB + A / B / X / Y | Chaff / Extinguisher / Night scope / Override |
| Left / right stick click | Washing / Sight change |
| Back | Multi-monitor open-close |

The start-up uses the classic layout, and the menus have their own moves (at the
end of this page).

## Aiming

The original aiming lever is a flight stick with a hand's worth of travel; a
thumbstick has a fraction of that. So the right stick has a small, round dead
zone, small moves stay small (the travel is squared), and with **Aim
acceleration** on, holding the stick at its edge speeds the aim up to the lever's
full travel for fast turns. In Settings > Controls:

| Setting | Values | Saved as |
|---|---|---|
| Look up/down | Standard (push up to aim up, the default) or Flight (the game's own) | `[controls] look` |
| Aim sensitivity | 40%, 55%, 70% (the default), 85%, 100% | `[controls] aim_sensitivity` |
| Aim acceleration | On (the default) or Off | `[controls] aim_acceleration` |

## Controls on screen

In the cockpit, the controls in use stay on screen: in the bars either side of
the picture when a 4:3 picture leaves room in a wider window (the left bar has
the pad's left side and the keyboard, the right bar its right side and the RB
combinations), or as a small card in the picture's top-left corner when it
doesn't (widescreen, stretch, the pilot view). They follow Easy Pilot or
classic. Settings > Controls > **Controls on screen** turns them off
(`[controls] onscreen`).

While a DualShock 4 or DualSense drives the game, these bars, the start-up
prompts and the Tab card name its buttons instead: L2, R1, Create, Options and
the cross, circle, square and triangle.

## The classic layout

| Pad | Controller |
|---|---|
| Left stick X | Rotation lever |
| Left stick Y | Sight change up / down (also moves the menus) |
| Right stick | Aiming lever |
| RB + right stick | Sight change |
| LB / LT / RT | Left (slide step) / middle (brake) / right (accelerator) pedal |
| A / B / X / Y | Main weapon / Fire / Lock on / Magazine change |
| RB + A / B / X / Y | Chaff / Extinguisher / Night scope / Override |
| D-pad up / down | Gear up / down (R, N, 1-5) |
| D-pad left / right | Main monitor zoom in / out |
| Start | The next start-up step, or Start |
| Back | Multi-monitor open-close |
| RB + Back | The controls card |
| RB + Start | Pilot view |
| Left / right stick click | Washing / Sight change |

## The keyboard: the panel

| Key | Controller |
|---|---|
| H, I | Cockpit hatch, Ignition |
| Enter | The next start-up step, or Start |
| Tab (hold) | The controls card |
| F9 | Pilot view: the main monitor fills the window, without the lower panel |
| F8 | Prompts on / off |
| F7 | Easy Pilot on / off |
| Shift+Backspace | Eject |
| 6 7 8 9 0 | Toggle switches: filter control, oxygen supply, fuel flow rate, buffer material, VT location |
| 1-5 | Comm 1-5 |
| [ and ] | Tuner dial |
| Page Up / Page Down | Gear up / down |
| Q, E, R | Weapon con main, sub, magazine |
| M, N, B, V | Multi-monitor open-close, map zoom, mode select, sub monitor |
| F, G, C, T | FSS, manipulator, line colour change, tank detach |
| W, X, Z, O, L | Washing, extinguisher, chaff, override, night scope |
| F1-F3 | F1-F3 |
| Space | Main weapon |
| Arrow keys | Sight-change stick (moves the menus) |

## Menus

The left stick, the d-pad or the arrow keys move; A, Start, Enter or Space
accepts; X or Backspace goes back. At pilot entry, pick each letter of the name
and press accept, go down to COMPLETE and accept, then accept the birth date and
YES.

## Starting the VT by hand

With Easy Pilot a prompt walks you through this, and **Start** (or **Enter**)
works whichever step is due. F8 turns the prompts on or off until the next run.

1. Close the **cockpit hatch** (H).
2. Press **Ignition** (I). The main monitor shows the five-switch checklist.
3. Flip the **five toggle switches** on (6 7 8 9 0) *while the checklist
   shows*. Switches that were already on don't count: flip them off and on.
4. Press **Start** (Enter). The systems boot: map, diagnostics, the
   sub-monitor's front view.
5. When the Start lamp blinks again, the main monitor shows five diagnostics
   bars (BODY, L_ARM, R_ARM, L_LEG, R_LEG) rising and falling past a marker
   (`^`, about 70). Press **Start** **in neutral with the pedals up** at a
   moment when all five are past the marker: "O.K. WORK 100%" starts the
   engine, the HUD comes up and the mission clock runs. Pressed with any bar
   short of it, the game says "N.G." and the bars start over. The bars' lower
   bound creeps up over time, so waiting makes it easier.
6. Shift to **1** (d-pad up or Page Up) and press the **accelerator** (RT).

## Later

HOTAS-style setups (stick, throttle and pedals) mapped onto the same virtual
controller.
