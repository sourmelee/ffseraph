# FFSeraph portable builds

Download the package matching your CPU from [GitHub Releases](https://github.com/sourmelee/ffseraph/releases).
Keep your old installation and a separate copy of saves. Extract desktop
packages to a new writable directory. Never extract over an existing game.
No retail game data is supplied. Open FFSeraphLauncher and import your own
OBB or select an extracted folder. Optional Mobile artwork needs your own
scratchpads. Game-only packages use the launcher's **Export for device**
folder, named `FFSeraph-data`, beside the executable.

The Wii U has a homebrew bundle for the SD card. See
[FFSeraph on Wii U](WIIU.md).

PS3, PS4 and PS Vita have homebrew packages that install on the console. See
[FFSeraph on PS3, PS4 and PS Vita](PLAYSTATION.md) for installation, controls and
where to put the game data.

The Xbox 360 has a homebrew test build for RGH and JTAG consoles, not yet among
the downloads. See
[FFSeraph on Xbox 360](XBOX_360.md).

## Updating

The SDL game checks the public GitHub release list at startup. Stable builds
offer stable releases and preview builds can also offer previews. Declining
keeps the game on the current version. An offline or rate-limited check does
not prevent play. The game verifies the published SHA-256 before installing.

On Windows and Linux, the updater replaces the portable `FFSeraphGame`
executable and keeps a `.previous` copy beside it. Windows uses the system
`curl.exe`. Linux uses `/usr/bin/curl` and `/usr/bin/sha256sum`. The update
leaves the launcher, saves and imported data in place. If a release changes
the required support files, download the new portable package.

On macOS, the updater needs a writable location for the complete
`FFSeraph.app`. It verifies the new bundle and keeps the previous one in its
staging folder beside the app. On Android, the system installer may first
ask to allow FFSeraph to install apps and checks that the signing key matches.

For release builds, publish the complete packages and the compatible
Windows and Linux executable payloads used by the updater. Use names
`FFSeraph-<tag>-Windows-<arch>-game-update.exe` and
`FFSeraph-<tag>-Linux-<arch>-game-update`. macOS ZIPs and Android APKs use the
same names for manual and in-game installation. Change the desktop payload
suffix when a release requires new support libraries so older games do
not install an incompatible executable. Set `SERAPH_RELEASE_PRERELEASE`
to a suffix such as `rc.1` when configuring a preview.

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
- **FreeBSD** — `bash build-freebsd.sh x86_64|arm64|x86` on Linux. See
  [FFSeraph on FreeBSD](FREEBSD.md).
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
  Install Xcode Command Line Tools and CMake. In a Python 3.12 environment
  with Tk and the packages above, run `python3 -m pip install ninja`.
  Use a fresh build directory. Run `VENDORED_SDL=1 BUNDLE=1 bash build-macos.sh` and
  `codesign --verify --deep --strict build/macos-app/FFSeraph.app`.
  Run the app from Finder. It is ad-hoc signed, without notarization.
  See [macOS instructions](MACOS_BUILD.md) for the application data directory.

The [manual workflow](../.github/workflows/portable-preview.yml) runs only
when explicitly dispatched. It uses standard public runners and builds no
retail data into the packages. A maintainer downloads the aligned unsigned
APK and signs it locally with the persistent preview key using `apksigner`.

## Source and notices

The [source attached to each release](https://github.com/sourmelee/ffseraph/releases)
contains the build scripts. The launcher bundles converter code from
[FFOracle 65241d4](https://github.com/sourmelee/FFOracle/tree/65241d4fc4b5e47d958f4172ae90cc9be5b3eddd).
See [LICENSE](../LICENSE) and [NOTICE.md](../NOTICE.md). SDL and SDL_ttf
source versions used for Android and Windows are pinned in the build scripts.
