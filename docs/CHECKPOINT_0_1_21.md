# FFSeraph 0.1.21 checkpoint — 2026-09-27

Built on8ef5b91, the independently committed0.1.20 palette work. This checkpoint
adds native opening resource initialization and fade execution. It is not a
playable prototype or a claim that the original game has been run for comparison.

## Delivered

- Native ICP/INP/PNG image loading and exact opening ICP/Toolkit PNG comparisons.
- Original character pair ownership, chip lifecycle and fresh script-only map
  bootstrap from scenario/character/map assets. No actor image is hardcoded.
- Actual palette wait release, fade controller and next-pass completion triggers.
- Map metadata references, control-motion activity, effect configuration and
  known-empty script button handling required by original shared events.
- Original map0 opening through common0x105/110/118 to narration53 at frame52,
  event1/block3/payload331. The pending25-byte command remains unacknowledged.
- Source contracts in FIELD_RESOURCES.md; reproducible ARM mask7 and encounter
  table evidence in reports/field-binary-audit.json.

## Verification

`./build.ps1 -Retail` succeeds with all three CTest targets passing:

| Suite | Synthetic | Retail/packet | Total |
| --- | ---: | ---: | ---: |
| Core reconstruction | 262 | 63 | 325 |
| Field reconstruction | 181 | 25 | 206 |
| Reconstruction combined | 443 | 88 | 531 |

Separately,2,137 unchanged FFOracle BSC fixture cases pass: **2,668 passing
checks/cases combined**. Another1,590 imported cases remain unimplemented and
are not counted as passes. This continuation adds57 synthetic and11 retail
checks. All five upstream fixture hashes remain unchanged; Python and Engine
were not edited by this work. Original executable behavior has not been compared
at runtime; tests verify recovered source contracts and independent asset pixels.

Both commands below return the expected exit2 at narration53:

```powershell
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start ../Android/raw_obb
```

Data files stay in proper_obb; the optional argument only changes image input.
No copying or conversion is required. Reports: build-and-tests.txt,
field-start-trace.txt, field-start-trace-raw.txt, field-binary-audit.json.

## Next work

Implement original ScriptSentence/GetMessageData, font layout and narration
timing; connect native field presentation. Then continue actual common events
and map transitions toward the first encounter, including resource cleanup,
NPCs, movement/collision/camera and party changes when encountered. Keep pending
services explicit. Initial member0 supplies image13 here; that does not establish
the party at formation150 or complete player battle actors.

Field rendering, audible playback, interactive movement, battle command UI and
an integrated playable battle are still absent. The existing native battle
preview is preserved. No revised calendar delivery promise follows from this
checkpoint; the historical timetable remains provisional.
