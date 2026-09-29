# Map-select bank reset — 2026-09-29

Preserved the complete dirty FFSeraph79e749c checkout. No commits or FFOracle
edits. Implemented `FieldBanks::resetForMapSelect()` as a verified prerequisite
for destination-map initialization. It is deliberately not invoked before the
unimplemented InitInit/ReleaseProcess ownership phase.

## Result

Original InitFlagAndVariableOfSelect clears flag2's96 bits, variable3's24 words
and only variable2 indices0–31. It preserves the six persistent pages and their
work-index aliases, global banks, page selectors and special metadata. The
original's six repeated passes target unpaged banks; native code clears them once.
See `../docs/FIELD_MAP_SELECT.md` for the precise lifecycle position and evidence.

This does not advance the opening. The established route still executes the
map101 request at831 and stops at832 before InitInit. No new map, actor/control
ownership, audio playback or battle actions are claimed. Existing Opus effect
contracts remain unchanged and were not researched again.

## Validation

`./build.ps1 -Retail`: Release and **15/15 CTest targets pass**, with **10,469
unique passing checks, zero failures**. Retail counts include CTest subsets.
The previous10,396 checks remain passing; the new suite adds72 original ARM
records and1 local metadata-preservation check. Retail field remains302 checks,
including the frame832 boundary.

Every ARM case snapshots922 bank/metadata words and the global flag word. Cases
cover all six base pages, twelve page inputs and zero/all-one/random initial
storage. All four substantive helpers run natively; no stubbed helpers are allowed.
The NULL guard is enabled. The exporter checks preservation of all field memory
outside the snapshot and all GameClass memory. These are72 replay cases, not a
separate passing-test count for every word comparison.

- Binary SHA256: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
- Fixture SHA256: `09fa63c12e77cde47bdcc49b46740ce30a57c7e3b1a0cc5dc9056d9909a144d1`
- Export details: `field-map-select-arm.json`
- Build log: `map-select-build.txt`
- CTest log: `map-select-conformance.txt`
- Imported-source manifest: `map-select-oracle-manifest.json`

No new visual snapshot is needed for this isolated bank operation: the preview
does not call it yet, and the existing retail route/boundary checks still pass.

## FFOracle observation

Read-only inspection again found2d4155d/package0.11.1 with concurrent dirty work.
The tested six-file import reports2,137 passing /0 failing /1,796 pending. All150
action cases remain pending. Its tested action SHA256 is now
`f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228`, the revision
observed after0.1.33 validation. All six tested hashes matched live source bytes
at the final comparison; later sibling edits are possible. This is lossless intake,
not native validation of action outcomes or a new FFOracle Python-suite claim.

AI, fusion and the newly observed win-action fixture files remain outside the
six-file intake. Original intake and0.1.33 reports are preserved. No upstream
input, expected output, source or fixture was modified or regenerated here.

Next: implement InitInit/ReleaseProcess scene ownership, then reuse this reset
at ModeInit0x10000 before LoadMap initializes destination actors and control state.
