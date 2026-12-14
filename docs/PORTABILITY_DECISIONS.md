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
- Wanted quality-of-life options (not yet implemented):
  - game speed 2x / 4x;
  - encounter control (off, half, normal);
  - autosave on map change, and resume on launch;
  - faster text, and skipping scenes already seen.
- Rules for those options:
  - each is off unless the player turns it on;
  - a save records which options were active, so a session that used them is
    never presented as original-exact;
  - exact replays and suspend journals refuse sessions that used them, rather
    than replaying them approximately;
  - none of them forks gameplay code per platform.

## Screens that are not 16:9

- Scale pixel art by an integer with nearest-neighbour only, and show more of
  the field in the extra space (the expanded field view), instead of
  stretching or letterboxing by default.

## Continuous integration

- GitHub Actions is manual-only (`workflow_dispatch`) until January 2027,
  because the owner's monthly minutes are spent. Restore the `push` and
  `pull_request` triggers then.
