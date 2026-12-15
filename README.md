# GyroVI
(Fluxer: caitenfyre)
Real gyro aiming for GTA VI on PC. Hold LT / L2 and move the controller to aim. The gyro moves the camera directly: it does not pretend to be a stick or a mouse, so your sticks, buttons, rumble and button pictures stay as they are.

It is a plugin for the [VISE](https://github.com/letilav0/vise) mod loader.

![The menu](docs/menu.png)

- Roll the controller, turn it, or do both, as in mobile shooters
- Works with lock-on: lock as usual, then move the controller to break free and aim where you want, at full speed
- Works in the phone's camera without LT, with a button that keeps the picture still
- Scopes slow down by themselves, so a target takes the same hand movement in any zoom
- Smooth at low and uneven frame rates
- Everything can be changed in the game, with the controller

## Controllers

| Controller | How it is read | Status |
| --- | --- | --- |
| GameSir G7 Pro | 2.4 GHz receiver or cable | Played with |
| DualSense, DualSense Edge | cable or Bluetooth | New, not tried on a real one yet |
| DualShock 4 | cable, Bluetooth or Sony's USB adapter | New, not tried on a real one yet |
| Switch Pro, Joy-Con | through SDL | New, not tried on a real one yet |
| 8BitDo, GuliKit, GameSir and others with a gyro | switch the controller to its **Switch** or **PS4** mode | New, not tried on a real one yet |

The new ones are tested with made-up reports in the documented layout and a virtual controller, not with real ones. If yours works, or doesn't, please [open an issue](https://github.com/caitlynfyre/GyroVI/issues) with your `vise.log`.

Xbox controllers have no gyro. Most other controllers send no gyro in their Xbox (XInput) mode, so change the mode first.

## Install

You need GTA VI 1.0.2.1 on Windows and [VISE](https://github.com/letilav0/vise) **0.5.0 or newer** already working. Older VISE versions do not load the mod.

1. Close the game.
2. Download the zip from [Releases](https://github.com/caitlynfyre/GyroVI/releases).
3. Extract it into the folder that has `vise_core.dll`. The mod is then at `plugins\gyro-aim.asi`.
4. Start the game, press **F3**, go to **SETUP** and choose **Quick Setup**.

To update, replace `gyro-aim.asi`. Your settings are in `gyro-aim.ini` next to it and are kept. To remove the mod, delete both files.

### Which builds?

Any Windows build that runs game version 1.0.2.1 with VISE 0.5.0 or newer.

| Build | Status |
| --- | --- |
| VODKA 0.7.0 | Played with |
| LarpCity (Larp), CNF-Larp, GIMZZY, Darner | Should work: their camera code was compared and fits. Not played yet. |
| Others | Not checked. If the build is not supported, the mod stays off and says why in `vise.log`. |

### Quick Setup

Three short steps, about ten seconds:

1. Put the controller on a table. It measures itself.
2. Move it the way you want to look **up**.
3. Move it the way you want to look **right**. Roll it, turn it, or both.

The mod learns the directions and the motion you like, even if your controller's sensor is built in the other way round.

## Menu

Open it with **F3**, or from the pause menu under **Gyro Aim**.

| Button | Does |
| --- | --- |
| D-pad, arrow keys | Move and change |
| LB / RB, Q / E | Change page |
| A, Enter | Put a value back, or start something |
| B, F3 | Close |

While it is open these buttons do nothing in the game. Sticks, LT and RT keep working, so you can try a setting while you aim.

Start with **Sensitivity** on the SPEED page.

## Other programs

- **Steam Input, DS4Windows, BetterJoy:** turn them off for the game. They hide the real controller behind a virtual Xbox one, which has no gyro.
- **No SDL3.dll in your build:** Switch-type controllers need it. VODKA comes with it. For other builds, get `SDL3.dll` (x64) from [SDL's releases](https://github.com/libsdl-org/SDL/releases) and put it at `plugins\gyro-aim\SDL3.dll`. The G7 Pro and PlayStation controllers don't need it.
- **Another gyro plugin:** use only one at a time.

## Problems

| What you see | Try |
| --- | --- |
| "No controller with a gyro found" | Press a button to wake it. Check the mode and the programs above. |
| Wrong direction | Run Quick Setup again. |
| The view drifts slowly | SETUP > Calibrate Gyro, with the controller on a table. |
| Feels uneven | SMOOTH > Smooth Camera on High. A frame rate cap your PC can hold helps more than a high one. |
| G7 Pro disconnects for a few seconds at the start | Normal: it changes to the mode that sends gyro. |

### Report a problem

The mod writes what it sees to `vise.log`, in the folder with `vise_core.dll`. The file starts again with every game start, so:

1. Play until the problem happens, then close the game.
2. Copy `vise.log` before you start the game again.
3. [Open an issue](https://github.com/caitlynfyre/GyroVI/issues/new) and attach it, with `plugins\gyro-aim.ini`.
4. Write down your GyroVI version, build (VODKA, Larp...), VISE version, controller, and cable, Bluetooth or receiver.

The log covers all your VISE mods and contains folder paths, which can include your Windows user name. Look through it before you post it.

## Build it yourself

You need Visual Studio with C++ and CMake.

```powershell
git clone https://github.com/caitlynfyre/GyroVI
cd GyroVI
cmake -S . -B build -A x64
cmake --build build --config Release
```

The mod is `build\Release\gyro-aim.asi`. Run `build\Release\tests.exe` and `build\Release\pads.exe` to check it. [docs/how-it-works.md](docs/how-it-works.md) explains the inside.

## Licence and thanks

GyroVI is licensed under [GPL-3.0-or-later](LICENSE): share your changed version and you share its source too.

It contains [VISE's plugin headers](https://github.com/letilav0/vise) (MIT), [GamepadMotionHelpers](https://github.com/JibbSmart/GamepadMotionHelpers) by Julian "Jibb" Smart (MIT) and [MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu (BSD-2-Clause). Their licences are in `third_party`.

What the G7 Pro sends was worked out with the help of [G7InputBridge](https://github.com/Rayekkk/G7InputBridge), [G7Bridge](https://github.com/link007113/G7Bridge) and [PadForge-G7Pro-SDL-Launcher](https://github.com/iStarTAC/PadForge-G7Pro-SDL-Launcher). The PlayStation layouts follow Linux's `hid-playstation` driver and SDL.

## Disclaimer

An unofficial fan project, not affiliated with Rockstar Games, Take-Two, GameSir, Sony or Nintendo. No game files are included. The software is provided "as is", without any promise.

GyroVI is AI-assisted and AI-coded.
