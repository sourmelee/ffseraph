# Portability decisions

Snapshot: 2026-12-14. Decisions the owner made during the cross-platform
audit, with what they mean for the code. The audit document and roadmap hold
the reasoning; this file is the short list developers check before changing
platform behaviour.

## Saves

- `.ffsave` (FFSV) is the only player-facing save format. New platforms write
  only `.ffsave`. Legacy `.ffs` is read for old regression evidence but not
  extended, optimised, ported or mass-converted. (HIGH, owner decision)
- Game data is identified by content (`GDID` chunk) as well as the original
  fingerprint. Text stays part of the identity; Mobile artwork never changes
  it. See [NATIVE_SAVE_IDENTITY.md](NATIVE_SAVE_IDENTITY.md).

## Packaging

- The Windows and Linux launcher prepares the extracted game data. Console
  builds ship as an executable plus instructions for where to put the files.
  Each platform validates the data on the device and uses one fixed
  fingerprint per package. (HIGH, owner decision)
- Device package (implemented 15 December): the launcher's **Export for
  device…** writes `FFSeraph-data/` = `game/` (flat copy), the music loop table
  and `ffseraph-data.txt` (sizes + content identity, written last so an
  interrupted copy is never mistaken for a package). A port checks it with
  `verifyGameDataPackage` before play; content identity, not the folder name or
  stray files, decides. Where each port looks for the folder is decided per
  port. (HIGH, `tests/game_data_package_tests.cpp`, retail: 2533 files)
- Linux ARM64 devices (implemented 15 December): one aarch64 package built
  with Zig for glibc 2.27 and the pinned pysdl2-dll SDL, so the same files
  run on the Pi 400 and on handheld firmware. Emulated runs only; hardware
  results go in `docs/LINUX_DEVICE_BUILD.md`. (HIGH for the build, LOW for
  devices until tested)
- FreeBSD (implemented 24 December): x86-64, ARM64 and x86 packages
  cross-built with Zig for FreeBSD 14.0, with the player's own SDL2 packages.
  x86 is for FreeBSD 14 only, because FreeBSD 15 has no i386 release (owner
  decision). (HIGH for build and the headless checks on FreeBSD 14.5 and 15.2, LOW for
  a desktop session until tested)
- Wii U, PS3 and Xbox 360 (owner, 25 December), in this order, only with open
  tool chains. They are the first big-endian machines: files are read and
  written byte by byte, so saves and data stay the same files. The Wii U is
  built with devkitPPC and wut and played in Cemu. Its GamePad is the second
  screen that the New 3DS and Android already had. [Wii U](WIIU.md) (HIGH
  for the build and the emulator run, LOW for a console until tested) The PS3
  is built with ps3toolchain and PSL1GHT. Its compiler comes without threads,
  so GCC's C++ library is built again on a thread layer of our own, and SDL
  gets drivers of our own because the existing PS3 ports of SDL neither blend
  nor clip. The run in RPCS3 showed four more needs of this tool chain: the
  C++ library must start after PSL1GHT has connected locks and memory; the
  program must have a single table of addresses, or a C++ exception leaves
  the wrong one in use; newlib's sine and other functions are inaccurate, so
  SDL's fdlibm functions replace them; and SDL 2.32 frees a renderer itself.
  [PlayStation](PLAYSTATION.md) (HIGH for the build and the emulator run, LOW
  for a console until tested) The Xbox 360 is built with xsdk, which has
  threads, sockets and a graphics layer but SDL 3 only, so SDL 2 gets drivers
  of our own there too. [Xbox 360](XBOX_360.md) (HIGH for the build, LOW for
  everything that needs a run)
- Rounding (25 December): GCC and Clang compile with `-ffp-contract=off`.
  Processors with fused multiply-add (ARM64, PowerPC) would otherwise round
  once where the others round twice. (HIGH)
- Stack budget (15 December): the game's main loop must fit in 192 KiB of
  stack (`linux_desktop_stack_budget`); measured peak in the smoke run is
  between 128 and 160 KiB. Console ports run the game loop on a thread they
  create with at least 512 KiB, which leaves room for deeper battle paths
  the smoke run does not reach. Worker threads (music loading, capture) need
  their own measurement before a port sets their size. (HIGH for the
  measurement, MEDIUM for the 512 KiB margin)
- PNG decoding (H6, done 15 December): stb_image is the only decoder on
  every platform. The owner ran `seraph_png_decoder_parity_tests` on Windows
  with retail data: 2,137 files, 172,264,290 pixels, 0 files differing on any
  visible pixel. That includes the 2,131 files with gAMA chunks and the five
  short PNGs. (HIGH)
- Android before Switch (owner, 15 December). First APK: SDL 2.30 activity,
  no Gradle, application id `org.ffseraph.game`, data in the app's
  shared-storage folder, per-machine debug signing until a release key is
  chosen. Phone touch controls, file-picker import and the Dual Screen
  layout come next. (Built and checked statically; not yet run on hardware)
- Windows text follows the SDL whole-pixel rule (owner, 15 December).
- No retail assets are distributed. FFOracle stays public; it contains no
  retail assets.

## Feature parity

- **Player features everywhere.** Every menu, setting and quality-of-life
  option a player can reach on Windows is available on every platform. Debug
  tools (Story and Battle Inspectors, Stop History, Replay State screens,
  enemy reveal, issue capture) stay on the Windows and Linux desktop builds.
- Shared app-shell code lives in portable headers (`src/app_*.h`) with no
  window-system calls. A frontend draws the rows and applies the returned
  effect (full screen, window size) with its own API. First piece: the
  Display menu, `src/app_display_menu.h`, used by both desktop frontends.
  Linux also uses the shared title rows (`src/app_title_menu.h`, the Windows
  order: New Game, Load Game, Options, then Resume, Continue Quick Save and
  Resume Field Recovery only when they apply, Quit) and switches artwork like
  Windows (background load on first use, a short notice each time, and a hint
  when nothing was imported). Windows keeps its own title code for now plus
  the desktop-only Load State row; moving it onto the shared rows needs a
  Windows smoke run.

## Fidelity and quality of life

- **Original-exact by default; extras opt-in.** Defaults reproduce the
  original behaviour that FFOracle verified. Nothing below changes a default.
- Wanted quality-of-life options, on the shared **Options → Gameplay** page
  (`src/app_gameplay_menu.h`):
  - game speed 1x / 2x / 4x — **done**;
  - encounter control (Normal / Half / Off) — **done**. It scales the map's
    encount ratio, the value common event 262 rolls against (FFOracle
    `formats/battles.md`, "Random-encounter roll"): Half = ratio / 2 (at least
    1), Off = 0, so the script ends before its step counter. Area weights and
    formations are untouched. Checked on the archived Counter route: original
    play rolls formation 4 at frame 8028, Off does not;
  - autosave on map change, and resume on launch — **done**. Both desktop
    frontends already wrote automatic checkpoints (field recovery) on every map
    entry and after 30 seconds of safe idle; those are the autosaves. They now
    carry the content identity (GDID) like player saves. *Resume on launch*
    (default off) opens the newest of the game files, Quick Save and latest
    checkpoint at startup; debug saves and saves for other game data are
    skipped;
  - field text speed (Normal / Fast / Instant) — **removed** (owner,
    2026-12-24). HIGH: `field_constant` byte `0x6e` is 0, so the original
    shows every retail dialogue page whole and never types; the option
    changed nothing a player could see. **Message speed** in the game's own
    Config now types dialogue out instead (`src/typed_text.h`; 1 is the
    original's whole pages, 2 to 6 are 120, 60, 40, 25 and 15 letters a
    second). It is presentation only: the frontend draws part of the page
    the game already shows, and keeps the first Confirm for itself. Pages
    that close or turn by themselves are never typed. The original use of
    the setting, scaling timed battle captions, is unchanged;
  - boosts (owner, 2026-12-24) — **done** (`src/story_boosts.h`,
    `src/app_boost_menu.h`): EXP / AP / gil rates, battle helpers, save
    anywhere, reserve EXP and one-time gifts, as assists by the rules below.
    Each is a recorded `StoryInput::Kind::boost`. No damage covers HP loss
    from attacks and Sap, not instant death or status. A save made away from
    a save point carries the exact place, like a Quick Save;
  - fast-forward of scenes already seen — **done** (`src/scene_fast_forward.h`).
    "Seen" is tracked per piece of dialogue, not per event: a fingerprint of
    the speaker and laid-out lines of every field message and sentence the
    player has had on screen, kept in `seen-text.txt` beside the other
    preferences, so an event that later shows new text stops there. The
    Fast-forward control (default F, no controller default) runs the scene
    at 8 steps per frame and presses Confirm on alternate steps; it stops at
    new dialogue, any choice or text entry, menus, shops, saving, battles and
    when the player regains control. These are ordinary recorded inputs, so
    no Assisted mark. Checked on the real opening: it runs from the first
    scene frame to the name entry (frame 2744; watched: 2747) and stops at
    once when nothing has been seen;
  - on-screen speed indicator (top-right "2x" / "4x") and a remappable Game
    speed control (default G, no controller default) that cycles 1x / 2x / 4x
    during play — **done**. Control files written before it load unchanged and
    gain G, or the first free letter when a player already bound G.
- Rules for those options:
  - each is off unless the player turns it on;
  - none of them forks gameplay code per platform;
  - an option that only changes how the game is shown or stored needs no
    marker. Game speed is one: it runs extra 30 Hz steps per displayed frame
    and records every step's input, so journals, suspends and replays are
    unchanged. Autosave and resume on launch are others;
  - an option that changes what happens in the game (encounters, boosts)
    is an **assist**, decided 2026-12-14:
    - the frontend applies it only through a recorded input
      (`StoryInput::Kind::assists` or `boost`), so native suspends replay it exactly;
    - the runtime marks the session as assisted for good, even after
      switching back to Normal; the mark joins the story fingerprint, so
      original-play fingerprints are unchanged;
    - native saves carry a required `ASST` chunk (older builds refuse the save
      instead of silently dropping the mark) and save cards say "Assisted";
    - legacy Replay States (`.ffs`), which are original-play regression
      evidence, refuse assisted sessions, and automatic rolling Replay
      States stop for them.

## Screens that are not 16:9

- Scale pixel art by an integer with nearest-neighbour only, and show more of
  the field in the extra space (the expanded field view), instead of
  stretching or letterboxing by default.

## Continuous integration

- GitHub Actions is manual-only (`workflow_dispatch`) until January 2027,
  because the owner's monthly minutes are spent. Restore the `push` and
  `pull_request` triggers then.
