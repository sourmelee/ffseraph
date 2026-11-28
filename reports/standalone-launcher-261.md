# Standalone Windows launcher

The “FFSeraph Launcher Proposal” chat and its
[prototype pull request](https://github.com/sourmelee/ffseraph/pull/8)
describe a standalone launcher that discovers an OBB and Mobile scratchpads
instead of assigning files to chapters by hand. The
[refinement roadmap](https://github.com/sourmelee/ffseraph/issues/9)
separates converter packaging, live overlays and updater work.

The Windows package opens through `FFSeraphLauncher.exe`. It invokes the
independently packaged `FFOracleConverter.exe` and launches
`FFSeraphGame.exe`. The launcher scans its own directory and `raw_data`.
One optional folder picker handles different source locations. It normalizes
chapter filenames, remembers previous sources and reports ambiguous matches.
The selected startup profile only uses validated replacements. The
converter recipe metadata is packaged from FFOracle
`00e5599a3ff7c848d612da490dcda090ee80f514`.

The optional JAR supplied `icon_all.bmp` and `btl_system.bmp` for the
Mobile battle HUD. Those conversions require animation layout data that the
startup profile keeps from Android. The launcher needs only the OBB and SPs.

The bundled GUI smoke test found six scratchpads beside the launcher even
when started from another directory. The frozen converter imported 1,040
PNG replacements from copied retail inputs without a JAR. A repeat reused
the active profile. The packaged launcher started the game with both
Android and Mobile artwork. Seven source tests cover alternate chapter spellings,
duplicate entries, missing donors and import recovery. The archived
checkpoint suite passed on the established asset set. Live artwork
replacement and update publication remain separate milestones.
