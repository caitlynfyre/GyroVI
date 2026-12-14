# How it works

## From the hand to the camera

1. A reader gets motion reports from the controller: `hardware.cpp` (G7 Pro), `playstation.cpp` (DualSense, DualShock 4) or `sdl_pads.cpp` (the rest). `controllers.hpp` picks the one in use.
2. `SensorClock` in `flow.hpp` works out when each report was measured. Windows delivers them early and late.
3. `motion.cpp` removes drift, splits the movement into pitch, turn and roll with the help of gravity, and applies the settings.
4. `Flow` keeps the path of the hand. Each camera frame reads that path at the game's own frame time, up to 26 ms back. This gives even steps at uneven frame rates, and the total angle stays exact.
5. `native_look.cpp` adds the angle to the game's look input, after the stick. It is the same place VODKA's mouse aiming uses, and both can be hooked at once.

`plugin.cpp` ties it together. The sensor thread starts the gyro with the very report that shows LT down; the game thread only refreshes what the game knows (aiming, lock-on, zoom, vehicle, pause).

## Controllers

- **G7 Pro:** in XInput mode (3537:100A) it sends no motion. A short rumble pattern switches it to its motion mode (1004 on the dock, 1003 by cable). It needs a heartbeat about every 310 ms, and Windows delivers its data only to the program in front.
- **PlayStation:** read next to the game through a shared HID handle. The mod only listens and never writes light bar, rumble or triggers. Reading the calibration report also switches a Bluetooth controller to the report with motion.
- **SDL:** uses the `SDL3.dll` the game already runs, so there is one connection to the controller. An event watch sees the sensor events; they are flushed afterwards, because VODKA does not read SDL's queue.

Axes are SDL's: x to the right, y up, z towards the player; radians per second.

## Game 1.0.2.1

- Look input: `image + 0xE4E3D0` fills a block with heading and pitch at +0 and +4, the zoom scale at +0x30. The plugin checks the bytes and refuses any other build.
- Targeting mode: 0 lock-on, 1 assisted, 2 free aim. Breaking free sets free aim until LT is released.
- `IS_PLAYER_CONTROL_ON` is always false. Don't use it.
- Action table: `image + 0x6191240`, 858 hashes. `controls.hpp` names the ones the menu holds back.

## Two rules learned the hard way

- **Give the buttons back.** Closing the menu waits only for the buttons that were down at that moment, and one second at most. An earlier version started waiting again with every press, so the game never got its buttons back. `tests/preview.cpp` checks this.
- **Let go of stuck keys.** Windows turns controller buttons into key codes 0xC3-0xDA for its own apps. If the controller reconnects while one is down, the key stays down, and VODKA's button pictures flicker between keyboard and controller. `stuck_keys.hpp` releases them while the game is in front.

## Tests

| Program | Checks |
| --- | --- |
| `tests.exe` | Motion, smoothing, lock breaking, the hook on a stand-in function |
| `pads.exe` | PlayStation reports, calibration, Quick Setup |
| `pads.exe <SDL3.dll>` | A virtual controller through the real SDL |
| `pads.exe watch` | The controllers connected now |
| `preview.exe <folder>` | Menu behaviour, and pictures of it |
| `replay.exe <image> <csv>` | A recording through the hook in a game image you provide |
| `e2e.exe <asi> <image>` | The whole plugin with the game's functions replaced |
