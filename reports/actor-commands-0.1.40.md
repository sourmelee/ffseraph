# Live actor command ownership — 2026-10-01

Starting HEAD: `6d6e9493b99fcb041d3e30d09252f87cff72559c`, clean0.1.39 checkpoint.
The resulting checkpoint commit is reported in the conversation. No FFOracle or
FFSmith writes, battle implementation or changed expected outputs.

## Actual opening

Start: frame833, Map101, event10/block6/payload3464/opcode0x68, packet
`680804000e0000000000000000000000000000`.

End: **frame833, Map101, event10/block7/payload3484/opcode0x69**, packet `69`.
The same runtime entered Map101 from Map0's pending request at832. It now creates
actor8's real queue and first action; no synthetic destination scene is used.

Actor8/slot7: state4, owner10, frequency4, index1/count14, action2, duration14,
elapsed0, direction/facing0, tile12,34, pixels400,1104. The32-word queue contains
14 zero commands followed by18 cleared words. Its animation parent0, sequence0,
image0 ownership and camera selection remain attached. Player125/member0 stays
the control actor at1,1/direction0. Actor6 remains hidden at z64 with image77/
parent11/sequence4. All9 actors,37 events,65 shadows, far parent2, resource images
and shared scene/registries survive. Fade60 is scheduled but no destination
frame tail runs. Retrying the boundary preserves actor/queue state.

## Implementation and evidence

[Actor command contract](../docs/FIELD_ACTOR_COMMANDS.md) lists exact source
functions, order, supported command scope and retained boundaries. The native
[ARM report](actor-commands-arm.json) records128 original MoveScript0x68 runs
plus0–3 MoveCharaEvent ticks, with no helper stubs and clean NULL guards. Native
outputs supply all expected actor/queue/controller values; no model-generated
expectations. Completion/RNG and global scheduling are outside this ARM scope.

Two local tests cover retained owner/malformed/unsupported boundaries and reset.
The live lifecycle test proves setup under actual story execution. The initial
full run failed only the old lifecycle stopping assertion for0x68; after advancing
it to0x69 and adding exact actor state assertions, all checks passed.

## Verification

- Release build: no compiler warnings/errors. **22/22 CTest targets pass**.
- Actor commands:130 cases,0 failures. Lifecycle:68 cases,0 failures.
- Retail:327 reconstruction,302 field,62 walking,792 collision,553 actor checks;
  all0 failures. Counts are suite-specific; no aggregate unique count is inferred.
- Prior BSC/battle inventory:2,137 passing,0 failures,1,900 pending;150 actions pending.
- New event inventory:0 passing,0 failures,1,825 pending. Eight full typed packages
  decode/re-encode byte-identically. This verifies transport, not event behavior.
- Story test and narration inspection agree on833/Map101/generation2/offset3484.
  `git diff --check` and frozen source/import hash verification pass.

Logs: [build](actor-commands-build.txt), [CTest](actor-commands-ctest.txt),
[actor tests](actor-commands-tests.txt), [story](actor-commands-story.txt),
[preview](actor-commands-preview.txt), [battle inventory](actor-commands-conformance.txt),
[event inventory](event-vm-inventory.txt), [hashes](actor-commands-fixtures.json).

## Exact pinned inputs

Original ARM SHA256: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Actor fixture SHA256: `e23671d3727a0c1c555457ac5e7c46aeff2a4d1d56a37f4942772bfec0176399`.
Map101 SHA256: `9c2dad4c68c308e7a8fa9a45646c135e0d8fac2842634189eb07d598df0798cb`.

The eight prior FFOracle hashes are unchanged in the
[battle/effect manifest](map-transition-oracle-manifest.json). The separately
[pinned event manifest](event-vm-source-manifest.json) records25 files from exact
commit `5df8266d3e9ac0b4f6f335fc50aeb92a26f0aadb`: contract/canonical docs, executable
models, tool/test evidence, and eight vector files. Sibling working-tree changes
were excluded. Imported counts: sched217, frame231, calls237, evref300, reload140,
mapinfo200, select300, scene200. No battle AI/Fusion/win intake.

## Next boundary and reproduction

0x69 is ordinary native integration **using the existing FFOracle contract**.
It is not a new Opus question. Connect owner-based action waiting to complete
actor/frame ownership, including elevated actor6. Apply pinned scheduler/trigger
rules; do not manufacture a frame by ticking only the requested actor.

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_actor_commands_tests.exe tests/fixtures/field_actor_commands_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map101-0.1.40.png --tick 834 --confirm-tick 533 --key-tick 700 --key-tick 800
git diff --check
```

Native regeneration: existing Python runtime, `-B tools/export_field_actor_commands_arm.py`.
Missing ignored event vectors are reconstructed by the importer from the exact
pinned Git commit, then SHA-checked. Existing snapshot mismatches fail closed.

Changed files: actor command source/header; persistent actor queue/reset; runtime
packet/service dispatch; story binding; version/CMake; actor-command fixture/test/
exporter; live lifecycle assertions; separate event importer/inventory; current
handoff/progress/changelog/readme/conformance and map/actor docs; checkpoint reports
and [GitHub Desktop text](commit-0.1.40.txt).
