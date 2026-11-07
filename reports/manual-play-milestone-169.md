# FFSeraph 0.1.169 — manual play and captured stops

## Preview controls and diagnostics

Opening Preview and Opening Preview - Mobile automatically write
`build/Release/reports/automatic-stops/stop-history.log` when a stop
bundle commits. Each line gives the time, sequence, build, frame, map,
generation, asset fingerprint, stop type, bundle slot and reason. The
background writer keeps the most recent 64 KiB of complete lines across
restarts. The sequence identifies which retained bundle belongs to a
line when numbered slots rotate.

In the desktop party menu, Up and Down move between rows and Left and
Right move between columns. The Job screen uses its four-column grid,
including the closest available cell of a partial final row. The
desktop direction marker travels with the replay input, so historical
sequential-menu inputs keep their original meaning. A retail preview
opened at Item and moved Down to Equipment and Right to Status. The
Job regression drives the cursor through all five rows of a 19-cell
list and checks the lower and right boundaries.

## Captured stops

| Report | Verified result |
| --- | --- |
| Lux armor and weapon shops, map 503 | Both original inputs reproduce the shared shop opcode `0x4f` at events 2 and 3. The two entries persist together in the isolated `build/manual-play-169/manual-log/stop-history.log` after separate launches. The in-game shop owner is an implementation gap. |
| Lux house, map 508, frame 18185 | Animation sprite 0 in texture slot 44 asks for 64 × 64 pixels from the 32 × 64 Mobile texture `fldchr90_0`. The animation renderer samples the edge as the original texture does with `GL_CLAMP_TO_EDGE`. The exact captured frame renders and normal input reaches frame 18230. The mismatched Mobile artwork leaves a visible stretched edge on the bed. |
| Formation 28 on map 702, frame 39739 | The original `StrGetRegularName` provider reads `blv` as a signed value from battle script variable bank 3. The victory screen displays Diana's level-up at frame 39740. Ordinary confirmation returns control at (18, 8), frame 39795, generation 35. The recovered replay pair is in `build/manual-play-169/battle-return`. |

The original manual bundles were copied into ignored build evidence
before replay. The formation 28 replay verifies the archived failed
fingerprint, rejects tampering and retries the last input from the
successful prefix.

The 4,580-context battle census matches 0.1.167's magic, command and
BSC rows. The historic ailment effect probe is byte-for-byte at its
frozen hash. The 15 weapon status effects run through a separate mode
of the census probe. All seven focused Release checks passed, including
checkpoint recovery, the Job grid and automatic log rotation.
