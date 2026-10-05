# FFSeraph 0.1.55: native battle state/RNG foundation

Date: 2026-10-06. Starting tree clean at
`4ef14fcab466faeda5c1f58dc0039c8c74697a9a` (0.1.54).
Ending HEAD is the local checkpoint containing this report; resolve its exact
hash with `git log -1 --format=%H -- reports/battle-state-0.1.55.md`.
The final checkpoint reply also records the resolved hash. No push is performed.

## Live starting and ending boundary

Both are **frame 4274, Map 300, generation 9, game mode 4 applied, before native
BattleSceneInit/InitBtl**. Field mode remains current `0x40004`, next `0x40100`.
The retained diagnostic is:

```
Live battle requires native BattleSceneInit/InitBtl ownership: formation 150 from Map 300
```

The last field source is **4238 / common event 257 / block 11 / payload 406 /
opcode 0x50**, already serviced, not an unsupported instruction or pending packet.
Original bytes `5001000001000101000201000301000401000501000600` resolve seven
operands `[150,0,0,2,31,18,2]`. Bank0:13=1 yields encounter flags 10 and start
flags 26. No further field opcode is implemented or skipped in this milestone.
Repeated attempts preserve the complete shared battle image, field actors,
banks, resources and frame at this boundary.

This is the actual continuous New Game opening. It has genuinely entered
Maps101/100/200/1/300 and reached the real encounter. It has not initialized
BTLACT actors, completed battle, run reload, or returned to field.
[Live trace](battle-state-story.txt), [lifecycle assertions](battle-state-lifecycle.txt).

## Native work

Step1 of the frozen battle-core contract is now implemented:

- BattleState and BattleEncounter share the same 0x8bc8-byte BattleClass image.
  Thirteen BTLACT views address 0x1a8 + slot*0x840 without resetting their bytes.
- Checked little-endian byte/halfword/word/doubleword access supports unaligned
  operations, signed reads, masked writes and failure before mutation.
- Auto uses its actual byte at BC+0x6e35. TARGET_SAVE/hook-byte overlaps remain
  aliases of the same memory, including word112 at BC+0x8b8c.
- Portable actor handles retain slot+1/null/pseudo-target encodings without
  storing ARM or host addresses.
- MEMBER_STATUS/item/magic/monster/command images retain original widths
  0x4c4/0x60/0x58/0x50/0x30. Persistent member/table ownership and config/rate
  scalars have separate lifetimes from BattleClass.
- BattleRandom provides one explicit GetRand source and frozen fixture injection.
  Rand0 consumes no draw; other calls mask31 bits and modulo abs(n), including
  INT_MIN. Fixture stream exhaustion follows FFOracle's explicit zero extension;
  a missing production source stops. No bionic generator parity is claimed.

Native BSC behavior, encounter flags/formation data, effect clocks, field
scheduler and map ownership remain unchanged. Persistent New Game member
initialization and actor derivation are still required. A zero image allocation
is not ReadStartData/InitBtl and is not used to fabricate a live battle party.
The field runtime's current random provider is not replaced by the test seam.
[Implementation scope](../docs/BATTLE_STATE.md).

## Authority and fixture intake

Frozen FFOracle **0.13.0 / 35d1207868f7ef3b072d0d529b5b08a56b4bdb96** remains
the implementation checkpoint. The battle-core contract and canonical documents
were already pinned. This milestone adds only three committed layout/replay
sources; no new vector family or expected output is imported:

| source | SHA-256 |
|---|---|
| ffd/battle/actor.py | 253f0446a707789df73b0f52fccebe193023c67450ab14935e0c817deb10edc3 |
| ffd/battle/vectors.py | decf2ee734566d7d3031def49c3dc122029c0a797bc362889ea4edf72a2165ed |
| ffd/battle/commands.py | c224884ec16f1d896edf90b04784e555a2fd4ce4bb6f209aba8773e7d9549471 |

The battle contract hash remains
`212e9d2043644a4080c5ea019b2fe2b1f7e7dd75d37ed3afc9484ff83c1e4d4e`.
No Android binary execution or duplicated battle research was performed.
Observed sibling HEAD `8397ea8b2337f3968dc03f0bcb8e1557f25f8195` was clean and
excluded. FFOracle and FFSmith were not edited or committed. AI/Fusion/win
fixtures remain outside intake.

Current battle/effect fixture hashes are unchanged:

| fixture | SHA-256 |
|---|---|
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

The complete [hash audit](battle-state-fixtures.json) records all17 field
transports, local ARM fixtures, map chunks and actual retail encounter assets.
All **122 source/asset hash checks** match; all three import manifests are
unchanged. [Audit output](battle-state-hash-check.txt).

## Verification

Release build and **all40 CTest targets pass**.
Existing retail checks:327 core,302 field,62 walking,792 collision,553 actor;
zero failures. [Build/CTest/retail log](battle-state-build.txt).
The final version-banner build and focused lifecycle check also pass.
`git diff --check` and staged diff checks pass.

The new test-only state adapter decodes/re-encodes all894 routine inputs across
every family,24 equipment inputs and18 original loader output images:
**936 records decoded, zero failures**. Three grouped checks cover native
ownership/aliases/bounds, portable handles and RNG edges. Fixture stream checks
verify transport only, not routine draw sites or gameplay outcomes.
[State check output](battle-state-contract-tests.txt).

These checks do not execute the pending routines or loaders. Conformance remains
**battle2137 passing / 0 failures / 1900 pending**, including all150 action
vectors pending; **field920 passing / 0 failures / 3085 pending** across17
transports. Effect350 remains a separate passing suite. No unique combined count
is inferred. [Battle inventory](battle-state-battle-inventory.txt),
[field inventory](battle-state-field-inventory.txt).

## Actual story/party/map state preserved

Formation150: Auto off, script1000, enemy48 at140,116/flags0, no party override.
Active party member0/Sol comes from the original New Game party owner, not a
sandbox roster. Wallets `[300,0]`, bag0/item418 stock0, saved player `[1,2,0]`,
caller5 and localized names retain their original owners.

Map300 has33 installed events (7 local plus26 common), four field actors,
65 shadows and generation9. Player125/member0 remains hidden at tile1,2,
pixels48,80/layer0/direction0/flags0x803. NPC0 is13,24; NPC1 is13,1; NPC2's actual
walk ends14,24. Resource111 image1/palette0/ref1 and112 image2/palette0/ref1 remain
owned. Encounter effect6/45 still runs4239..4273 with32 evaluation ticks and
ordered controller/animation release, retaining texture references. Common257's
current record is dropped; caller5 remains until reload. This milestone adds
no ReleaseProcess/InitInit phase and changes no old-scene lifecycle.

## Files and next task

Native: src/battle_state.h/.cpp, field_battle.h/.cpp, main.cpp, CMakeLists.txt.
Tests: battle_state_replay.h, battle_state_tests.cpp, field_battle_replay.h,
field_battle_tests.cpp, field_map_lifecycle_tests.cpp.
Docs: HANDOFF.md, README.md, CHANGELOG.md, docs/PROGRESS.md, CONFORMANCE.md,
BATTLE_STATE.md, FIELD_BATTLE_HANDOVER.md, FIELD_MAP_LIFECYCLE.md.
Evidence: tools/verify_battle_state.py; this report, source/hash manifests,
captured validation logs and reports/commit-0.1.55.txt. The checkpoint's
`git show --stat` gives the exact committed file inventory.

Next is **ordinary native implementation**, not an Opus research blocker:
populate actual persistent New Game MEMBER_STATUS, consume table/derivation
models and reuse conformant job/passive/equipment work, then continue InitBtl's
dependencies in contract order. The field/battle return path still must execute
init_reload10003, rebuild events and discard all old scripts/trigger queues.
Do not implement the150 action vectors until their dependencies are satisfied.

## Reproduce

From FFSeraph in PowerShell, use the bundled Python selected by the existing
build configuration:

```
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_state_tests.exe build/oracle/battle_oracle_vectors.fov
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-state-opening.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_state.py
git -c core.safecrlf=false diff --check
```

The CLI catches an Unsupported boundary and can return0. Use the exact trace
and lifecycle assertions as proof, not the exit code alone. The hash tool
recovers missing state-model files only from the pinned commit, verifies them
before writing, and never refreshes existing files from the sibling dirty tree.
GitHub Desktop [Summary/Description](commit-0.1.55.txt) is ready to copy.
