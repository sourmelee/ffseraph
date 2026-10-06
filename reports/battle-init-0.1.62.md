# FFSeraph 0.1.62 — live InitBtl prefix and real player commands

2026-10-06. Starting HEAD: `5895fcdad20c6b5cc983c5622b09b485b243af7c`, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-init-0.1.62.md`. The final chat also
records it. No push. FFOracle and FFSmith are untouched and never staged.

## Exact starting and ending live boundaries

Start: scheduled **frame4274 /Map300 /generation9 /game4**, completed
BattleSceneInit, before BattleScene case0 calls InitBtl (source62662).

End: the same live opening executes InitBtl's work/timing prefix and enters
InitBtlPlayerParam /SetBtlPlayerParam for **actor0 /member0 /object31**.
It stops **before SetBtlPlayerModel**, source79439. Frame/map/generation/game
mode remain **4274/300/9/4** because this is progress inside the same retained
initializer. Whole InitBtl, a completed party actor, any enemy actor, combat,
outcome and field return are not claimed.

Last field source remains frame4238 /common257 /block11 /payload406 /
opcode0x50, bytes `5001000001000101000201000301000401000501000600`, resolved
operands **[150,0,0,2,31,18,2]**. It is already serviced; the new stop is an
ordered native battle service. Interactive confirmation timing changes ticks.

## Native behavior now implemented

`createMemberSelectAbilityList` clears the GameClass scratch count and all128
cells, scans learned IDs3..127 through the member named by +30 and current bag
side, rejects hidden flags12 and applies original category/priority replacement.
Replacement precedes command-only filtering. Equal/lower priorities and ordered
duplicate entries are preserved. Definitions use existing actual boot records.

`setBattlePlayerAbility` clears original actor command/enable spans. Normal
commands preserve member order and duplicates, filter0/IDs>=64 and apply each
slot's seal bit to the command enable byte. The last duplicate wins. In-owner
signed-ID alias writes are retained; out-of-owner hazards remain explicit.
Memorandom rebuilds the pool once, chooses at most4 unique ability cells using
the unchanged pool size, retries consumed cells, caches IDs, marks consumed
cells-1 and sets bit29. Re-entry uses the cache without RNG or pool rebuild.
Defend/Change are enabled/appended, while actor+2b0 excludes them as original.

`refreshBattleMember` connects existing SetJobStatus(false), real equipment,
passive and magic services to the existing persistent record. It uses actual
item abilities, shared learning side and Recollect values, preserving ownership,
current HP/MP, knowledge, name, equipment, selected ability cells and unrelated
bytes. It is distinct from New Game reconstruction or true-path learned regrant.

InitBtl's ordered prefix resets counters, partially resets all13 BTLACTs again,
clears targets, enemy-turn/escape work, wait/control work and screen offsets,
then reads speed settings. Defaults2/2 produce time90/message32 from original
tables60/76/90/100/112/124 and16/24/32/40/48/56.

InitBtlPlayerParam clears completion count7dfc and partially resets five party
actors. The save stores eight cells, but original Dimensions battle slot count
is five; only those five are visited without compacting holes. Formation150 has
no override. The first occupied actual party slot is0/member0. SetBtlPlayerParam
allocates object31 from the same scene pool, binds portable handle32 at+648,
records object present/active with visibility cleared, installs member/side/
present/baseY80, refreshes the same member and transfers numeric stats/commands.
The next original call is retained. No model, palette, poison timer, equipment
tail or player-completion increment is acknowledged.

Production BattleRandom borrows the live runtime's existing seeded PC GetRand
provider and increments its shared draw counter. Normal Sol setup consumes0
draws. Fixture zero extension is test-only; Android seed parity is not claimed.
Native UI keeps the actual field-stage capture and explains that battle sprites
are next. Menus and gameplay remain separate seams; no visible battle is claimed.

## Story, party, actor and resource state proven

- Same21 persistent member owners through map transitions/name acceptance and
  battle entry. Sol/member0 is Jobless1/level3, HP71, MP21, ATK12, hit100,
  equipment20/0/0/315/0, Counter5 and actual member commands1/2/3/4.
- Actor0 is present/side0/member0, bound to original object31/handle32 with
  baseY80, HP71/MP21/ATK12 and enabled commands1/2/3/4 followed by-1. Other12
  actors remain absent. Animated-model+628 and finished-player+834 remain0;
  hand IDs remain-1; completion count7dfc is0. No battle RNG draw.
- Original formation150, background0/palette0/BGM31, flags10/startflags26,
  Auto off/script1000, enemy48 raw position140,116, no party override. Enemy48
  definition is still level2/HP43 in the original645-monster owner.
- Completed BattleSceneInit textures35..511 release, retained registry metadata,
  actual bsc.dat reference1, main widget/list/auxiliary Auto Mode/six lists/six
  widgets remain owned. Object pool now owns31 with31 free slots; animation,
  effect and particle pools remain full1024/256/512. The captured actual Map300
  image remains stable after shared image payload release.
- Same33 field events/one retained root, old map/actors/shadows/animations,
  banks0:13=1, 0:10/11/12=1/2/0, 0:60=5, wallets300/0 and item418 stock0.
  Field current0x40004/next0x40100, return mode3/Map300 remain. Retry does not
  tick, rerun setup, reallocate object/script/menu owners or alter field actors.

## Evidence and validation

Frozen FFOracle **0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96** remains
the authority. Existing battle-core contract, canonical battle_resolution.md
sections10/8.16, commands.py and progression.py define command/initializer
semantics. Newer sibling state is observed read-only and excluded. No new
vector file is imported; no expected output is changed.

Thirty existing original ARM `btlability` cases now compare complete actor
images, all scratch-pool cells/count, persistent members and exact RNG draws.
Thirty existing `CreateMemberSelectAbilityList` cases now compare count/order
and the entire cleared scratch list. Native inventory measures unique cases:
**2,405 passing /0 failures /1,632 pending**, a gain of60 from0.1.61. All150
whole-action vectors remain pending. Field stays **920/0/3,085 across17
lossless transports**. Replaying those records in a focused target is not
another unique conformance count.

Separately, six randomized complete BC prefix images match21 extracted source
stores and all six timing settings, composing the previously verified actor
reset leaf. Two grouped edge/retail contracts verify replacement ordering,
hidden/shared/capped IDs, RNG retries/cache/duplicates, duplicate seals, actual
member refresh, object allocation, hole-preserving slot3 placement and negative
member behavior. These are source/native tests, not whole ARM InitBtl.
Previous396 actor model/source cases and16 original ARM actor records stay green.

All47 Release CTest targets pass in240.16 seconds; retail regressions pass. Retail checks remain
327core/302field/62walking/792collision/553actor, with0 failures. The real
opening lifecycle, whole render corridor and caption/cemetery regressions pass;
the initialized prefix is immutable on retry. `git diff --check` passes.
194 frozen source/asset hash checks pass; allthree import manifests match0.1.61.
The actual native preview is rendered through the live opening to the new stop
and visually checked: original forest/two characters, version0.1.62 and the
first-battle footer explaining that sprites are next. No visible window is
launched by the automated snapshot run.

The first full run exposed the save's eight cells being mistaken for the
original five battle slots. The native host was corrected before final validation;
no expectation or field boundary was weakened. [Full build](battle-init-build.txt),
[focused checks](battle-init-contract-tests.txt), [live lifecycle](battle-init-lifecycle.txt),
[battle inventory](battle-init-battle-inventory.txt), [field inventory](battle-init-field-inventory.txt),
[hash audit](battle-init-hash-check.txt), [fixture pins](battle-init-fixtures.json).

## Exact fixture hashes

| Fixture | SHA-256 |
|---|---|
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

New source projection SHA:
`e6533f5a1b0731e20c75034a58f522b3b24acdc32298c221be84ca0e206d5f39`.
Original full source SHA remains
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
Actual retail bsc.dat SHA remains
`2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1`.
Complete function/table/asset/field fixture pins and the current native opening
executable SHA are in battle-init-fixtures.json and battle-init-hash-check.txt.
Native opening executable SHA:
`00f1aa849fb8ed523a76427905eb847fb5bad14cb9e92f275c53d6a1e7124160`.
Starting sibling13bdfe22995306303c211ccb1668dfe1193cd4b9 was clean and excluded.
Final read-only sibling observation is retained in the hash audit.

## Reproduction and changed files

From FFSeraph with the frozen snapshots already present:

```powershell
python -B tools/export_battle_init_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_init_tests.exe build/oracle/command_oracle_vectors.fov tests/fixtures/battle_init_source.txt ../Android/proper_obb
./build/Release/seraph_battle_actor_tests.exe build/oracle tests/fixtures/battle_actor_model.fov ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
python -B tools/verify_battle_init.py
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-init-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
git -c core.safecrlf=false diff --check
```

The verifier reads corresponding build/contract/lifecycle/battle/field logs in
build/battle-init-*.log. Capture those commands there before auditing. It verifies
prior frozen manifests/pins and observed native totals, writing only the new
milestone audit; historical evidence is preserved.

Production: CMakeLists.txt; src/battle_commands.h/.cpp, battle_init.h/.cpp,
battle_state.h, battle_members.h/.cpp, field_story.h/.cpp, main.cpp and
narration_preview.cpp. Tests: battle_command_replay.h, battle_init_tests.cpp,
battle_member_replay.h, oracle_tests.cpp, field_map_lifecycle_tests.cpp and
fixtures/battle_init_source.txt. Tools: export_battle_init_source.py and
verify_battle_init.py. Docs: HANDOFF, PROGRESS, CHANGELOG, README, BATTLE_INIT,
BATTLE_STATE/MEMBERS/ACTORS/SCENE, CONFORMANCE, both reconciliation ledgers and
NARRATION. Reports: this report, source manifest, complete fixture audit,
captured build/focused/actor/lifecycle/inventory/hash/preview/stop evidence,
native preview PNG and commit-0.1.62.txt.

## Next unsupported service

**SetBtlPlayerModel / ReadBtlPlayerModel**, followed by SetStatusPal, is ordinary
native implementation from original source on this retained real Sol/object
owner. No Opus question is identified. Do not skip those services to run the
player tail/count, enemy setup, initiative/escape, background/script1000,
appearance/start ATB or BGM reservation. No old event script may survive the
eventual battle-return init_reload. Keep presentation separate from the headless
simulation. Full battle and the real field→battle→field cycle remain unfinished.
