# FFSeraph Windows launcher

1. Keep `FFSeraphLauncher.exe`, `FFOracleConverter.exe` and
   `FFSeraphGame.exe` in the same folder.
2. Put your Android OBB and any original Mobile `.sp` files beside the
   launcher, in its `raw_data` folder, or use **Choose folder** once to
   select their location. Chapter names such as `Chapter 3.sp` and
   `Chapter3.sp` map to the same FFOracle catalog slot.
3. Select **Import found files**. Add future chapters the same way. The
   converter also uses remembered sources that are still available.
4. Check the selected game-data path and artwork status, then select **Play**.
   **Use Mobile artwork** sets the initial artwork when an overlay is verified
   for the selected data. Press **F1** in the game to switch available artwork.
   Android startup defers preparing the Mobile images until the first switch.

The converter preserves source files in place. New imports keep the
Android base and separate PNG replacements under `launcher-data/profiles`.
The renderer draws eligible replacement PNGs using the Android texture
geometry. Missing or mismatched replacements fall back to Android.
Import errors leave the previous profile available.

The November 28 catalog adds 197 effect textures verified against two Android
OBBs. The converter checks those pixels again for the files you supply.
An OBB-only import can use 191 exact textures from its retained Mobile picture
packs. The other six use the Chapter 1 scratchpad.
**Optional artwork** also offers 90 monster palettes and 24 effect textures
labelled **review draft**. Select an individual draft and import again to try
it. Use FFOracle's permanent Unified graphics review to compare the images,
record a decision or export a proposed fix.

The Mobile JAR contains two bitmaps used by the optional Mobile HUD
conversion. This startup profile uses the Android HUD layout, so the
launcher imports the OBB and scratchpads alone.

Game saves and preferences live beside `FFSeraphGame.exe`. Keep your
existing saves when updating an existing installation. Compatible saves
can be opened by either artwork choice for the same Android base.
If an import uses different game data from the original save, use
**Choose folder** to select the original extracted Android directory.
**Check save…** reads the selected `.ffsave` and compares its game-data
fingerprint with the chosen folder. Suspended sessions also depend on their
recorded runtime and text layout. A different Android base can still play with
its own artwork while the imported overlay is unavailable. **Use imported
data** restores the imported base. The command line also accepts
`FFSeraphLauncher.exe --use-game-data imported`.

Open **Config → Controls** in the game to remap F1–F12. On the Controller
page, select a desktop shortcut and hold both buttons together, then release
them. Delete clears a shortcut's chord. Gameplay retains single-button
bindings, including the contextual field Dash button.

## Build locally

Build the Release game and use a build environment with Python 3.11 or
later, Tk, Pillow, NumPy and PyInstaller 6.16.0. Run:

```powershell
./build-launcher.ps1 -Python 'C:\path\to\python.exe'
```

The build writes the three executables under `build/portable-launcher`.
The recipe source manifest pins the FFOracle commit shared by the build and
the converter's `--version` output. [Recipe source](recipe-source.json)

The resulting launcher and
converter can run without an installed Python or FFOracle checkout.
The package contains application binaries and converter recipe metadata.
