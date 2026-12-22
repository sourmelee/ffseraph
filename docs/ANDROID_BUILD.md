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

Signing: release APKs use the owner's own key (owner decision, 15 December).
Create it once and keep it, with its password, outside the repository:

```sh
keytool -genkeypair -v -keystore ffseraph-release.keystore -alias ffseraph \
    -keyalg RSA -keysize 4096 -validity 36500
ANDROID_KEYSTORE=/safe/place/ffseraph-release.keystore ANDROID_KEYSTORE_PASS=... bash build-android.sh
```

Without `ANDROID_KEYSTORE`, a per-machine debug key is created in the build
folder, which is fine for test builds. An APK signed with a different key
cannot update an installed one. Uninstalling deletes the app's folder, saves
included, so copy `saves/` off the device first. The application id
`org.ffseraph.game` is final (owner decision).

## Game data on the device

On first start without data the game asks for it. The player picks the
`FFSeraph-data` folder (from the launcher's **Export for device…**), or a
folder that contains it, in the system folder picker, and the app copies it
into its own storage. The copy goes to a `.partial` folder and is renamed
only once complete. The original is left where it was. Alternatively, copy
the folder over USB into the app's folder on shared storage:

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

**Controls:**
- Controllers work through SDL.
- On a phone with no controller, an on-screen pad shows (`src/touch_pad.h`): a D-pad, A (Confirm), B (Cancel), Menu and Pause.
- The pad hides when a key or controller button is used, and comes back on the next touch.
- Taps elsewhere act as clicks on menus.
- `--touch-pad` shows the pad on a desktop, for checking its layout.

**Not yet done:**
- The Retroid Dual Screen layout.
- An app icon.
- Placing the pad in the side bars of wide phone screens.

## Second display (after 0.3.2)

Dual-screen handhelds (AYN Thor, Retroid Pocket Dual) and the Retroid Dual
Screen add-on show the same second screen as the New 3DS: the status page,
the party menu and shops, and the battle windows, with taps; **Options →
Graphics → Swap screens** puts the game there instead. `FFSeraphActivity`
shows an Android `Presentation` with a `SurfaceView` on the first display in
`DisplayManager.DISPLAY_CATEGORY_PRESENTATION`, from `onStart` until
`onStop`, and follows displays being added and removed.
`src/android_second_screen.cpp` takes the surface (`ANativeWindow`,
RGBA8888, the display's own size) and its touches; the game draws that screen
with an SDL software renderer at whole-number UI scales and copies the frame
there, so pixels stay sharp. The status page and menus redraw only after
input or at most ten times a second. Swapped, the game itself is drawn in
software every frame, which costs more battery than the main screen's GPU
path.

Confidence: LOW until it runs on a device. It compiles in CI; whether a given
device lists its second screen as a presentation display, and the add-on's
touch input, need a hardware test. `adb logcat` shows "Second display: WxH"
when the game takes it.

## Touch and layout plan (owner decisions, 15 December)

These follow the first run on a Samsung A26 (2340x1080).

**Bugs to fix:**
- The app rotates even though the manifest asks for landscape. SDL's orientation hint overrides the manifest.
- Keyboard hints ("Enter Select / Shift Back") and Debug Tools appear on Android. Debug tools are for desktop only.
- In landscape the pad overlaps the game frame and the dialogue box.

**Decided:**
- **Orientation:** both are supported.
  - Landscape keeps the 16:9 game in the middle.
  - Portrait is Game Boy style: the game is on top at the largest whole scale, with the pad below.
  - In portrait, dialogue and battle menus move into the space between the game and the pad, with a UI laid out for portrait.
- **Wide screens:** the player picks per screen in Options → Display:
  - the pad in the side bars around a 16:9 game, or
  - the field expanded to fill the screen at a whole scale, under a translucent pad.
  - Battles stay 16:9 in both cases.
- **Pad look:** a retro pixel-art controller by default, scaled by whole pixels, with a minimal translucent style as an option.
- **Pad options:** size (S/M/L in whole-pixel steps), opacity, a left-handed swap, and vibrate on press.
- **Extra pad buttons:**
  - game speed (1x/2x/4x)
  - fast-forward for a seen scene (the "Seen scene" badge can also be tapped)
  - dash, held
- **Menus on touch:**
  - Rows are bigger, finger-sized, and a tap picks a row.
  - The pad stays, and B is Back.
  - Hints read "Tap / A Select, B Back".
- **Controller use:** any controller input hides every on-screen control, and menus go back to the normal PC/console look until the screen is touched again.
