# FFSeraph Windows launcher

1. Double-click **FFSeraphLauncher.exe**. Keep `FFOracleConverter.exe` and
   `FFSeraphGame.exe` beside it. A local build puts all three in
   `build/portable-launcher`.
2. Put your Android OBB and any original Mobile `.sp` files beside the
   launcher, in its `raw_data` folder, or use **Choose folder** once to
   select their location. Chapter names such as `Chapter 3.sp` and
   `Chapter3.sp` map to the same FFOracle catalog slot.
3. Select **Import found files**. Add future chapters the same way. The
   converter also uses remembered sources that are still available.
4. Check the selected game-data path and artwork status, then select **Play**.
   The game offers the Mobile textures under **Options → Graphics** by kind.
   **Start with every Mobile category on** turns them all on for that run.
   Press **F1** in the game to switch between Android and your choices.

The converter preserves source files in place. New imports keep the
Android base and separate PNG replacements under `launcher-data/profiles`.
The renderer draws eligible replacement PNGs using the Android texture
geometry. Missing or mismatched replacements fall back to Android.
Import errors leave the previous profile available.

An OBB import retains the original music sample intervals in a small file
beside its extracted asset directory. When opening an older profile, the
launcher restores those intervals using the matching original OBB if it is
still available. This keeps the imported Ogg files and save identities intact.

The November 28 catalog adds 197 effect textures verified against two Android
OBBs. The converter checks those pixels again for the files you supply.
An OBB-only import can use 191 exact textures from its retained Mobile picture
packs. The other six use the Chapter 1 scratchpad.
The first launch after import verifies the data and records file metadata.
Later starts reuse that verification when the profile and files still match.
Choose **Verify assets** to repeat the content checks. Successful imports
move the verified `.obb` and `.sp` files found beside the launcher into its
`assets/` folder. **Organize archives** does the same for an existing import.
Archives selected from other folders stay where they are.

**Draw missing Mobile textures in the phone's style** is on by default. The
scratchpads that exist hold art for about 1,256 of Android's 2,120 textures
of these kinds. The converter makes stand-ins for 739 more: where the phone
has the same picture in other colors, its own shapes are recolored, otherwise
Android's picture gets the phone's big pixels (2x2) and number of colors.
They are marked `phone-style-recoloured` and `phone-style-reduced` in
`active.json`. Names of chapters and logos stay as they are. From a terminal:
`FFOracleConverter --style off import`. The setting applies to the next
import.

The game chooses Mobile textures by kind (Characters, Monsters, Tilesets,
Battle backgrounds, Battle effects, Field effects, Menus and HUD) instead of
one by one. Earlier per-texture choices in `artwork-options.txt` are no
longer read.

The catalog also offers 90 monster palettes and 24 effect textures
labelled **review draft**. The December update adds seven optional native
monster palettes for models 13, 43, 60 and 64. Their recipe IDs begin with
`dec02-mon`. Check **Include review drafts** and import again to convert
all of them. Use FFOracle's permanent Unified graphics review to compare the images,
record a decision or export a proposed fix.

The Mobile JAR contains two bitmaps used by the optional Mobile HUD
conversion. This startup profile uses the Android HUD layout, so the
launcher imports the OBB and scratchpads alone.

Game saves live in `saves` beside `FFSeraphGame.exe`. The display settings,
raw files and imported profiles also live in the portable folder.
Both artwork choices open compatible saves for the same Android base.
The portable launcher defaults to the data it imported into
`launcher-data/profiles`, or to a bundled `obb_data` directory.
Play uses the folder shown in the launcher.

**Export for device…** copies the selected game data into a
`FFSeraph-data` folder you choose, for handhelds, consoles and Android that
run FFSeraph without the launcher. With **Export Mobile assets** checked,
the imported Mobile textures go to `FFSeraph-data/mobile`. Copy that whole
folder to the device; `README-DEVICE.txt` inside explains the rest, and the
game checks every file against `ffseraph-data.txt` when it starts. From a
terminal: `FFSeraphLauncher export-device FOLDER` (add `--without-mobile`
to leave the Mobile textures out).

## Library of games

The list holds the games you can play. **Final Fantasy Dimensions** is always
first and is selected whenever the launcher opens. **Play**, a double-click or
Enter starts the selected game.

**Add game…** takes a game made with FFArchitect, a file that ends in
`.ffgame`. You can also drop such a file on `FFSeraphLauncher.exe`. Choose
**Keep in library** or **Play once**. The file holds only what its maker
changed and made, so import your own Final Fantasy Dimensions files first. If they are
from another edition than the maker's, the launcher names the file that
differs. Adding a newer version of a game updates it.

Each game keeps its saves in its own folder; **Open saves** shows it. Your
settings are the same in all games. Saves go on working after an update unless
the maker marked the new version, and the launcher says so before you update.
**Remove** takes a game off the list and keeps its saves.

**Check save…** and **Export for device…** work on the selected game.

From a terminal: `FFSeraphLauncher add FILE`, `games`, `play-game NAME`,
`remove-game NAME` and `export-device --library-game NAME FOLDER`. With
`--result FILE` before the command, the outcome is written there as JSON.
[Formats and rules](../docs/GAME_LIBRARY.md)

## Game files and saves

**Check save…** uses the game's compatibility rules. The audited 1.1.9 and
1.2.0 extracts can load each other's native saves. Exact sessions also
verify the recorded text layout and final state during load. For
incompatible sources, **Choose folder** remembers an explicitly selected
extracted data folder. Artwork overlays are verified for the selected
base separately.
**Use imported data** explicitly selects the imported base. **Use automatic
data** restores automatic selection. The command line accepts
`FFSeraphLauncher.exe --use-game-data imported` or `--use-game-data auto`.

Open **Config → Desktop → Controls** in the game to remap F1–F12. On the Controller
page, select a desktop shortcut and hold both buttons together, then release
them. Delete clears a shortcut's chord. Gameplay retains single-button
bindings, including the contextual field Dash button.

## Build locally

Use Windows x64, PowerShell 7, Git, CMake, the Visual Studio 2022 C++
desktop workload and Python 3.11 or later with Tk. Clone FFOracle
as a sibling directory named `Python`, with the commit in
[recipe-source.json](recipe-source.json) available. To use a different
checkout, pass `-OracleRoot 'D:\path\to\FFOracle'`.

From the FFSeraph checkout, create the build environment once. If you
already have a suitable Python environment, pass its executable to
`-Python` in the final command.

```powershell
python -m venv .\build\launcher-venv
.\build\launcher-venv\Scripts\python.exe -m pip install 'PyInstaller==6.16.0' Pillow NumPy
.\build-launcher.ps1 -Python .\build\launcher-venv\Scripts\python.exe
```

The script configures the game on the first run, builds the Windows Release
game target incrementally and packages the launcher and pinned converter.
Open `build/portable-launcher/FFSeraphLauncher.exe` when it finishes. To
build into a different folder, add `-Output 'D:\Games\FFSeraph'`.

Close the programs in the destination folder before updating it. The build
replaces the three executables and preserves saves, settings and imported
data. To refresh an existing package after a C++ change, run
`./build-launcher.ps1 -GameOnly`. This updates the game executable and
skips Python packaging. After launcher or converter changes, run the full
build again.

If PowerShell flags scripts in a trusted downloaded checkout as unsigned,
review the files and unblock them with
`Unblock-File -LiteralPath ./build-launcher.ps1,./build-narration.ps1`.

Players can run the resulting package without Python or an FFOracle checkout.
Supply your own retail files when setting up game data.
