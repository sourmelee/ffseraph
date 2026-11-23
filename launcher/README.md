# FFSeraph desktop launcher — first implementation

This branch introduces a standalone Windows launcher foundation, FFOracle import
bridge, private-release updater, Windows CI packaging and Linux native-core CI.
It does not yet complete every requested runtime feature.

## Installation rules

- FFSeraphLauncher.exe is the GUI entry point.
- FFSeraphGame.exe is the existing playable Windows frontend, renamed through CMake.
- obb_data/ contains original extracted Android files and is never altered by Mobile conversion.
- sp_data/ contains only converted PNG replacement images.
- raw_data/ retains the user's original OBB and Mobile SP scratchpads after successful import.
- saves/, logs/, reports/, controls.cfg and launcher.json are local persistent user data.
- Missing Mobile graphics should use the Android baseline automatically once the runtime
  image resolver is integrated. Current game still runs against obb_data only.

## FFOracle and recipes

FFOracle authority is pinned to public sourmelee/ffl-ffd-analysis commit
00e5599a3ff7c848d612da490dcda090ee80f514, FFOracle v0.41.0.
The Windows build bundles the Python ffd/ code and data/ recipes using PyInstaller.
No external Python install is required for a packaged launcher.

All enabled entries in data/approved_ports.json are considered. Disabled entries
within the approved catalog can be individually selected. Unapproved draft catalog
entries are never enabled. Recipes that add asset IDs or alter gameplay tables are
skipped. The bridge only writes validated PNG images that replace existing Android
PNGs; it rejects all DAT, OGG, MSD, and other non-PNG output.

Incremental conversion keeps existing sp_data/ files, and can merge newly imported
chapters. Scratchpad collisions are detected. Import proceeds through a staging
directory and publishes the result after validation, preserving the Android base.

## Windows developer run

From the root of an FFSeraph checkout, first supply a checked-out FFOracle
version through the FFSERAPH_ORACLE_DIR environment variable or vendor/fforacle.

    python -m pip install pillow numpy pygame
    python launcher/ffseraph_launcher.py
    python -m unittest discover -s launcher/tests -v

Build C++ game with Visual Studio 2022 and CMake:

    cmake -S . -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --target ffseraph_narration --config Release

The CMake target retains its internal name, but its output is FFSeraphGame.exe.

## Private stable update delivery

The packaged Windows launcher includes gh.exe from the GitHub runner.
GitHub CLI's OAuth device-code sign-in uses a browser and its own OS-backed
credential handling; FFSeraph stores no access token in launcher.json.
The launcher checks private sourmelee/ffseraph stable releases, asks before
downloading, and runs a detached copy of itself to replace only application
files. Release archives exclude all game assets and personal files.

The GitHub Actions workflow builds a Windows x64 ZIP; Linux CI currently
produces *non-playable* C++ core/test binaries. Linux desktop requires
replacing Windows-only GDI+, XInput and audio frontend dependencies.

## Outstanding before a public-ready release

1. Add the in-game PNG resolver to the native rendering code and reset the
   appropriate sprite, field, battle, portrait and HUD caches on F1.
2. Unify keyboard and controller action bindings, migrate controls.cfg, expose
   F1–F12 actions in Controls, and support an optional two-button pad chord.
3. Run a legitimate OBB/SP import against retail assets in the actual Windows
   packaged executable and test conversion output with FFOracle fixtures.
4. Test Windows GitHub Actions, private browser login, updates and rollback
   end-to-end; verify PyInstaller's complete pinned dependency bundle.
5. Implement the Linux playable frontend as a separate follow-on milestone.

No game archives, dumped assets or copyright-protected files are shipped or
uploaded through CI.
