# FFSeraph 0.1.88 — Counter battle flags and actual field return

Validated 2026-10-19; checkpoint finalized 2026-10-20. The user selected continuing the Counter battle route
after the separate 0.1.87 checkpoint. This milestone executes its pending flag
and proves that the same real opening now returns from battle and resumes story
execution through Map 301. No synthetic battle result or destination is used.

## Repository and authority

- Starting HEAD: `017251fd12aa0de9103857f7269b62e01ad44ab2`, clean 0.1.87.
- Ending HEAD: the commit containing this report, titled
  `Complete the Counter battle flag and resume the live field story`.
  Resolve with `git log -1 --format=%H -- reports/battle-byte-flags-0.1.88.md`.
- Gameplay remains FFOracle 0.13.0/`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
- Presentation remains 0.19.0/`c0cc6681b255aace4c8695688b418df374d21897`.
- No new vectors, fixture expectation changes, conformance promotion or original
  ARM execution. FFOracle and FFSmith were not edited. All prior frozen inputs
  remain authoritative; no concurrently changing sibling state was consumed.

The original BSC_GetFlag (decompile line 91118) and BSC_SetFlag (91229), frozen
`docs/formats/battle_scripts.md` and frozen `ffd/battle/bsc_exec.py` agree on the
implemented behavior. The latter was read as the exact git blob:

```text
git -C ../Python show 35d1207868f7ef3b072d0d529b5b08a56b4bdb96:ffd/battle/bsc_exec.py
45697 bytes
SHA-256 7c29f4612b8fb6c976f17c04e435be8a15387cbd088a55f33a5a6b6217a08ecf
```

No local frozen model or FFOracle working file was replaced by that read.

## Native implementation

Bank-5 keys 0x8000..0x8003 bind raw bytes at BC+0x6e0c, +0x6e7b, +0x6e7c and
+0x6e7d. An optional four-byte VM owner distinguishes missing inputs from false.
Native entry/resume snapshots read physical bytes; synchronization uses exact
byte stores and preserves neighbors, actors and the separate +0x7dec result word.

Reads use nonzero truth; every FLAG store canonicalizes to 0/1, including
unknown-mode rewrites. IF_FLAG branches on the old value before an optional
clear. GET requires high nibble 0x8000, while SET tests bit 15 and the low twelve
bits. Aliases with high nibble 9..f and index 0..3 therefore read false but write
the corresponding byte. This original quirk is retained. Global flags work
without a selected actor. Missing owners and unknown indices retain boundaries.

See [BATTLE_BYTE_FLAGS](../docs/BATTLE_BYTE_FLAGS.md) for exact scope. No scheduler
redesign or generic acknowledgment was added. F0 still saves continuation and
requests phase 6; it does not pop the script frame early.

## Live start, battle completion and rebuilt field

The regression starts New Game, preserves the actual formation 150/Sol/enemy 48
provenance and uses only normal menu confirmations. The same automatic miss is
observed at completed frame 4912, RNG 178, HP 40/19 and turns 2/4. Its original
effect releases at 4941, unchanged from 0.1.87.

Starting retained boundary:

```text
4951 / Map 300 / game mode 4 / BSC PC 6895 / opcode 0x07
owner 5 / selected 5 / packet 0705800101
bank 5 / key 0x8001 (signed -32767) / mode 1
```

The same execution now clears BC+0x6e7b, preserving the actual result bit 0x100
already set by packet 6890. Original consumers use this byte for victory fanfare
and party victory motion. F0 at 6900 requests phase 6 and saves continuation 6901.
No combat is rerolled, actor replaced or result forced. Enemy HP is 7 when the
original script ends the encounter; a KO is not fabricated.

| Original operation | Frame executing it | State observed after the tick |
| --- | --- | --- |
| FLAG clear and F0 | 4951 | Completed 4952, byte=0, phase 6, result 0x100 |
| BattleSceneEnd / FieldSceneInit / mode commit | 4971 | Completed 4972, mode 3, Sol HP 40/MP 21, RNG 230 |
| Pending Map 300 reload | 4974 | Completed 4975, request `300,-1,0,0,0,1`, generation 10, zero roots / 33 events |
| Rebuilt event 6 FullHeal | 4975 | Completed 4976, block 5/payload 5146, Sol HP 71/MP 21 |

Battle menus, BSC buffer, model payloads, effect controllers and object manager
owners are actually released. Real field controls/primitives are initialized.
The pending reload rereads map/chip/character resources, creates fresh roots and
discards old battle triggers; no old script resumes across the return. Sol keeps
40 HP through reload; only the original story FullHeal restores 71.

The subsequent story adds Diana and Glaive and loads Map 301 through the actual
request `301,0,0,0,1,0`. Proven destination state:

- Map 301, generation 11, its real blank 2x2 layout and decoded chip owner.
- Party `[0,6,-1,7,-1,-1,-1,-1]`; Sol remains control member 0.
- Player event 125, slot 0, layer 0, cell (0,0), requested direction 1,
  actual character image and animation owners.
- Sol HP 71/MP 21; result 0x100 and RNG consumption 230 remain intact.

Exact ending boundary:

```text
frame 7617 / Map 301 / generation 11
event 1 / block 2 / payload 232 / opcode 0x76 / bytes 76000000
ShowHelpDialog(0,0,false), still unexecuted
```

Retry preserves the frame, battle words, RNG, every persistent member, party
lineup and lifecycle history. The separate established input route also remains
green at its **7977** help boundary, result **0x200**, RNG **144**. These are two
real input-dependent outcomes, not interchangeable fixtures or a whole-game proof.

## Validation

| Check | Result |
| --- | --- |
| Release build | Passed; `build/bsc-byte-compile-final-0.1.88.log` |
| Complete CTest | **89/89 passed**, zero failures, 137.07 seconds; `build/bsc-byte-ctest-0.1.88.log` |
| Native script contracts | Nine total groups, including four added byte-flag groups; complete expected byte images and frame state checked |
| Actual Counter route | Original miss, flag, ending, field handover, pending reload, rebuilt FullHeal, joins and Map 301 help boundary all pass |
| Prior established route | Still passes at 7977 with result 0x200/RNG 144 |
| Existing retail checks | 327 core, 302 field, 62 walking, 792 collision and 553 actor checks; zero failures |
| Frozen hashes | 82 prior input files, five party-manifest entries and six existing ARM/source/helper/exporter/fixture hashes match |
| Desktop capture | `build/bsc-byte-map301-0.1.88.png`, visually inspected at frame 7617/Map 301 |
| Whitespace | `git diff --check` passed |

The desktop capture is black at the real blank transition map, with the retained
help opcode identified in its footer; help presentation is still unfinished.
Final CTest details and both live traces are preserved in
`build/bsc-byte-ctest-detail-0.1.88.log`. An overlapping local build attempt caused
temporary compiler/linker file locks; the duplicate was stopped and a single
Release build completed before this final validation. No source workaround or
test exemption was introduced.

The existing native script target now runs **nine groups**, including four added
groups. Its output proves 960 full-image FLAG cases, 384 IF_FLAG branches, four
wait/resume refreshes, 18 isolated owner/key guards, six native retained-key cases
and the isolated actual retail tail. The live regression separately proves real
reachability. These are source-derived checks, not newly passing FFOracle vectors.

Inventories remain native **2635/0/1402**, field **1033/0/3172** across 18 lossless
transports, 350 separately reported effects, presentation **200/0/400**. All 150
whole-action records and the full field_op family remain pending. Overlapping
test groups, comparisons and vector inventories are not combined into a unique
count or full-game percentage.

## Reproduction and hashes

From FFSeraph with the configured Release environment:

```powershell
& ./build/player-compile.ps1
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_battle_script_runtime_tests.exe ../Android/proper_obb
./build/Release/seraph_battle_miss_story_tests.exe ../Android/proper_obb
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
python -B tools/verify_field_return_inputs.py
git diff --check
```

Input schedule: opening confirmations at
533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200; battle confirmations
4488,4510,4686,4708,4862,4884; post-return confirmations every 120 frames from
5040 onward. No HP/RNG/script/scene injection. The desktop capture uses that same
schedule through 7560 and requests 7800 ticks, retaining the 7617 boundary.

Unchanged authorities are [field-return-fixtures.json](field-return-fixtures.json),
[party-join-intake.json](party-join-intake.json), and
[field-disabled-layer-arm.json](field-disabled-layer-arm.json).
Current artifact and input-manifest hashes are in
[battle-byte-flags-0.1.88-hashes.json](battle-byte-flags-0.1.88-hashes.json).

| Fixture/input | SHA-256 |
| --- | --- |
| Existing 82-input manifest | `4bf18b0cc0b371dbc1dc585457e3d1f5f2cc932416875bb03d6bb4191cc41b75` |
| Frozen party JSON | `654099e329a986cc07e43075f668a57c1833d3decc36934df5928e258c48c812` |
| Party FOV | `319455e6fc9d46fa98f08e9c6d4bb903fb679af5cf17679bafd0a4a660ede8f3` |
| Disabled-layer ARM fixture | `d04e6da9c7570e8ccdd6095f8c26e374d348621eb56897626e41e3afc653b05b` |
| Original binary | `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e` |

## Files and next task

Runtime changes are limited to `src/seraph.h`, `src/battle_script.cpp` and
`src/battle_script_runtime.cpp`. Existing script and Counter story tests are
extended. CMake/main/preview receive the version bump. Current handoff, progress,
changelog, conformance, roadmap, README, narration, battle-return and script-runtime
notes are updated; byte-flag scope, report, hashes and Desktop commit text are added.

Next: implement real ShowHelpDialog ownership/presentation/completion under the
existing field-runtime contract, including mode 0x30004 and wait kind 0x14, then
continue the retained live Map 301 root. This is ordinary implementation, not an
Opus semantic blocker. Repeat battle rearming, general results/progression, all
other input-dependent ending branches, audio and broader play remain unfinished.
The separately explored no-Attack timing variant still retains the known effect
texture-binding finalization boundary recorded in 0.1.87; this milestone does
not claim every ending path is implemented.
