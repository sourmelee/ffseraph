# FFSeraph 0.1.89 — Help completion and real Map 1 continuation

Validated 2026-10-20. The user selected Help dialog ownership, presentation and
completion after reviewing newer committed FFOracle work. Both actual New Game
routes now complete that dialog, resume their retained Map 301 event and enter
Map 1. No destination scene, input-independent outcome or script is fabricated.

## Repository and authority

- Starting HEAD: `247ca77dce04ac861f31cc62fedcef8bcb4cbdf4`, clean 0.1.88.
- Ending HEAD: the commit containing this report, titled
  `Complete the Help dialog and continue the live story into Map 1`.
  Resolve with `git log -1 --format=%H -- reports/help-dialog-0.1.89.md`.
- Gameplay: FFOracle 0.13.0/`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
- Presentation: FFOracle 0.19.0/`c0cc6681b255aace4c8695688b418df374d21897`.
- No newer FFOracle model/fixture intake, expected-output edits or vector promotion.
  FFOracle and FFSmith were not modified. Every implementation input comes from
  existing frozen evidence or pinned original source/data.

The earlier read-only review audited clean committed FFOracle 0.24.0 at
`0c754f46d98befe8b51175f5d74db1a4ecf6f86c`: existing event/battle/handover and
adopted presentation contracts were unchanged. Newer battle menus, map chips,
texture loading and field menus were implementation opportunities. The menu
intake at `b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` closes the Memorandom
research discrepancy; it is deliberately not part of this chosen milestone.
A final metadata-only status check observed FFOracle advancing to
`bc4641b3cc2db672f8fc17e2819f32a6bd45e6dd`. That newer committed work was not
read or adopted. No moving sibling working files were consumed by this work.

[Input manifest](help-dialog-fixtures.json) pins prior manifests, helper, binary,
decompile, new exporter/fixture, frozen dialog transport and retail Help/layout
inputs. All 82 prior frozen files, all five party-manifest entries and the new
helper/source/exporter/fixture hashes verify. The old expected outputs remain
byte-identical.

## Native implementation and scope

See [FIELD_HELP](../docs/FIELD_HELP.md). The catalog reads the original localized
Help message section and column ranges, trims only trailing empties and retains
interior blanks plus the final sentinel. How to Play has 31 body/sentinel lines.
The real packet `76000000` requests column 0/page 0/direct dialog.

Native dispatch retains ownership before committing its PC, calls the real Help
state setter and requests mode 0x30004/wait 0x14. Generic completion refuses it.
The existing pause-mode table selects menu kind 11 after the original lead-in.
MenuFunc timing, column/page transitions, original key masks, sound and soft
reservations execute under owned menu state. Field events/actors/counters,
persistent members, party and RNG freeze during active Help. Only the existing
menu-end trigger releases the waiting root and refreshes the real control member.

The desktop preview draws actual Help text with original viewport, line spacing
and scissor geometry, plus PC font/panels, keyboard/wheel scroll and a logical
page indicator. DrawHelpPage reads contiguous page-0 lines at its scroll offset;
logical page changes do not replace that body. Android widget allocation,
background/font parity, touch inertia, privacy-link launch and config-parent
return are not claimed. Missing owners or unsupported providers retain explicit
boundaries. The live route requires none of those unsupported paths.

## Live requests, completion and next boundary

All earlier opening, combat, automatic Counter miss, byte-flag, ending, handover,
reload, FullHeal, party-join and disabled-plane motor assertions remain in the
two extended regressions. Input schedules are unchanged; ordinary confirmations
now also drive the implemented Help menu.

| Checkpoint | Counter route | Established route |
| --- | --- | --- |
| Real Help packet operation | 7617 | 7977 |
| Help menu open, completed frame | 7627 | 7987 |
| Confirm moves logical page 0 to 1 | 7680 | 8040 |
| Last-page confirm starts closing | 7800 | 8160 |
| Help close completes | 7806 | 8166 |
| Original event 1/block 3/payload 237 resumes, completed frame | 7808 | 8168 |
| Next retained map-zoom instruction | **7852** | **8212** |
| Battle result / RNG used | 0x100 / 230 | 0x200 / 144 |

The actual retained event requests and enters Map 1 with load words
`1,0,66,84,1,0`. Generation 12 owns the real map/chips, event roots, player image
and animation. Sol remains control member 0, event 125/layer 0/cell (66,84),
direction 1. Party `[0,6,-1,7,-1,-1,-1,-1]` and Sol HP 71/MP 21 survive.

Exact new unsupported boundary on both routes:

```text
Map 1 / generation 12 / common event 261 / block 18 / payload 2646
opcode 0x72 / packet 7240000000
SetMapZoom(3072,0), wait flag 0, still unexecuted
Counter frame 7852; established frame 8212
```

The exact retail common-map packet is asserted independently. Retry preserves
frame, battle words, every persistent member, party, RNG and completed lifecycle.
No later opcode is skipped. The next ordinary candidate is native zoom/tween/
drawing under the existing field screen contract, after the user's next choice.

## Validation

| Check | Result |
| --- | --- |
| Release build | Passed; `build/help-compile-final-0.1.89.log` |
| Complete CTest | **90/90 passed**, zero failures, 144.18 seconds; `build/help-ctest-0.1.89.log` |
| Final Help and both story targets after exact-packet assertions | **3/3 passed**, zero failures, 10.24 seconds; `build/help-final-focused-0.1.89.log` |
| New original ARM comparisons | **512 passed**, SetHelpDialog 64 / HelpFunc 256 / MenuFunc 192; zero NULL accesses |
| Native catalog/ownership/scroll/wait/guard group | Passed |
| Existing frozen Help operand projections | **13 passed**, expected outputs unchanged; whole family pending |
| Earlier retail suites | 327 core / 302 field / 62 walking / 792 collision / 553 actor checks pass within CTest |
| Frozen inputs | 82 prior files, five party entries and new helper/source/exporter/fixture hashes verified |
| Desktop Help capture | `build/help-open-0.1.89.png`, inspected at 7660/Map 301, original text visible |
| Desktop story continuation | `build/help-map1-0.1.89.png`, inspected at 7852/Map 1, real player/map visible |
| Whitespace | `git diff --check` passed |

The new ARM comparison is separate source-derived evidence. It compares exact
Help scalar state, timer/frame overflow, return, sound, soft reservations and
widget-reset counts. Original native helper calls are listed in
[field-help-arm.json](field-help-arm.json). ResetWidget is a recorded PC widget
seam; MoveWidget supplies untouched input; printf is diagnostic. This does not
verify full Android MenuInit/allocation/rendering or complete help-data loading
under ARM. Native retail catalog tests verify the implemented source-derived
parser. Thirteen dialog projections do not claim full frame/scratch/hook replay.

Inventories remain native **2635/0/1402**, field **1033/0/3172** across 18 lossless
transports, 350 separate effects, presentation **200/0/400**. All 150 whole-action
records and the full field_dialog family remain pending. These overlapping
inventories and local evidence are not summed into a unique assertion total or
full-game completion percentage.

## Reproduction and hashes

From FFSeraph with the configured Release/Windows SDK environment:

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_help_tests.exe tests/fixtures/field_help_arm.txt build/event-oracle/field_dialog_vectors.fov ../Android/proper_obb
./build/Release/seraph_battle_miss_story_tests.exe ../Android/proper_obb
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
git diff --check
```

The exporter uses only `build/disabled-layer-arm-source/arm_harness.py` at its
recorded 0.13.0 hash and local `build/arm-oracle-deps`, never sibling Python
imports. Run `tools/export_field_help_arm.py` with a Python that can load those
bundled dependencies to reproduce the 512-record fixture. Fixture SHA-256:
`f479065c7f448b4bd0d6d7d83fef536f1f55599677b0733653a54c6d3072edc6`.
Original binary SHA-256:
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

Counter opening confirms: 533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200;
battle confirms 4488,4510,4686,4708,4862,4884; post-return confirmations every
120 ticks from 5040 onward. Established opening uses the same opening confirms,
then 4500/4504 cancel/4508/4512 and post-return confirmations at multiples of 120
after 5306. No HP/RNG/script injection. Help capture uses the Counter schedule
through 7560 and requests 7660 ticks; Map 1 capture includes 7680/7800 and
requests 8000 ticks, stopping at the actual 7852 boundary.

[Artifact hashes](help-dialog-0.1.89-hashes.json),
[immutable input hashes](help-dialog-fixtures.json),
[GitHub Desktop description](commit-0.1.89.txt).
