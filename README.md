# FFSeraph

FFSeraph is an independent C++17 Windows engine for *Final Fantasy Dimensions*,
originally released in Japan as *Final Fantasy Legends: Hikari to Yami no
Senshi*. It runs using retail game data supplied by the player. The engine is
developed against documented behavior and test vectors from FFOracle.

The main campaign has been verified through the final battle, ending, credits,
and a reload of the completed game. Optional content and differences between
the original releases are still being tested.
[Campaign verification](reports/campaign-milestone-020.md) · [Current development](CURRENT.md)

## Play the campaign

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

[Launcher setup, artwork choices, and troubleshooting](launcher/README.md)

## Controls

Use the arrows, D-pad, or left stick to move and select. The first mouse
click enables mouse input. Keyboard or controller input takes focus back.

| Action | Keyboard | Xbox controller |
| --- | --- | --- |
| Confirm, interact, or operate a vehicle | Enter or Space | A |
| Cancel or dismiss | Shift or Backspace | B |
| Dash in the field | Hold Shift while moving | Hold B while moving |
| Open the party menu | Esc | Y |
| World Map, shop tabs, or battle Auto/Run | M | X |
| Previous or next member, page, or tab | Q / E | LB / RB |
| Pause gameplay | P | Start |
| Toggle the minimap | Tab | View / Back |
| Switch between available artwork | F1 | LT + RT |

**Party menu → Config → Desktop** opens Display, Controls, Window Colors,
and soundtrack selection. Menu prompts follow the active device and remapped
buttons. **F10** opens the desktop pause menu. **F4** opens Debug Tools with
story inspection, recovery, bookmarks, and issue capture. **F5/F6** open
the separate Replay State screens.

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
Tests that use retail data need a local asset directory. Configure
`SERAPH_ANDROID_ASSETS` in CMake to point to it.

[Build requirements and FFOracle checkout](launcher/README.md#build-locally) ·
[Changelog](CHANGELOG.md) · [Development handoff](HANDOFF.md)

## Project boundaries

- **FFSeraph** implements the Windows runtime and launcher.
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
  [FFOracle research credits](https://github.com/sourmelee/ffl-ffd-analysis/blob/main/docs/reference/credits.md)
- **itouhiro's PixelMplus** provides the pixel font. **Sean Barrett and the
  stb contributors** provide image and Vorbis decoders. The Windows tools
  also use Python, Tcl/Tk, Pillow, NumPy and PyInstaller.
  [Font attribution and license](third_party/pixelmplus/README.md) · [stb source and notices](third_party/stb/)
