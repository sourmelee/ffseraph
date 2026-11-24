# FFSeraph desktop launcher — first implementation

This branch introduces the standalone Windows launcher, FFOracle import bridge,
private-release updater, PNG-only live graphics resolver, F1–F12 remappable
Controls menu, Windows CI packaging, and Linux core and Wine compatibility CI.
The integration tests and first release remain unfinished.

## Installation rules

- FFSeraphLauncher.exe is the GUI entry point.
- FFSeraphGame.exe is the existing playable Windows frontend, renamed through CMake.
- obb_data/ contains original extracted Android files and is never altered by Mobile conversion.
- sp_data/ contains only converted PNG replacement images.
- raw_data/ retains the user's original OBB and Mobile SP scratchpads after successful import.
- saves/, logs/, reports/, controls.cfg and launcher.json are local persistent user data.
- Missing Mobile PNG graphics fall back automatically to Android files. F1
  switches live field, battle and effect graphic resources without changing
  gameplay data, simulation state, saves or the input journal.
- All default F1–F12 shortcuts are exposed in a scrollable native Controls
  menu; keyboard keys and optional gamepad button chords can be reassigned.
- The Linux x64 **playable compatibility package** includes a native Linux
  launcher and uses Wine to run FFSeraphGame.exe. A native Linux game frontend
  is a separate future milestone.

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

1. Run an original OBB/SP import against retail assets in the packaged Windows
   launcher and validate every PNG produced by the pinned FFOracle recipe set.
2. Exercise the real F1 switch in field, battle, cutscene, menu and saves with
   the converted Mobile chapter set (the automated image tests use tiny fixtures).
3. Complete Windows CI and Linux Wine packaging checks; test browser sign-in,
   update-download, self-replacement and rollback end-to-end on both platforms.
4. Port the native game renderer, audio and XInput frontend to Linux (the Wine
   compatibility package is playable, but is not a native engine frontend).
5. Check all GUI/controller interactions on real hardware and complete release
   licensing and provenance checks.

No game archives, dumped assets or copyright-protected files are shipped or
uploaded through CI.

## Launcher Preview 2 conversion repair

The frozen executable now bundles all Pillow modules and has a noninteractive
`--self-test <report.json>` command that exercises real FFOracle conversion
functions with synthetic artwork. Windows and Linux packaging must pass this
check. Source filenames are normalized against canonical catalog slots
(e.g. Chapter 3.sp and Chapter3.sp both resolve to Chapter3). An optional
original Mobile JAR beside the launcher or in raw_data is validated by the
presence of icon_all.bmp and btl_system.bmp. Unrelated JARs are ignored.

The conversion report identifies discovered scratchpads, resolved/missing
slots, the selected JAR, selected recipes by kind, actual written filenames,
and the overlay total. If any recipe fails, retain inputs and retry after
correcting the cause. Successful PNGs remain in sp_data; the Android baseline
is never edited. Optional selected approved recipes are enabled explicitly.
