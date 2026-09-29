# Character-image teardown — 2026-09-29

Started from the user's clean commit9584468 (`Map Initialization`), with the
local origin/main reference also at9584468. No new commits or pushes were made.
FFOracle source, fixtures and expected outputs were not modified.

Added a shared character-image cleanup path to FieldResources and FieldActors.
It invalidates character image ownership and texture slots44–107, clears actor
image bindings/flag0x8000, and preserves other actor state, map-chip caches and
other palette owners. This is one InitInit phase; the opening remains at832
before complete scene teardown. No map101 entry or new visual progress is claimed.

## Validation

`./build.ps1 -Retail`: Release and **16/16 CTest targets pass**, with **10,488
unique passing checks, zero failures**. Retail totals include CTest subsets.
The previous10,469 checks remain passing. The new suite adds16 original ARM
cases and3 ownership checks; retail field remains302 checks, including frame832.

Each ARM case contains all64 full50-word actor records and the64 ordered palette
disposal IDs. Image-table keys and inactive metadata are separately checked during
export. Surrounding lifecycle helpers and DisposeImage are explicit no-op seams;
only the inline character-image slice is claimed. GetBuffToWord executes natively,
NULL accesses and unexpected stub calls fail export. See
`../docs/FIELD_MAP_IMAGES.md` and `field-map-images-arm.json` for exact scope.

- Binary SHA256: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
- Fixture SHA256: `0065be23db7bb7349dc77043d0b5b46a4f3a3a78aac68f78b52639caf340b079`
- Logs: `map-images-build.txt`, `map-images-conformance.txt`
- Tested import: `map-images-oracle-manifest.json`

Local checks cover shared ownership, repeated disposal, fresh decoding after
disposal, fully occupied registries, unused/stale textures and preservation of
chip pixels, chip cache keys and neighboring timed palettes. No snapshot was
needed because this phase is not yet called by the live preview.

## Upstream observation

FFOracle is nowe8192c6 (`GUI overhaul`), package0.11.1, with concurrent dirty work.
The lossless six-file import reports **2,137 passing /0 failing /1,856 pending**.
The job fixture appended30 AddExp and30 LevelUp cases:480→540. Its original480
records remain equal to HEAD, and the tested hash is
`bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f`.
All other imported hashes match the0.1.34 manifest, including the150-action hash
`f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228`.
All six tested hashes matched live bytes at the final comparison; later upstream
edits remain possible. All150 whole actions are still pending, and separate
AI/fusion/win files are outside this inventory. No battle actions were implemented.

Next: ReleaseProcess event/animation ownership and the remaining InitInit phases,
then bank reset and destination LoadMap actor/control initialization. Reuse the
new image cleanup and0.1.34 bank reset at their original lifecycle positions.
