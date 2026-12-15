# Android build (G7)

Audit snapshot: 2026-12-15.

FFSeraph for Android is the SDL game (`src/linux_desktop.cpp`), built as
`libmain.so` and run by SDL 2.30's Java activity. The APK holds no game data.

## Build

On a Linux PC with Python 3, CMake, Ninja, curl, a JDK (17 or newer), the
Android NDK r27c and an SDK folder with `platforms/android-34` and
`build-tools/34.0.0`:

```sh
ANDROID_NDK=/path/to/android-ndk-r27c ANDROID_SDK=/path/to/sdk bash build-android.sh
```

The result is `build/android/FFSeraph.apk` with `arm64-v8a` and
`armeabi-v7a` libraries (`ANDROID_ABIS` picks the ABIs). Gradle is not used:

| Step | Tool |
| --- | --- |
| SDL2 2.30.11 and SDL2_ttf 2.24.0 (vendored FreeType, no HarfBuzz) from their GitHub release archives, checked by SHA-256 | `curl`, `sha256sum` |
| SDL2, SDL2_ttf and the game for each ABI (`android/CMakeLists.txt`, C++ statically linked) | NDK CMake toolchain, API 24 |
| SDL's Java activity plus `org.ffseraph.game.FFSeraphActivity` | `javac`, `d8` |
| Manifest and the font as an asset | `aapt2` |
| Alignment and signing | `zipalign`, `apksigner` |

Signing uses `ANDROID_KEYSTORE` when it is set. Otherwise a per-machine
debug key is created in the build folder, which is fine for sideloading. An
APK signed with a different key cannot update an installed one; uninstall
first. The application id is `org.ffseraph.game`.

## Game data on the device

The player copies `FFSeraph-data` (from the launcher's **Export for
device…**) into the app's folder on shared storage:

```
Android/data/org.ffseraph.game/files/FFSeraph-data/
```

From a PC over USB, that folder appears under the device's internal storage.
The game checks every file against `ffseraph-data.txt` when it starts. Saves
go to `Android/data/org.ffseraph.game/files/saves/`, and uninstalling the app
deletes them. If the data is missing, a message box shows that path.

## Status

**HIGH (checked in the cloud):**
- The APK builds.
- `apksigner verify` passes.
- `libmain.so` needs only `libSDL2.so`, `libSDL2_ttf.so` and the system C libraries. All of them are in the APK or on the device, and the NDK linker refuses undefined symbols.

**Not verified:** the game has not run on a device or emulator. Untested so far:
- start-up
- the data path
- controller input
- audio
- the Back button, which acts as Escape
- pause and resume

**Not yet done:**
- Touch controls for phones. Taps reach the menus as mouse clicks, but there is no on-screen pad.
- Importing data with the Android file picker.
- The Retroid Dual Screen layout.
- An app icon.
