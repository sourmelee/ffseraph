# Native save game-data identity (proposal)

Status: **proposed, not implemented.** Needs the owner's approval before code.
Written 2026-12-14 for the portability work (audit finding C2).

## Problem

A native save records `gameData`, the replay-data fingerprint of the game-data
folder it was made with (`storyReplayDataFingerprint`, `src/story_save.cpp`).
That value is FNV-1a over the relative path, size and every byte of **every
file** in the folder except preview artwork (`.png`, `sysanm.dat` and the
numbered art `.dat` families). Loading requires an exact match, apart from one
hard-coded Android 1.1.9 / 1.2.0 pair (`nativeSaveGameDataCompatible`).

So the identity changes when anything outside gameplay changes:

- audio is re-encoded or dropped (all `.ogg` files are hashed);
- files are packed into one archive for a console;
- a stray file is added to the folder;
- file names change case on another file system.

Any of these makes every existing save refuse to load. Packaging game data for
consoles is therefore blocked until the identity describes gameplay content
rather than a folder's bytes.

## Proposal

### 1. A second, content-based identity

`gameDataV2` = FNV-1a 64 over a tag `ffseraph.gamedata/2`, then, for each file
in a fixed, sorted list of **gameplay inputs**: the lower-case relative name,
the size and the bytes.

- The list is the set of files the simulation reads (scripts, maps, tables,
  formations, constants, text used for names). It excludes the renderer's and
  audio's inputs.
- The list is generated, not hand-written: a test mode records every file the
  core opens while the retail suite runs, minus files opened only by drawing
  or audio code. The result is committed as `data/gameplay-files.txt` and
  checked by a test, so a new reader cannot silently fall outside it.
- Text (`system_message.msd`) stays in, because saves validate stored names
  against it. See question 1.

### 2. Save format: an optional chunk, no format bump

New saves keep writing today's `gameData` in `META`, and add an **optional**
chunk `GDID` holding `gameDataV2` and the identity version.

- Older FFSeraph builds ignore `GDID` (unknown optional chunks are already
  preserved) and still match on `gameData`.
- Loading compares `GDID` when both sides have it; otherwise it falls back to
  today's comparison, including the 1.1.9 / 1.2.0 pair. Existing saves keep
  loading on the desktop exactly as now.

### 3. Packaged data carries both values

The launcher's device export computes both identities from the extracted
folder and writes them into the package manifest. A console reads them from
the manifest instead of hashing the package, so:

- a desktop save (which carries `gameData` and, once written by a new build,
  `GDID`) loads on the console;
- a console save carries both values and loads back on the desktop.

The engine verifies the manifest's per-file hashes when it opens the package,
so a manifest cannot claim an identity its contents do not have.

## Acceptance tests

1. Every existing `.ffsave` in the save folder loads unchanged.
2. Re-encoded or removed audio, an added stray file, and the same data packed
   into one package all keep `gameDataV2`, and saves load.
3. Changing one byte of any listed gameplay file changes `gameDataV2`, and
   saves are refused with the existing "needs compatible game data" message.
4. A save written with `GDID` loads in the current release (it ignores the
   chunk) and in the new build.
5. Android 1.1.9 and 1.2.0 either share `gameDataV2` (expected, per
   `reports/android-save-compatibility-285.md`) or keep the explicit pair.

## Questions for the owner

1. Should text stay in the identity? Keeping it is safe today; a translation
   or text fix would then need its own compatibility rule.
2. Should a Mobile-artwork profile ever change identity? This proposal says no:
   artwork never does.
3. Is an optional `GDID` chunk acceptable, rather than a format version bump?
