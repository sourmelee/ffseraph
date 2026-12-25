# FFSeraph

FFSeraph is an independent C++17 desktop engine for *Final Fantasy Dimensions*,
originally released in Japan as *Final Fantasy Legends: Hikari to Yami no
Senshi*. It runs using retail game data supplied by the player. The engine is
developed against documented behavior and test vectors from FFOracle.

The main campaign has been verified through the final battle, ending, credits,
and a reload of the completed game. Optional content and differences between
the original releases are still being tested.
[Campaign verification](https://github.com/sourmelee/ffseraph/blob/8475012dccad44b81f90dda1d9778a64ea0c8a8d/reports/campaign-milestone-020.md) · [Current development](CURRENT.md)

## Play the campaign

Pick the FFSeraph package for your platform on the [releases page](../../releases).
See the [build and install instructions](docs/PORTABLE_PREVIEW.md) for
device exports, Android signing and macOS.

Starting with **0.2.21**, the SDL game checks GitHub once in the background
each time it starts. If there is a compatible newer build, choose **Install
update** or **Later**. Restart the desktop game when installation finishes.
On Android, confirm in the system package installer. Linux needs `curl`
and `sha256sum` for updates, FreeBSD the `curl` package.

The SDL player reads the animated Android
title and music from your game files. Press Confirm or tap to reveal the menu.
**Resume** returns to an open session. **More** holds Options, Save Transfer
on supported builds, field recovery when available, and Quit. Choose **More → Options → Soundtrack** to switch
between Original and Chiptune. The logo stays the same with Mobile assets.
If **Resume on launch** is enabled, the game can skip the title.

### Mobile assets

The launcher converts textures from your original Mobile scratchpads into
replacements for the Android ones. **Options → Graphics** chooses which
kinds the game uses: Characters, Monsters, Tilesets, Battle backgrounds,
Battle effects, Field effects and Menus and HUD, in any mix. Everything
starts with the Android look. **F1** (or LT + RT) switches between Android
and your choices; with nothing chosen yet it turns every kind on.

The PC launcher passes its imported textures to the game. **Start with
every Mobile category on** turns them all on for that run. **Export for
device** copies them to `FFSeraph-data/mobile` unless **Export Mobile
assets** is cleared, so Android, handhelds and consoles get the same
choice. A device decodes each texture the first time it appears. A missing
or incomplete `mobile` folder never stops the game; it keeps the Android
textures. **Include review drafts** converts the catalog's review drafts on
the next import. **Draw missing Mobile textures in the phone's style** (on by
default) makes stand-ins for what no scratchpad has a picture for, so that F1
no longer mixes both styles; import again after changing it.

### Second screen

On the New 3DS, and on Android handhelds with a second display (AYN Thor,
Retroid Pocket Dual, the Retroid Dual Screen add-on), the second screen shows
a status page: location, gil, play time, the party's HP, MP and status, and
the area map. The party menu, shops and the battle windows move there while
they are open; tap a row to choose it and drag to scroll. **Options →
Graphics** turns it off (**Second screen**), puts the game on it instead
(**Swap screens**) or stops it from sleeping after a minute without input
(**Second screen sleep**).

### Transfer a save over Wi-Fi or LAN

1. Connect both devices to the same local network and open **More → Save
   Transfer** on each. Both games need the Save Transfer menu.
2. Select **Send a save** and choose a file or Quick Save. Each save is
   shown as in Load Game: location, play time, leader, level, HP, MP and
   party. The chosen save stays on screen while the devices pair. On the
   other device, select **Receive a save**, then choose the sender from the
   list.
3. Compare the entire pairing code on both devices. Select **Codes match**
   on each only if every character matches.
4. Check the received save at the top of the receiving screen, then choose a
   destination below it. Each slot shows what it holds, and the first empty
   slot is selected initially. Replacing an occupied slot shows both saves
   and asks again. The sender's file stays in place.

The receiving game checks the save with its installed game data before
offering a destination. Compatible older ordinary saves and Quick Saves can
be copied. Debug saves, recovery sessions and replay files are excluded.
If the sender does not appear, check local-network permission, your firewall
and whether the Wi-Fi network allows devices to see each other. Transfer uses
authenticated encryption, runs only while the transfer is open and needs no
account or internet connection. Every build has it, the consoles included.

### Windows x64

1. Download the Windows x64 portable ZIP from [GitHub Releases](../../releases).
2. Extract the whole ZIP to a writable folder. Keep `FFSeraphLauncher.exe`,
   `FFSeraphGame.exe`, and `FFOracleConverter.exe` together.
3. Run **FFSeraphLauncher.exe**. Place your Android OBB beside the launcher or
   use **Choose folder** to select it. You can also select an already extracted
   Android game-data folder. If you have original Mobile scratchpads (`.sp`),
   add them for optional Mobile artwork.
4. For an OBB or scratchpads, select **Import found files**. Select **Play**,
   then **New Game** or **Load Game**.

The ZIP ships the engine and tools. Supply your own game files. The portable
folder keeps saves in `saves/` and imported data in `launcher-data/`. Back up
those folders before changing installations. The tested Android 1.1.9 and
1.2.0 extracts can share compatible native saves.

The launcher also has a **library of games** made with FFArchitect. **Add
game…** takes an `.ffgame` file; each game keeps its own saves in `library/`.
[Library of games](launcher/README.md#library-of-games)

[Launcher setup, artwork choices, and troubleshooting](launcher/README.md)

### Linux x86-64

The native desktop package targets Ubuntu 24.04 x86-64. It uses SDL2
for the game window, controller input, and audio. Packages built with the
current Linux script include SDL2 and SDL2_ttf under `lib/`. Keep that
folder alongside the executables. For the original 0.2.9 Linux download,
install `libsdl2-2.0-0` and `libsdl2-ttf-2.0-0` on Ubuntu first.

~~~sh
mkdir FFSeraph
tar -xzf FFSeraph-v0.2.18-Linux-x86_64.tar.gz -C FFSeraph
cd FFSeraph
./FFSeraphLauncher
~~~

Use the launcher to import your Android OBB or choose your existing extracted
Android data folder. Optional Mobile assets can be imported through the same
launcher. For a direct launch with already extracted data, run
~~~sh
./FFSeraphGame "/path/to/extracted Android game data"
~~~

The Linux frontend supports the normal field and battle controls below.
**P** or **Start** opens the pause menu (Resume, Load Game, Options, Return
to Title) anywhere in the game, and closes it again;
**F11** switches fullscreen, and **F12** saves a screenshot. Saving is the
party menu's **Save** and **Quick Save**. Audio, aspect and the expanded view
are under **Options**. The old F3, F5, F6, F7, F8 and F10 keys are gone since
0.3.5, and so are the Sort, Optimize and Remove all keys: those are entries
on the Items, Equipment and Ability pages, reached with the directional
buttons like any other entry.
In Developer mode **F4** opens Debug Tools with Stop History, field recovery, and read-only
story and battle inspectors. After loading
an ordinary save, **Save Session** records a bounded continuation from that
save. **Resume Session** restores it, including an open menu. Stop History
can also resume a compatible captured session. Windows text-layout sessions,
debug scenario controls, and retry bookmarks use
the Windows frontend. Ordinary field saves use the shared native format
and require compatible game data.

## Controls

Use the arrows, D-pad, or left stick to move and select. The first click enables
mouse input. Keyboard or controller input takes focus back. In gameplay,
hover to highlight menu rows, click to select or advance dialogue, scroll
through lists, and right-click to return. In battle you can also click a
combatant while choosing a target.

| Action | Keyboard | Xbox controller |
| --- | --- | --- |
| Confirm, interact, or operate a vehicle | Enter or Space | A |
| Cancel or dismiss | Shift or Backspace | B |
| Dash in the field | Hold Shift while moving | Hold B while moving |
| Open the party menu | Esc | Y (top button) |
| World Map, shop tabs, or battle Auto/Run | M | X (left button) |
| Previous or next member, page, or tab | Q / E | LB / RB |
| Pause menu | P | Start |
| Toggle the minimap | Tab | View / Back |
| Switch between Android and your Mobile assets | F1 | LT + RT |
| Game speed 1x / 2x / 4x | G | (bind under Controls) |
| Fast-forward a scene whose dialogue you have seen | F | (bind under Controls) |

**Party menu → Config → FFSeraph** opens audio settings, Display,
Controls, Window Colors, Gameplay, Graphics and Game data; **Boosts**, the
tab beside it, holds everything that makes the game easier. Graphics also shows a frame-rate overlay (FPS, or FPS with the game,
draw and present times). Game data shows the export's check, its size and
content identity, the Mobile assets found, and **Recheck now**, which reads
every gameplay file again. Switch between
Game, FFSeraph and Boosts with Q/E, LB/RB, or the tabs. Music keeps playing while
you browse. Back returns to the party menu from any tab and to the
parent setting from a submenu. Configure remappable
buttons and two-button controller shortcuts under **Controls**. Menu prompts
follow the active device and bindings. The party menu is the top face
button and the map the left one on every controller: Y and X on Xbox
layouts, △ and □ on PlayStation, X and Y on Nintendo. 0.3.5 moves saved
bindings that still had the old pair; changed bindings stay as set.

In menus the selection is the game's pointing hand while you use buttons or
keys, and a highlight bar while you use touch or a mouse. Lists wrap at
their ends, a held direction repeats, and every move makes the cursor sound.
When choosing a target, Left and Right move across the battlefield: past
the far opponent selects all opponents (when the command allows it), past
the near one crosses to your party, and past the far ally selects the whole
party; the opposite direction steps back. A back attack mirrors this.

In a shop, **Buy**, **Sell** and **Exit** stand above the list: Up from the
first offer or Down from the last reaches them. Choose how many with Left and
Right, ten at a time with Up and Down.

When the game asks for a name, pick letters from the grid with the
directional buttons (**ABC**, **abc** and **123** change the page), or just
type on a keyboard. **Back** erases, **Default** restores the original name
and **Done** accepts. On a controller, Cancel erases, LB/RB change the page
and Start (Tab on a keyboard) jumps to Done. Phones and consoles with a system keyboard add a
**Keyboard** entry.
**Window Colors** applies presets or
an RGB color for each corner across the frontend, with a live preview.
**F4** opens Debug Tools with story inspection and recovery.
The older Windows research frontend retains **Load State** for archived
Replay States (`.ffs`).

The Display list is the same on every build. **Screen fit** at its top picks
how the picture meets the screen:

- **Expanded** fills the screen and shows more map.
- **Pixel-perfect** keeps a whole-number zoom and the full 640×384 picture,
  centred.
- **Pixel-perfect crop** uses the largest whole-number zoom that hides at
  most 10% of an edge. In the field the crop follows the hero and the spare
  edges show more map; battles get black edges.
- **Automatic** (the default) is Expanded on handhelds and Pixel-perfect
  crop on TVs and PCs. The New 3DS keeps its own 1× view.

**Zoom** under it picks Auto or a fixed 1× to 8×. Changing any row below them
sets Screen fit to Custom. `--screen-fit auto|expanded|pixel|crop|custom`
picks one for a single run. **Options → Gameplay** sets
game speed (1x, 2x or 4x); it only changes how fast the game is shown, so saves
and replays are unaffected. **Resume on launch** opens your newest game file,
Quick Save or automatic checkpoint when the game starts. Automatic checkpoints
are written on every map entry and after 30 seconds of safe idle. 
**Message speed** in the game's own Config also sets how fast dialogue is
typed: 1 shows whole pages at once, 6 is the slowest. Confirm completes a
page, then turns it.

**Boosts** (Config or Options) are off by default. They change the game:
once used, saves are marked "Assisted" and older FFSeraph builds will not
load them. EXP, AP and gil go from 0x to 4x with Left and Right, and past 4x
a bar opens for up to 100x. Random battles can be halved or turned off. The
party can take no damage, pay no MP, always have a full ATB gauge or defeat
enemies in one hit; heal fully after each battle; save on any map; and give
reserve members EXP and AP. The gifts at the end of the list happen once,
after a question: restore the party, 99 of each usable item, maximum gil,
every job, 99 JP for each member.

[Presentation options](docs/PRESENTATION.md) · [Issue capture and recovery](docs/AUTOMATIC_CAPTURE.md)

## Build and verify

The Windows build uses CMake, Visual Studio 2022 with Desktop development
with C++, and PowerShell. Building the standalone launcher and converter
also requires Python with Tk and the FFOracle revision pinned by the launcher.

```powershell
python -m venv .\build\launcher-venv
.\build\launcher-venv\Scripts\python.exe -m pip install 'PyInstaller==6.16.0' Pillow NumPy
.\build-launcher.ps1 -Python .\build\launcher-venv\Scripts\python.exe
```

The default output is `build/portable-launcher/`. To rebuild only the game
in an existing portable install, use `./build-launcher.ps1 -GameOnly`.
The packaged game is the SDL frontend, the same game as Linux, Android and
macOS. `build-game.ps1` builds it alone; on first use it downloads the pinned
SDL2 and SDL2_ttf packages and checks their SHA-256. The GDI+ build
(`build-narration.ps1`, `ffseraph_narration.exe`) remains the developer and
research tool; `-GdiGame` packages it instead. macOS: see
[docs/MACOS_BUILD.md](docs/MACOS_BUILD.md).
Tests that use retail data need a local asset directory. Configure
`SERAPH_ANDROID_ASSETS` in CMake to point to it.

[Build requirements and FFOracle checkout](launcher/README.md#build-locally) ·
[Changelog](CHANGELOG.md) · [Development handoff](HANDOFF.md)

On Linux, configure with `-DSERAPH_SDL_FRONTEND=ON` and build the
`ffseraph_desktop` target for a native game executable. To bundle the
launcher and converter as well, use the Linux packaging script.

~~~sh
sudo apt install build-essential cmake pkg-config libsdl2-dev libsdl2-ttf-dev python3-venv python3-tk
python3 -m venv build/linux-launcher-venv
build/linux-launcher-venv/bin/pip install 'PyInstaller==6.16.0' Pillow NumPy
PYTHON="$PWD/build/linux-launcher-venv/bin/python" bash build-launcher-linux.sh
~~~

The script uses the pinned FFOracle checkout at `../FFOracle` by default.
Set `FFORACLE_ROOT` to use another checkout and `OUTPUT_DIR` to choose
the package directory. The default output is `build/portable-launcher-linux/`.

For 64-bit ARM devices that run without the launcher (Raspberry Pi,
R36S-class handhelds), `bash build-linux-device.sh` cross-builds the game
and writes `build/linux-device-arm64/FFSeraph-linux-arm64/`. Players add the
`FFSeraph-data` folder exported by the launcher's **Export for device…**.
[Linux device build](docs/LINUX_DEVICE_BUILD.md) · [R36S on ROCKNIX](docs/ROCKNIX_R36S.md)

For FreeBSD, `bash build-freebsd.sh x86_64` (or `arm64`, `x86`) cross-builds
the game from Linux. [Play and build on FreeBSD](docs/FREEBSD.md)

The experimental New Nintendo 3DS player uses the 400×240 top screen and
the same exported game data. `bash build-new-3ds.sh` builds a local 3DSX
and a ZIP for the SD card. [New 3DS build and test guide](docs/NINTENDO_3DS.md)

The Wii U preview shows the game on the TV and the party, menus and battle
commands on the GamePad, by touch too. `bash build-wiiu.sh` builds it with
devkitPro's Wii U SDK. [Install and build guide](docs/WIIU.md)

PS3, PS4 and PS Vita previews install as homebrew packages. `bash
build-ps3.sh` and `bash build-ps4.sh` build the PKGs and `bash build-vita.sh`
builds the VPK, using open-source SDKs. [Install and build guide](docs/PLAYSTATION.md)

The Xbox 360 test build is a folder for RGH and JTAG consoles. It has not run
on a console yet and is not among the downloads. `bash
build-xbox360.sh` builds it with the open xsdk.
[Install and build guide](docs/XBOX_360.md)

For Android, `bash build-android.sh` builds `build/android/FFSeraph.apk`
(NDK r27c, SDK platform 34, a JDK). [Android build](docs/ANDROID_BUILD.md)

### Tests without retail data

CMake presets build into `build/` and run only the tests that need no retail
data. FFOracle evidence is read from the history of the `../FFOracle` checkout,
so clone it in full (not shallow). Imports whose pinned inputs are absent are
skipped, and their tests are reported as disabled with the label `provenance`.

~~~sh
cmake --preset linux-desktop && cmake --build --preset linux-desktop
ctest --preset contract-linux
~~~

On Windows use the `windows-x64` and `contract-windows` presets. The same
checks run in GitHub Actions on Linux x64, Linux ARM64 and Windows x64.

To check that the Windows frontends and tests still compile and link without a
Windows machine, cross-build them from Linux with MinGW-w64 (Debian/Ubuntu
package `g++-mingw-w64-x86-64`). This is a link check only; Windows releases
are built with MSVC.

~~~sh
cmake --preset windows-mingw-cross && cmake --build --preset windows-mingw-cross
~~~

## Project boundaries

- **FFSeraph** implements the shared runtime and its desktop frontends and launcher.
- **FFOracle** documents original behavior, decodes formats, and supplies
  reference models and conformance data.
- **FFArchitect** provides tools for inspecting and playtesting game data.

## Credits

- **Square Enix**, **Matrix Software**, and the original development team
  created the retail game. **Yoshitaka Amano** is credited for the original
  illustration. [Original game credits and product listing](https://www.matrixsoft.co.jp/products/979/)
- **The FFSeraph project maintainer**, project direction, integration,
  preservation and playtesting. Thanks also to contributors and testers
  whose work is recorded in the project history, including Claude and Codex
  for AI-assisted development.
- **FFOracle contributors** supplied original-engine research and tests.
  **GuyPerfect** researched Mobile scratchpad extraction and the Java
  engine. **PowerPanda** investigated the Mobile sprite formats.
  **Colmines92's FFDimensionsTool** supplied the reference Android extraction.
  [FFOracle research credits](https://github.com/sourmelee/FFOracle/blob/main/docs/reference/credits.md)
- **itouhiro's PixelMplus** provides the pixel font. **Sean Barrett and the
  stb contributors** provide image and Vorbis decoders. The launcher tools use
  Python, Tcl/Tk, Pillow, NumPy and PyInstaller. The shared player uses SDL and
  SDL_ttf.
  [Font attribution and license](third_party/pixelmplus/README.md) · [stb source and notices](third_party/stb/)

## License and disclaimer

Original code is licensed under [GPL-3.0-or-later](LICENSE). This independent project is unaffiliated with Square Enix. The license excludes game content and separately licensed components. See [credits, third-party terms and usage notes](NOTICE.md).
