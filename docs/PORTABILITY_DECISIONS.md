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

## Fidelity and quality of life

- **Original-exact by default; extras opt-in.** Defaults reproduce the
  original behaviour that FFOracle verified. Nothing below changes a default.
- Wanted quality-of-life options, on the shared **Options → Gameplay** page
  (`src/app_gameplay_menu.h`):
  - game speed 1x / 2x / 4x — **done**;
  - encounter control (off, half, normal) — not yet;
  - autosave on map change, and resume on launch — **done**. Both desktop
    frontends already wrote automatic checkpoints (field recovery) on every map
    entry and after 30 seconds of safe idle; those are the autosaves. They now
    carry the content identity (GDID) like player saves. *Resume on launch*
    (default off) opens the newest of the game files, Quick Save and latest
    checkpoint at startup; debug saves and saves for other game data are
    skipped;
  - faster text, and skipping scenes already seen — not yet.
- Rules for those options:
  - each is off unless the player turns it on;
  - none of them forks gameplay code per platform;
  - an option that only changes how the game is shown or stored needs no
    marker. Game speed is one: it runs extra 30 Hz steps per displayed frame
    and records every step's input, so journals, suspends and replays are
    unchanged. Autosave and resume on launch are others;
  - an option that changes what happens in the game (encounters, text timing
    if it alters step counts) is recorded in the save, so the session is never
    presented as original-exact, and exact replays and suspend journals refuse
    it rather than replaying it approximately.

## Screens that are not 16:9

- Scale pixel art by an integer with nearest-neighbour only, and show more of
  the field in the extra space (the expanded field view), instead of
  stretching or letterboxing by default.

## Continuous integration

- GitHub Actions is manual-only (`workflow_dispatch`) until January 2027,
  because the owner's monthly minutes are spent. Restore the `push` and
  `pull_request` triggers then.
