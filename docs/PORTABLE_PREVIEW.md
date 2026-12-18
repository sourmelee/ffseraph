# FFSeraph 0.2.19 portable preview

Download the package matching your CPU from [GitHub Releases](https://github.com/sourmelee/ffseraph/releases).
Keep your old installation and a separate copy of saves. Extract desktop
packages to a new writable directory. Never extract over an existing game.
No retail game data is supplied. Open FFSeraphLauncher and import your own
OBB or select an extracted folder. Optional Mobile artwork needs your own
scratchpads. Game-only packages use the launcher's **Export for device**
folder, named `FFSeraph-data`, beside the executable.

Use the D-pad or keyboard on portrait file pages. Pointer selection can
disagree with the visible card. Check the slot number before confirming.
A suspended session with a different layout or unsupported glyphs can still
require its old player. Load it there and save again at an ordinary field
save point. Keep the originals.

## Reproduce the build

Use the release tag from the download. Clone FFOracle next to FFSeraph as
`Python` with its history, including the [converter pin](../launcher/recipe-source.json).
Desktop packaging requires Python 3.11–3.13 with Tk, Pillow, NumPy and
PyInstaller 6.16.0. In an activated virtual environment run
`python -m pip install PyInstaller==6.16.0 Pillow numpy`.
Build in a fresh checkout. The engine is C++17.

- **Windows x64** — install Visual Studio 2022 Desktop C++ and CMake.
  Run `./build-launcher.ps1 -Python (Get-Command python).Source` in PowerShell.
  Open `build/portable-launcher/FFSeraphLauncher.exe`.
- **Windows x86 game** — after fetching the SDL dependencies above, configure
  a second Visual Studio build with `-A Win32` and the same SDL prefixes as
  [build-game.ps1](../build-game.ps1). Build the Release `ffseraph_desktop`
  target and keep both DLLs and the font together with it. The pinned Windows
  SDL packages contain x86 and x64 libraries only.
- **Windows ARM64 game** — the [additional builds](../.github/workflows/extra-preview.yml)
  workflow builds SDL from its hash-checked sources using the vendored
  CMake project under `android/`. Select ARM64 in Visual Studio 2026 and
  run the Windows PowerShell steps in that workflow on an ARM64 host.
- **Linux x86-64** — install CMake, GCC, pkg-config, SDL2 and SDL2_ttf
  development headers and Python with Tk. Run `bash build-launcher-linux.sh`,
  then `build/portable-launcher-linux/FFSeraphLauncher`.
- **Linux ARM64** — see [device builds](LINUX_DEVICE_BUILD.md) for cross
  compilation. For a native Ubuntu 24.04 ARM64 build, use the commands in
  the [manual workflow](../.github/workflows/portable-preview.yml) under
  `linux-arm`. Run `./FFSeraphGame` beside your exported package.
- **Android** — see [Android setup](ANDROID_BUILD.md). Install NDK r27,
  platform 34, Build Tools 34.0.0, JDK 17, CMake and Ninja. Set
  `ANDROID_SDK` and `ANDROID_NDK`, then run `bash build-android.sh` on Linux.
  Preserve the signing key outside Git. A local build has its own signature.
  The preview APK is for sideloading. If signatures differ, export your
  saves before uninstalling. Android removes app data on uninstall.
  Launch the app and choose the exported folder. The default APK contains
  arm64-v8a and armeabi-v7a. For an Intel device or emulator set
  `ANDROID_ABIS="x86 x86_64"` for a separate build.
- **macOS** — use a native terminal on each of Apple silicon and Intel.
  Install Xcode Command Line Tools and Homebrew, then run
  `brew install cmake ninja pkg-config sdl2 sdl2_ttf dylibbundler python-tk@3.13`.
  Create and activate a Python 3.13 environment with Tk and the packages
  above. Run `BUNDLE=1 bash build-macos.sh` and
  `codesign --verify --deep --strict build/macos-app/FFSeraph.app`.
  Run the app from Finder. It is ad-hoc signed, without notarization.
  See [macOS instructions](MACOS_BUILD.md) for the application data directory.

The [manual workflow](../.github/workflows/portable-preview.yml) runs only
when explicitly dispatched. It uses standard public runners and builds no
retail data into the packages. A maintainer downloads the aligned unsigned
APK and signs it locally with the persistent preview key using `apksigner`.

## Source and notices

The [tagged source](https://github.com/sourmelee/ffseraph/tree/v0.2.19-rc.1)
contains the build scripts. The launcher bundles converter code from
[FFOracle 23097ad](https://github.com/sourmelee/ffl-ffd-analysis/tree/23097ad745a7b48c151f6b89e1dc8e3deea3ff49).
See [LICENSE](../LICENSE) and [NOTICE.md](../NOTICE.md). SDL and SDL_ttf
source versions used for Android and Windows are pinned in the build scripts.
