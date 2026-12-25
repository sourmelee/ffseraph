# FFSeraph on Wii U

This is a homebrew preview. The ZIP holds one `FFSeraph.wuhb` with the
engine, its fonts and notices. It has no game data and no Nintendo software,
and it is built only with the open-source devkitPPC and wut.

You need a Wii U that already runs homebrew, with Aroma. The build has been
played in the Cemu emulator. **It has not been confirmed on a real console
yet.** Keep a separate copy of your saves.

## Install

1. In the desktop launcher, choose **Export for device**. It writes a folder
   named `FFSeraph-data`.
2. Unzip the release ZIP to the root of the SD card. That makes
   `wiiu/apps/FFSeraph/`.
3. Copy `FFSeraph-data` into that folder:

   ```text
   SD card
   └─ wiiu/apps/FFSeraph/
      ├─ FFSeraph.wuhb
      └─ FFSeraph-data/
         ├─ ffseraph-data.txt
         └─ game/
   ```
4. Start FFSeraph from the Wii U Menu. The first start checks the exported
   files and shows **Checking game data** with a percentage. Later starts
   check only the file sizes, until you copy a new export.

Saves, settings and the log live in the same folder. To update, replace
`FFSeraph.wuhb`; leave the rest.

## TV and GamePad

| | TV | GamePad |
| --- | --- | --- |
| Usual | The game | Location, gil, time, party and map; the party menu and shops; the battle windows and commands |
| **Second screen: Off** | The game | The same picture as the TV |
| **Swap screens: On** | The status page | The game |

Both settings are in **Options → Graphics**. With either one the TV can stay
off. Everything the GamePad shows works by touch. **Second screen sleep**
turns the status page black after a minute without input.

The picture follows the console's TV setting: 1920×1080, 1280×720, or 854×480
for 480p and 480i. Pixels keep whole sizes; **Options → Display → Screen fit**
has the choices.

## Controls

The GamePad, a Wii U Pro Controller, a Classic Controller, and a Wii Remote
with or without Nunchuk all work. The game shows the matching button names.
They can be changed under **Options → Controls**.

| Action | GamePad and Pro Controller |
| --- | --- |
| Confirm | A |
| Cancel, and hold to dash | B |
| Party menu | X |
| Map and context actions | Y |
| Previous and next member | L, R |
| Pause menu | + |
| Minimap | − |
| Optimize, remove equipment | Left stick, right stick |
| Mobile assets on or off | ZL + ZR |

HOME opens the HOME Menu, and closing the software there ends the game in the
normal way. On the name screen, **Keyboard** opens the console's keyboard.

## If something goes wrong

FFSeraph writes `ffseraph.log` in its folder and replaces it on each start.
Copy it before starting the game again. After a crash the end of the log has
a short report (what failed, the registers, return addresses). The
`symbols-Wii-U` file of the same version
([release builds](RELEASE_AUTOMATION.md#console-symbols)) turns its addresses
into function names.

Without `FFSeraph-data`, or with an empty file named `device-check.enabled`
beside it, the game opens a check of the screen, buttons, sound and storage
instead. Its report is `device-check/report.txt`.

When you report a problem, include the FFSeraph version, `ffseraph.log` and,
if you ran the check, `report.txt`.

## Current limits

- **Not tested on hardware.** See the results below.
- The game draws 30 frames per second. If a scene cannot keep up, game speed
  stays correct and fewer frames are drawn.
- The built-in updater is not available; copy new versions by hand.
- The icon and start pictures are placeholders.

## What has been tested

The build was run with a private game-data export in Cemu 2.6.

| Check | Cemu |
| --- | --- |
| Title, load a save, world map, party menu | Pass |
| Random battle, commands and targets by touch, results | Pass |
| Save to a new file; the same file loads in the Linux build at the same place | Pass |
| Status page, Second screen Off, Swap screens On | Pass |
| Touch on the GamePad, also with **Second screen: Off** and **Swap screens** | Pass |
| Name screen, with the console's keyboard | Pass |
| Sound (recorded from the emulator) | Pass |
| Save Transfer from the Linux build | Pass |
| Save Transfer to the Linux build | Pass from the pairing code on; Cemu does not send the announcement |
| HOME Menu and return, crash report | Cemu has neither |
| Real console | Not run |

Cemu 2.6 stops at the conditional trap instructions that GCC 16 puts into
C++ library code. The release package has them, as the console's processor
does support them; for the test they were replaced.

## Build on Linux or WSL

With devkitPro's `wiiu-dev`, `wiiu-sdl2` and `wiiu-sdl2_ttf` packages:

```sh
export DEVKITPRO=/opt/devkitpro
bash build-wiiu.sh
```

The ZIP is written to `build/wiiu-preview/dist/`. GitHub Actions builds the
same package in devkitPro's `devkitppc` container.

## Notes for developers

- **Byte order.** The Wii U is the first big-endian console FFSeraph runs
  on. All game data, saves and recovery files are read and written byte by
  byte in a fixed order, so they are the same files everywhere.
- **Screens.** SDL has one window for each screen. Both screens flip
  together, so `Desktop::showBothScreens()` copies both windows in every
  frame and flips once. Neither window flips by itself.
- **Main stack.** `elf2rpl` always asks for 64 KiB.
  `tools/set_wiiu_stack.py` sets 2 MiB in the finished program.
- **Threads.** `src/console_threads.cpp` gives `std::thread` a 512 KiB stack
  and adds pthread keys, which wut leaves out. Without keys all threads share
  one C++ exception record. `thread_local` does not link; see
  `src/artwork_overlay.cpp`.
- **Position-independent code.** `elf2rpl` rejects it.
- **Log.** The system records a file's size when the file is flushed, so the
  game flushes the log every two seconds if it has grown.

- [wut](https://github.com/devkitPro/wut)
- [Aroma](https://aroma.foryour.cafe/)
