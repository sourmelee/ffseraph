# Launcher hotfix audit

Reviewed `origin/archive/launcher/hotfix` at
`2649c09fe353619992a6d300c9f39b2c919974ef`. Its 52 commits diverged
from `main` at `f637bebbc937416f764b82b7552fc1f7d0afe09c` (0.1.257),
before desktop pacing and field dash in `6291ecf`. The hotfix's 0.1.258
package label referred to the launcher channel. Its C++ engine is 0.1.257.

| Area | Verified behavior and gaps |
| --- | --- |
| Launcher and import | The Tk launcher offers Play, import, optional approved recipes, controller navigation and update prompts. The copied branch passed all six Python unit tests and the six checks in its source-level FFOracle/Pillow self-test at Oracle `00e5599a3ff7c848d612da490dcda090ee80f514`. The import stages output, resolves canonical chapter slots and selects an optional Mobile JAR by its expected assets. Android readiness checks differ between startup, Play and import. The selected OBB is inferred from list order, and later conversions can reconstruct the source selection differently. A temporary two-version Chapter 3 test reproduced a failed archive-only retry after a successful replacement. The overlay filter checks the PNG signature and an existing filename. Full decode and geometry should be validated at import time. |
| Live art switching | F1 refreshes field, battle, effects, HUD and save-list artwork through PNG selection and cache refresh paths. GitHub passed the tiny-image native test for a color change, texture slot stability and Android fallback. The F1 frontend assertion can pass without changing the profile when `sp_data` is absent. A process-global switch and separate resource commits make failures harder to isolate. The initial overlay load can omit Android logical size metadata, while refresh looks up the last loaded filename instead of the originally requested key. |
| Controls | The branch exposes F1–F12 bindings and controller chords in a scrollable list. Its native configuration test passed on GitHub. Both branches call their positional settings format `FFSERAPH_CONTROLS_2`, with 25 rows in the archive and 15 in main. A direct merge or file reuse can lose settings, including Dash. The branch suppresses constituent edges when a completed chord is held. The first button can still emit a standalone press before the second arrives. |
| Packaging | Windows packages a renamed game, frozen launcher and GitHub CLI. Older CMD entry points use a temporary binary alias. Linux has separate native core artifacts and a playable Wine package. Windows and Linux frozen converter checks passed in build `35148ac`. The preview publishing job then failed, making the overall build fail. The stable hotfix gate requires overall success and failed at its verification step. GitHub had only Launcher Preview 1 listed when checked on November 28, 2026. [Build run](https://github.com/sourmelee/ffseraph/actions/runs/45346197029) · [Hotfix run](https://github.com/sourmelee/ffseraph/actions/runs/45346530340) |
| Updates | Browser sign-in and an explicit install prompt are useful. The updater checks the ZIP and an allowlist and attempts rollback on ordinary exceptions. It stages on the system temporary drive and installs with a rename. A harmless probe reproduced Windows error 17 between this machine's C: and D: drives. Release, platform and manifest fields are not verified on the client. Interrupted installation, an open game and end-to-end self-replacement remain unverified. |

## Retail importer reproduction

The archived source extracted 2,533 Android files and selected 874 recipes
from copies of the OBB, six Mobile scratchpads and the original JAR. It wrote
1,049 PNGs. The Android directory fingerprint matched before and after
conversion. It reported 119 character errors because relative catalog specs
were resolved under the launcher working directory or FFOracle's built-in
sprite mappings. The referenced files exist under the catalog's `data`
directory. Running `fldchr1_0_1` and `fldchr61_0` through the same converter
with catalog-relative resolution turned both failures into PNG output. The
complete catalog still needs that repair and a clean rerun. The import also
rejected the generated `sysanm.dat`. Paired HUD PNGs need an explicit
compatibility check against Android's retained animation geometry.

## Integration order

1. **Ship the importer and launch profiles first.** Keep the existing launch
   entry points and data paths available during migration. Package the current
   main executable with a small GUI over a callable FFOracle import command.
   Bind the Android base to a selected OBB fingerprint, make chapter and
   JAR selection explicit, resolve mapping paths from the catalog directory,
   and generate a manifest with
   recipe IDs, filenames, dimensions and hashes. Validate decoded images,
   publish a complete profile atomically, and show partial results with
   clear retry choices. Keep Android, existing direct Mobile, and Android
   with Mobile artwork distinct launch choices. Verify a clean install and
   incremental reimport using copies of real inputs.
2. **Add live graphics profiles.** Use a session-scoped resolver keyed by
   original image ID and variant. Take geometry and palette metadata from
   the Android source and stage all affected pixels and caches before
   switching together. Require Android → Mobile → Android pixel changes in
   field, battle, effects and the save list. A malformed replacement must
   leave all owners and the gameplay fingerprint intact.
3. **Merge shortcuts and chords around named actions.** Read the old
   14-row file and both variants of version 2. Write a new named format and
   preserve Dash and its contextual left bumper. Exercise staggered presses,
   release, overlapping chords, rebinding conflicts, and the real frontend.
4. **Unify packaging, then add updating.** Keep one build path and identify
   the actual engine commit in each package. Pin the packaging dependencies.
   Verify exact artifact provenance
   and packaged converter checks before publishing. Keep native Linux core
   and Wine playability labeled separately. Before enabling installation,
   verify a trusted build manifest, stage next to the install, keep the prior
   version available for rollback, and test running-game locks and interrupted
   updates with dummy installs. Release notes and tags should identify both
   launcher and engine versions.
