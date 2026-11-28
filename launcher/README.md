# FFSeraph desktop launcher

Build FFSeraph and run `FFSeraph Launcher.cmd`. The source launcher uses
Python 3.11 or later with Tk. Install Pillow and NumPy into the same Python
environment for conversions. The script uses the Python configured by CMake
when available. Set `FFSERAPH_LAUNCHER_PYTHON` to point it to a specific
Python executable.

The launcher finds FFOracle at `../Python` by default. Set
`FFSERAPH_ORACLE_DIR` to use a different local checkout. The verified
converter is FFOracle `00e5599a3ff7c848d612da490dcda090ee80f514`.

## Choose a profile

- **Android** uses the imported OBB or the existing `../Android/proper_obb`.
- **Mobile** uses the existing `../Android/proper_obb_mobile`.
- **Android with Mobile artwork** uses the imported Android game with
  compatible artwork from your selected Mobile scratchpads.

Choose an Android OBB, select a scratchpad for each chapter you have, and
optionally select the Mobile JAR. The launcher remembers the paths of the
active selection. Enabled approved recipes run automatically. The Optional
Artwork tab offers additional recipes from that catalog.

The launcher activates a new profile after conversion and validation finish.
It checks PNG decoding and requires the Android canvas dimensions. Assets that
would need new game data or coupled layout changes are listed in
`launcher-data/active.json`. Failed conversions leave the active profile
available and record recipe errors in `launcher-data/last-import.json`.
Recipes with missing donor chapters stay on Android artwork until those
scratchpads are included. The launcher keeps source files in place and stores
imported profiles under `launcher-data/profiles`.

Choose the artwork when starting the game. The hybrid profile occupies a
second copy of the game directory so the existing runtime can read it directly.
Old profiles remain available on disk for game processes that started from them.
The launcher starts the main executable from its usual location, so the
existing save and preferences directory applies to every profile.
Save compatibility still depends on the selected game data. For older
checkpoints, use the asset directory that produced them.

## Command line

```powershell
& '.\FFSeraph Launcher.cmd' import --obb 'D:\My Files\main.obb' --chapter 'Chapter3=D:\My Files\Chapter 3.sp'
& '.\FFSeraph Launcher.cmd' import --repeat
& '.\FFSeraph Launcher.cmd' import --repeat --rebuild
& '.\FFSeraph Launcher.cmd' play hybrid
```

Use `--workspace PATH` before a command to isolate test imports. The existing
Opening Preview scripts remain usable.
