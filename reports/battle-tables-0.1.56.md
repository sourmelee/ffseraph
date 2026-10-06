# FFSeraph 0.1.56: native battle tables and opening launcher

Date: 2026-10-06. Starting tree clean at
`1e932ada64f0ce5f9c38fb0146012d0c373d7933` (0.1.55).
Ending HEAD is the local checkpoint containing this report; resolve exactly with
`git log -1 --format=%H -- reports/battle-tables-0.1.56.md`.
The checkpoint reply also records the resolved hash. No push performed.

## Live starting and ending boundary

Both are **frame4274 / Map300 / generation9 / game mode4 applied / before native
BattleSceneInit/InitBtl** under the existing reproducible scheduled inputs.
Field current `0x40004`, next `0x40100`. Retained diagnostic:

```
Live battle requires native BattleSceneInit/InitBtl ownership: formation 150 from Map 300
```

Last field source **4238 / common event257 / block11 / payload406 / opcode0x50**
is already serviced, not a pending unsupported field instruction. Raw packet
`5001000001000101000201000301000401000501000600` resolves seven work operands
`[150,0,0,2,31,18,2]`. Actual bank0:13=1 produces encounter flags10/start flags26.
No new opcode was skipped or acknowledged. No initialized BTLACT, completed
battle, reload or field return is claimed. Retry preserves the battle image,
frame, field actors/resources/banks and persistent table identity.
[Live assertions/trace](battle-tables-lifecycle.txt).

This is the same continuous New Game story which genuinely entered Maps101,
100,200,1,300 and reached the first encounter. Formation150 comes from actual
form.bin: script1000, enemy48 at140,116/flags0, Auto off, no party override.
Active party contains real member0/Sol. Wallets `[300,0]`, bag0/item418 stock0,
saved player `[1,2,0]`, caller5 and localized names preserve their owners.
Map300 has33 events (7 local+26 common), four field actors,65 shadows.
Player125/member0 is hidden at1,2/pixels48,80/layer0/direction0/flags0x803;
NPC0 at13,24, NPC1 at13,1, NPC2 at14,24. Resources111 image1/palette0/ref1
and112 image2/palette0/ref1 remain owned. Encounter effect6/45 evaluates32 ticks
and releases4273, preserving texture refs. Common257's current record is dropped;
caller5 remains until reload. No ReleaseProcess/InitInit phase changed.

## Native work and verified scope

- Compute complete item/magic/monster gameplay images from54/54/64-byte body
  records with the frozen mappings. Preserve item element/weakness duplication,
  signed-byte-to-halfword extension, magic tail and monster rewards/equipment.
- Read actual boot sections0x14/0x08/0x24 with big-endian signed counts,
  unsigned name lengths and original body advancement. Monster0xff slots stay
  absent. Bound every read and commit all three replacement owners after parse.
  Preserve members, commands, scalar configuration and RNG lifetime.
- Attach BattlePersistentState tables during actual FieldStoryRuntime startup:
  **640 items / 512 magic / 645 monsters**, all real slots present. Actual
  enemy48 is **level2 / HP43 / EVA5 / MDEF0**. Whole original output vectors and
  every field shared with existing retail decoders agree.
- Add **Opening Preview.cmd** with executable/assets resolved from its directory,
  update the Windows title/help and show a clear first-battle status. Production
  input remains interactive; snapshot input scheduling is test-only.

These are data definitions, not battle actor derivation. Persistent members are
still empty, explicitly asserted on the real path. Localized text/pointer owners
are outside the isolated body-loader contract; container strings are bounded
and skipped. Whole LoadBootData/ReadStartData/InitBtl are not verified by this
milestone. [Scope](../docs/BATTLE_TABLES.md).

## Updated Windows build

Double-click `Opening Preview.cmd`; Enter/Space continues narration/dialogue,
Enter accepts the name, P pauses, N steps, R restarts, Esc closes.
It runs actual narration, titles, dialogue, name entry and map/event logic to
the first battle handover. Map rendering and audio playback remain pending;
the text/title window uses a blue inspection backdrop. No complete title menu,
playable battle or field return is claimed. Interactive confirmation timing
changes frame numbers; frame4274 is the scheduled validation trace.

Launcher smoke tests run from the workspace parent, checking paths independent
of cwd. Both the first narration at533 and the battle stop at4274 rendered
successfully; both screenshots were inspected visually for readable layout.
[Narration snapshot](opening-preview-ready.png),
[battle snapshot](opening-preview-battle.png),
[launcher output](opening-preview-launcher.txt).

Reproduce from the workspace parent in PowerShell:

```powershell
& './FFSeraph/Opening Preview.cmd' --snapshot 'FFSeraph/build/opening-preview-ready.png' --tick 533
& './FFSeraph/Opening Preview.cmd' --snapshot 'FFSeraph/build/opening-preview-battle.png' --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
```

## Frozen authority and exact hashes

FFOracle **0.13.0 / `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`** stays frozen.
No new portable vector family is imported; existing loader expected outputs
are unchanged. Already pinned actor.py SHA
`253f0446a707789df73b0f52fccebe193023c67450ab14935e0c817deb10edc3`
supplies body mappings. Battle-core contract SHA
`212e9d2043644a4080c5ea019b2fe2b1f7e7dd75d37ed3afc9484ff83c1e4d4e`.
Read-only existing decompile LoadItemData/LoadMagicData/LoadMonsterData ranges
verify container layout; [range hashes](battle-tables-source-manifest.json).
No new battle Android execution or duplicate research.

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

Actual boot_data.dat SHA
`000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d`;
form.bin `1c435448ac9be9142a3f477e5b4a7e161134b723f56db491eb645fbf8a90f3b6`.
The complete [hash audit](battle-tables-fixtures.json) preserves all17 field
transports, local ARM fixtures, map chunks and retail resources. All **126
source/asset hash checks** match, and all three import manifests are unchanged.
[Audit output](battle-tables-hash-check.txt).

Sibling HEAD observed `8397ea8b2337f3968dc03f0bcb8e1557f25f8195` has concurrent
dirty work recorded in the audit and excluded from intake. FFOracle and FFSmith
were not edited or committed; AI/Fusion/win intake remains excluded.

## Verification and counts

Release build and **all41 CTest targets pass**. Existing retail checks327 core,
302 field,62 walking,792 collision,553 actor pass with zero failures.
[Build/CTest/retail log](battle-tables-build.txt).
Final incremental build plus focused table, inventory and lifecycle checks
also pass. `git diff --check` and staged checks pass.

**18 complete ARM loader records + two grouped container/retail cases** pass.
[Native output](battle-tables-contract-tests.txt). Each loader's full image is
computed and compared; these18 move from pending to passing once in the native
inventory. Battle **2155 passing / 0 failures / 1882 pending**, including BSC2137
and all150 whole-action records still pending. Field **920 / 0 / 3085** across17
transports unchanged; effect350 remains separate. State intake936 still measures
transport, not additional gameplay passes. No unique combined total inferred.
[Battle inventory](battle-tables-battle-inventory.txt),
[field inventory](battle-tables-field-inventory.txt).

Reproduce from FFSeraph:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
python -B tools/verify_battle_tables.py
git -c core.safecrlf=false diff --check
```

## Files and next implementation

Native: src/battle_tables.h/.cpp, battle_state.h, field_story.h/.cpp,
narration_preview.cpp, main.cpp, CMakeLists.txt and Opening Preview.cmd.
Tests: battle_table_replay.h, battle_table_tests.cpp, oracle_tests.cpp,
battle_state_tests.cpp and field_map_lifecycle_tests.cpp.
Docs: HANDOFF.md, README.md, CHANGELOG.md, docs/PROGRESS.md, CONFORMANCE.md,
NARRATION.md, BATTLE_TABLES.md, BATTLE_STATE.md, FFORACLE_RECONCILIATION.md, FIELD_BATTLE_HANDOVER.md,
FIELD_MAP_LIFECYCLE.md. Evidence: this report, source/hash manifests,
captured logs/screenshots, tools/verify_battle_tables.py and commit-0.1.56.txt.
Use the checkpoint's `git show --stat` for its exact file inventory.

Next boundary is **ordinary native implementation**, not an Opus research
question: populate real persistent New Game MEMBER_STATUS, reconcile conformant
job/passive/equipment derivation and then SetBtlPlayerParam/EnemyParam/EquipParam
in frozen dependency order. Do not replace the real party with initialSnapshot
or a boot-built sandbox. Complete remaining InitBtl dependencies before resuming.
The field-to-battle-to-field objective remains unfinished; return must execute
init_reload0x10003, rebuild events and discard all old scripts/trigger queues.
