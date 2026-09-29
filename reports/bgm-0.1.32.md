# Music-service continuation — 2026-09-29

Preserved the entire dirty FFSeraph79e749c checkout. No commits or FFOracle edits.
The existing effect contracts remain in use; no duplicate Opus research.

Implemented original0x34 BGM fade scheduling with optional wait11, plus0x37's
logical stop reservation/map music update. Explicit initialized sound state is
required for fade requests. The preview supplies it but has no audio backend;
sound reservations and fade clocks are not consumed/advanced. No audible result
or full SoundCtrlClass::Update integration is claimed.

## Validation

`./build.ps1 -Retail`: Release and13/13 CTest targets pass. Retail field suite299
checks; new BGM suite420. Other suite totals are unchanged from0.1.31, yielding
**10,132 unique passing checks, zero failures**. Retail totals include CTest
subsets. Logs: `bgm-build.txt` and `bgm-conformance.txt`.

The original ARM fixture has416 records:256 BGMFadeSet packets through MoveScript,
64 stop/ReserveBGM packets and96 wait11 polls through MoveWait/UpdateWait.
Seed20260929. All substantive helpers execute natively; the NULL guard rejects
low-address accesses. Only queue-overflow logging may be stubbed. Four local
boundary checks are separate from these records. See `field-bgm-arm.json`.

- Original binary SHA256: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
- BGM fixture SHA256: `f487119b19d05b5faec78576606ff6f30f02c20d5cc83162dba39b7a84d739f5`

Battle conformance remains2,137 passing /0 failing /1,740 pending, including all
150 whole-action records. The separate concurrent upstream AI-action fixture
remains outside this imported inventory. Existing effect expectations unchanged.

## Executed retail route

Inputs533/700/800 retain the previous narration/logo/Prologue route. At800 the
pending opcode0x34 schedules fade mode0/duration24/elapsed0 without a field wait;
the root immediately starts visual fade30. At831 it executes stop BGM, updates
map music to0, removes the title actors/objects, writes the original work variables
and calls common event0x104. The next retained request is **frame831/event260
(0x104)/block35/payload2362/opcode0x41**, operands **101,0,1,1,0**.
The test retries the request and verifies the same operands/continuation.

The root has not changed maps. This is a mid-pass service stop: the removed
title's effect controller still awaits its next manager tick, and the four
texture references are retained. A stopped preview can therefore retain the
previous title image. Do not count that as a completed scene teardown or new map.

Snapshot `build/diagnostics/opening-map-request.png` was inspected. The console
now records the pending service's opcode, event, block, payload and operands.
Map/fade composition and live keyboard/audio behavior remain unverified.

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --key-tick 700 --key-tick 800 --tick 2000 --snapshot build/diagnostics/opening-map-request.png
```

Next: recover and implement the map-change ownership/initialization contract
for the retained map101 request, then follow the unchanged opening script.
Generic service acknowledgement must not advance a root that needs replacement.
