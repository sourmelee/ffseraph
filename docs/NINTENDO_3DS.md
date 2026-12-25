# FFSeraph New Nintendo 3DS preview

This is a development build for New Nintendo 3DS and New Nintendo 2DS XL.
It uses the shared SDL player and targets the 400×240 top screen. The same
engine runs the title, field, menus, encounters and native save path.
The upstream SDL2 backend renders in software and enables New 3DS clock
and cache settings at startup. [SDL2 New 3DS notes](https://wiki.libsdl.org/SDL2/README-n3ds)

Azahar ran the diagnostic and rendered the opening scene from a
desktop-verified data export. An extended run completed the normal export
scan and accepted controller movement on the world map. A scripted run
through the same SDL frontend wrote and reloaded an ordinary save at the
same persistent-state fingerprint, won a natural encounter and returned
to the field. The save list and classic battle fit the 400×240 display.
Azahar also verified the SD-card stop-report writer and readback. The
emulator lacked the firmware needed for audio. Timing, sound and input on
physical hardware remain to be tested.

The 0.2.27 development preview moves the Save Transfer prompts inside
the 400×240 view. The 0.2.26 Switch release in Ryubing sent an ordinary
save to the New 3DS preview in Azahar. File 2 matched the source byte
for byte and reloaded to the world map. Sending from the emulated 3DS
stops at broadcast setup. Azahar's
socket-option map omits the broadcast option used by the sender.
[Azahar socket implementation](https://github.com/azahar-emu/azahar/blob/master/src/core/hle/service/soc/soc_u.cpp)

## Crashes and crash reports

0.3.0 and 0.3.1 could crash with a data abort at address 0 in
`LightLock_Lock`. The automatic recovery writer ran on a thread with
libctru's default 32 KiB stack and kept a 44 KB job on it, overwriting the
next thread's stack. 0.3.2 moves the job to the heap and gives every thread
started without a size 256 KiB. Confidence: HIGH from the matched addresses
and a desktop run with 32 KiB stacks; not yet confirmed on hardware.

From 0.3.2 a crash writes a report to `ffseraph.log` before the Luma screen:
the exception kind, thread, `pc`, `lr`, `sp`, fault address and status,
`r0`–`r12`, and the code addresses found on the stack. Match them with the
`symbols-New-3DS` file of the same version
([release builds](RELEASE_AUTOMATION.md#console-symbols)). Copy
`ffseraph.log` before starting the game again; it is replaced on start.

## Save Transfer

Since 0.3.2 each step of a transfer has its own time limit: up to five
minutes to compare the pairing codes, and 30 seconds without progress while
copying. The New 3DS sends and receives 4 KiB at a time. If a transfer
fails, the message names the step and whether the other device closed the
connection, and both devices write the result to `ffseraph.log`. 0.3.0 and
0.3.1 gave the whole transfer two minutes on the sending side, so a slow
code comparison on the 3DS could end it with "the connection ended before
it was complete".

## Two screens (after 0.3.2)

The touch screen shows a status page: the location, gil and play time, each
party member's HP, MP and status, and the area map where the map has one. In
battle it shows the party's and enemies' battle windows instead. It is redrawn
when its text changes (checked four times a second) and four times a second
in battle, so it costs little drawing time.

**Options → Graphics → Swap screens** puts the game, dialogue included, on the
touch screen and the status page on the top screen. The game then uses the
320×240 screen at 1×, so it shows less of the map, and touches act on the game
as on a phone. **Second screen** turns the page off; that screen then stays
black.

When the party menu or a shop is open, it moves to the touch screen and the
top screen keeps the map. In battle the party, enemy and command windows
move there, laid out at 1× like the portrait band; the top shows the battle
with its messages and results. Tap a row to choose it; drag up or down to
scroll a list. **Second screen sleep** turns the touch screen's backlight off
after a minute without input on the status page; any button or tap wakes
it. The party menu's main page has its own 320×240 layout there (and on the top
screen without a second screen): the command grid on top, one line per member
with level, HP, MP and status, and gil beside the help line. Its other pages
(items, magic, equipment and the rest) use the 640×384 design at half size
with full-size text; they are readable but tighter.

Confidence: MEDIUM. The page and the swap were checked on a computer with a
second 320×240 window (`--second-screen`); the 3DS code creates that window
on the touch screen (SDL display 1) and has not run on hardware or an
emulator yet.

## Test on a device

1. Copy the `3ds` directory from the preview ZIP to the root of your SD card.
   Keep `FFSeraph.3dsx` and the three font files (`PixelMplus12-Regular.ttf`,
   `PressStart2P-Regular.ttf`, `FusionPixel12-Subset.ttf`) together under `3ds/FFSeraph/`.
2. Launch FFSeraph from the Homebrew Launcher. A run without game data opens
   the device check. Verify the panel, a few button presses and the short
   audio tone, then exit with Start. The report is `device-check/report.txt`.
3. Use **Export for device…** in the desktop launcher with your own game
   data. Copy the complete `FFSeraph-data` directory into `3ds/FFSeraph/`.
   The next launch can reach the game if the data is compatible.
4. Try the title, field movement, dialogue, a battle and a save/load round trip
   in a fresh slot. Saves are under the app's `saves/` directory.

Put an empty `device-check.enabled` file alongside the program to return to
the diagnostic. Remove it to start the game. Keep `ffseraph.log` after a test.
It records renderer startup, drawn frames per second (`fps`), game updates
per second (`updates_hz`), and average simulation, draw and present time.
`over_budget` counts frames taking more than 33 ms of work. The log is
replaced on startup. The archive contains the engine, licensed font and
notices.

Existing exports work with the faster check. The game reads file sizes in
batches from the SD card on every launch. Since 0.3.1 it measures the
gameplay content identity only on the first launch with an export, showing
a percentage, and keeps the result in `game-data-check.txt` beside `saves/`.
Later launches skip that scan until a new export replaces
`ffseraph-data.txt`. Saves and recovery copies use the identities in the
export instead of reading the data again. Current saves with a matching
content identity load from that result. An older save can still need a
separate scan for its legacy fingerprint. `ffseraph.log` records how long
the check, the first frame, each load and each save took.

The 0.2.25 preview uses the same software renderer. It reuses scaled window
interiors, shrinks opaque battle scenes directly into the display format,
and does less work on field clears, the minimap and battle backgrounds.
Azahar measured 29 FPS during the world-map test. The matched battle
command draw took 24 ms. Test a fight with the command window open as well
as a spell with a full-screen effect. Those exercise different parts of
the renderer.

## Build on Linux or WSL

Install devkitPro's `3ds-dev` and `3ds-freetype` packages, CMake, Ninja,
Python 3, curl, zip and unzip. Set `DEVKITPRO` to the SDK root. The script
builds the pinned SDL2 and SDL2_ttf sources in the build directory.

```sh
bash build-new-3ds.sh
```

Set `SDL_PREFIX` to reuse an installation of those libraries. Set
`SDL_SOURCE_CACHE` to reuse their verified source archives. Output is written
to `build/new-3ds/dist/` by default. See the [performance plan](PLATFORM_PERFORMANCE.md)
for the field and battle test sequence and the current hardware evidence.
