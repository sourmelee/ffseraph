# macOS build (SDL frontend)

Status (16 December 2026): **not yet run on a Mac.** The SDL frontend has no
macOS-specific code. Evidence so far:

- It builds with clang 18 and libc++ (the C++ library macOS uses), with no
  errors. All 361 tests pass under libc++ too.
- The portable pieces are already in place:
  - SDL video, audio (CoreAudio through SDL) and controllers.
  - `flock()` save locking (found by CMake's symbol check).
  - Full-sync file replacement (`file_replace.cpp` handles `__APPLE__`).
  - HiDPI pointer mapping (`pointerPixels`).
- The retail data has no file names that differ only in letter case, so
  APFS's default case-insensitive filesystem is safe.

The first test machine is an Intel MacBook Air (Broadwell HD 6000, 4 GB)
running Sequoia through OpenCore Legacy Patcher. Nothing here is verified on
hardware until that test is done.

## Build

```
xcode-select --install                 # once
brew install cmake ninja pkg-config sdl2 sdl2_ttf
git clone https://github.com/sourmelee/ffseraph && cd ffseraph
git checkout portability/phase0
./build-macos.sh                        # builds build/macos/ffseraph_desktop
```

Options are environment variables:

- `BUILD_JOBS` (default 2, which suits 4 GB of memory).
- `ASSETS=/path/to/proper_obb` for the retail tests.
- `ORACLE_TESTS=ON`. This needs the FFOracle checkout beside the repo as
  `../Python`.
- `TARGETS="ffseraph_desktop seraph_touch_pad_tests ..."`.

## Run

Copy the `FFSeraph-data` folder from the Windows launcher's **Export for
device...** next to `build/macos/ffseraph_desktop`, then run:

```
build/macos/ffseraph_desktop
```

Saves go to `build/macos/saves/`. Some things to know:

- Function keys need **Fn** unless "Use F1, F2, etc. keys as standard
  function keys" is on in System Settings → Keyboard.
- Cmd+Q quits.
- If the window is black or very slow, the graphics stack (OCLP root patches)
  is the suspect. Try `SDL_RENDER_DRIVER=opengl build/macos/ffseraph_desktop`,
  then `SDL_RENDER_DRIVER=software` as the last resort. Report which one works.

## Tests

```
cd build/macos && ninja && ctest -j2 -E field_encounter_contracts
```

Building every test takes a while on a dual-core machine. The 192 KiB stack
test is Linux-only, because macOS has no `prlimit`; it is skipped.

## App bundle (FFSeraph.app)

```
brew install dylibbundler
python3 -m pip install pillow numpy pyinstaller==6.16.0   # Python 3.11+ with Tk (python.org build)
git clone https://github.com/sourmelee/ffl-ffd-analysis ../Python   # FFOracle; or set FFORACLE_ROOT
BUNDLE=1 ./build-macos.sh                                    # -> build/macos-app/FFSeraph.app
```

The app is the launcher. The game (`FFSeraphGame`), the converter, the font
(in Resources, where SDL's base path points) and the SDL, FreeType and
HarfBuzz libraries (in Frameworks) are all inside it. Data, imports and saves
live in `~/Library/Application Support/FFSeraph`. Put the OBB and `.sp`
files there, or choose their folder in the launcher. The app has an ad-hoc
signature but is not notarized, so open it the first time with right-click →
Open.

## Not done yet

1. **Universal build:** an Intel + Apple silicon build. The app is
   currently built for the Mac that builds it.
2. **Notarization:** needs a paid Apple Developer ID.
3. **The launcher's controller reader** is Windows-only (XInput), so the
   launcher has no controller navigation on macOS. The game itself has full
   controller support.
4. **Menu shortcuts.** Cmd-based shortcuts (Cmd+, for Options) and the
   Fn-key hints in the controls page are not added yet.
