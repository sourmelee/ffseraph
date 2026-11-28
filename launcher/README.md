# FFSeraph Windows launcher

1. Keep `FFSeraphLauncher.exe`, `FFOracleConverter.exe` and
   `FFSeraphGame.exe` in the same folder.
2. Put your Android OBB and any original Mobile `.sp` files beside the
   launcher, in its `raw_data` folder, or use **Choose folder** once to
   select their location. Chapter names such as `Chapter 3.sp` and
   `Chapter3.sp` map to the same FFOracle catalog slot.
3. Select **Import found files**. Add future chapters the same way. The
   converter also uses remembered sources that are still available.
4. Select **Play**. **Use Mobile artwork** chooses the validated Mobile
   replacements at startup. An existing `obb_data` directory can be used
   to start the Android game.

The converter preserves source files in place. New imports keep an
unchanged Android base and separate PNG replacements under
`launcher-data/profiles`. The game reads a separate composed directory
when Mobile artwork is selected. Unsupported artwork stays on Android.
Import errors leave the previous profile available.

The Mobile JAR contains two bitmaps used by the optional Mobile HUD
conversion. This startup profile uses the Android HUD layout, so the
launcher imports the OBB and scratchpads alone.

Game saves and preferences live beside `FFSeraphGame.exe`. Keep your
existing saves when updating an existing installation. Compatible saves
can be opened by either artwork choice for the same Android base.

## Build locally

Build the Release game and use a build environment with Python 3.11 or
later, Tk, Pillow, NumPy and PyInstaller 6.16.0. Run:

```powershell
./build-launcher.ps1 -Python 'C:\path\to\python.exe'
```

The build writes the three executables under `build/portable-launcher`.
It packages FFOracle from commit
`00e5599a3ff7c848d612da490dcda090ee80f514`. The resulting launcher and
converter can run without an installed Python or FFOracle checkout.
The package contains application binaries and converter recipe metadata.
