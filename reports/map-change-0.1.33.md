# Map-request handoff — 2026-09-29

Preserved all dirty FFSeraph work on79e749c. No commits or FFOracle edits.
Implemented the request/frame-handoff phase of opcode0x41 in an initialized field
host. Destination-map teardown/loading remains an explicit boundary. Existing
Opus effect contracts are reused; battle actions remain unimplemented.

## Validation

`./build.ps1 -Retail`: Release and14/14 CTest targets pass. There are **10,396
unique passing checks, zero failures**; retail counts include their CTest subsets.

| Suite | Unique checks |
|---|---:|
| Core |327|
| Field |302|
| Walking |62|
| Collision |792|
| Actors |553|
| Motor |581|
| Camera |788|
| Controller |3226|
| Key wait |580|
| BGM |420|
| Map request |261|
| BSC |2137|
| Effects |356|
| Windows presentation |11|

Map-request coverage is256 original ARM records plus5 local boundary checks.
Original binary SHA256:
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Fixture SHA256:
`b5305e04b468f18839be748dc719764593320fc52907d99687f4f7099f925647`.
See `field-map-change-arm.json` for prescribed services and exclusions.
Logs: `map-change-build.txt` and `map-change-conformance.txt`.

An initial retail check incorrectly retried an unserved mid-pass boundary as
another event pass and observed restarted music. The final test branches at800,
copies effect state independently, and installs the transition owner before831.
It verifies the uninterrupted supported route while retaining the separate
missing-owner test. No production expectations or upstream fixtures were adjusted.

## Executed route and next boundary

Inputs533/700/800 retain the original narration/logo/Prologue route. At831,
common0x104/block35/payload2362 executes the resolved map request101,0,1,1,0;
reload is0. Next mode becomes0x10000 while current remains0x20100, the source PC
advances, and event dispatch ends. The old frame tail frees the removed title's
controller. Active/controller/object/animation pools are empty, four texture
references remain, and map music remains0.

Frame832 refuses before UpdateMode/InitInit with the retained destination. The
snapshot `build/diagnostics/opening-map-init.png` was inspected: title removed,
blue inspection backdrop, status tick832. This is not map101 rendering or complete
scene teardown. Map/fade composition, live keyboard and audio remain unverified.

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --key-tick 700 --key-tick 800 --tick 2000 --snapshot build/diagnostics/opening-map-init.png
```

Next: InitInit/ReleaseProcess, select-bank reset, LoadMap and destination actor/
control/resource ownership. Map101 contains8 character events. Preserve the
requested direction0 rather than its header default1. See `../docs/FIELD_MAP_CHANGE.md`.

## Concurrent FFOracle changes

Read-only verification found FFOracle at2d4155d, package0.11.1, with concurrent
dirty work. This report makes no new claim about its full Python test suite.
The six-file importer automatically consumed the current sibling fixture bytes.
Native BSC remains **2,137 passing /0 failing**; the tested pending inventory is **1,796**.
The original1,740 intake result and its saved reports remain historical evidence.

Compared with FFOracle HEAD, battle cases grew794→850 by appending56 records:
automode16, shake12, scrfx16, bgexec12. The original794 cases and24 equipment/18
loader records are equal. Battle fixture SHA256 is now
`5db768d88065d1619ef3e25dfb208352d0bfcb00ca655b31ca6c5f3e946866cc`.

The tested150-action fixture still has150 records, but its inputs and expected results
have changed upstream; this is not just metadata. Its tested SHA256 is
`05bd7a218b122d546e459534763ee5dd8991bf4ae56a4c73f3809ad5094072ae`,
versus the historical `8734c87db143359d8370a119efe51d43ea03dd6c5e9029ffd7a2aecc4113536c`.
The upstream changelog describes re-exported song/dance side-table coverage.
FFSeraph copied these bytes losslessly; all150 remain pending, with no native
action-correctness claim. No upstream expectations were edited or regenerated here.
Tested manifest: `map-change-oracle-manifest.json`. AI/fusion action fixture
files remain outside this six-file intake. Both effect fixtures are unchanged.

After validation, the live action fixture changed again: the final read observed
SHA256 `f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228`,
still150 records. That later revision was not rebuilt/replayed here. The saved
manifest and conformance log identify the exact tested import; future builds may
consume newer sibling bytes. No release freeze or latest-upstream parity is claimed.
