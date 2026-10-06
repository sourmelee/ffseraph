# FFSeraph 0.1.63 — complete real Sol player setup

2026-10-06. Starting HEAD: `c9e43c40382ba7bc9744190be4dab980eae73bc9`, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-player-0.1.63.md`. The final chat also
records it. No push. FFOracle and FFSmith remain untouched and are never staged.

## Exact live corridor

Start: scheduled **frame4274 / Map300 / generation9 / game4 before
SetBtlPlayerModel**, actor0/member0/object31. Completed BattleSceneInit and
InitBtl work/timing/party/numeric/command prefixes are preserved.

End: the same live opening completes Sol's model, real image/animation ownership,
neutral palette, original equipment tail and caller player-count increment.
It visits all five party slots in original order, clears enemy count7e00, then
stops **before SetBtlEnemyParam for actor5/enemy48**, source62824. Frame/map/
generation/game mode remain **4274/300/9/4**: this advances inside the original
initializer, before its next engine tick. No enemy actor, whole InitBtl,
battle appearance, combat, outcome or field return is claimed.

Last field source is unchanged: frame4238 / common257 / block11 / payload406 /
opcode0x50, bytes `5001000001000101000201000301000401000501000600`, resolved
operands **[150,0,0,2,31,18,2]**. It is already serviced. The new stop is an
ordered native battle call, not an unsupported field packet. Interactive
confirmation timing changes ticks; the user's earlier3277 reaches this encounter.
No synthetic scene or PC advancement around an unsupported call is used.

## Native systems now implemented

`battlePlayerAppearance` follows original ReadBtlPlayerModel branch priority:
Toad before Mini, then member override, then an enabled job appearance unless
Stone forces base, then base member image/palette/sub. Preserve signed16 image
and packed uint32 aliases. Source job fields are loaded from the actual boot
record; Jobless1 has zero replacement image/sub fields. Real Sol therefore uses
his base **image13**, palette0, sub0, rather than an invented job sprite.

`setBattlePlayerModel` runs only for player-side actors, sets628 and compares
the original packed model key. An unchanged key preserves image/controller
ownership and playback. Changed models reset palette-event work, dispose the
old reserved image and load fldchr with original requested-palette fallback.
On success, parse btlanm_sp.dat bank0/subentry and reset embedded controller
sequence/phase/rate and execution/draw state. Clear separate controller flag18,
associate the shared size-list seam and bind image slot0 to texture14+actorSlot.
Image failure still binds the invalid texture while preserving previous
controller data/playback. Changed model keys set original object/controller
priority and32x48 dimensions, then actor image/palette/sub aliases.

`setBattleStatusPalette` implements the live neutral and Stone paths. Clear62a,
then ResetPaletteEvent and SetOriginalPalette for each bound image. ResetEvent
clears aliases4/8/c/14/18 while preserving flags0, change-loop10 and unrelated
target colors. Original FlushPalette returns its argument with no mutation.
Stop/zombie/blink colors, static-enemy fades and active combat pulses remain
explicit unsupported services; they are not silently neutralized.

`finishBattlePlayer` connects the existing original poison/completion/equipment
tail to the same actor and member. Caller BC7dfc increments only after the whole
player call returns. The host visits the original five battle slots without
compacting holes, then clears enemy count before the actual first enemy call.
Battle models and image payloads have native owners, separate from old field
registry metadata but connected to the same shared PaletteCtrl texture slots.
The embedded controller does not consume the separate animation-manager pool.

## State proven

- Sol actor0/member0 retains object31/handle32, baseY80, HP71/MP21/ATK12,
  commands1/2/3/4 and same member identity. Actual fldchr13_0.png is256x512;
  actual btlanm_sp.dat bank0/sub0 has19 frames/20 sequences and one image binding.
  Texture14 is valid with original white palette; controller sequence0/phase0/
  rate1, exec/draw enabled, flag18 clear, box32x48, object/controller priority2.
- Actor628/834=1,838=FFFFFFFF; hands20/0, types2/0, usable hand mask1.
  Player completion count7dfc=1. The object is still invisible until original
  AppearBtlCharacter. No animation execution or battle RNG draw occurs.
- Other12 actors remain absent and enemy count7e00=0. Same formation150,
  background0/palette0/BGM31, flags10/startflags26, Auto off/script1000,
  enemy48 raw140,116 and no party override. Actual enemy definition remains
  level2/HP43 in the same645-monster owner.
- Same21 persistent members;640 item/512 magic definitions; Sol's equipment
  20/0/0/315/0 and Counter5; wallets300/0, item418 stock0 and banks0:13=1,
  0:10/11/12=1/2/0,0:60=5. Controlled field actor125/member0 stays hidden at
  tile1,2/pixels48,80/layer0/direction0. NPC0/1/2 remain at13,24 /13,1 /14,24.
- Completed SceneInit resource release35..511, same allocators, actual bsc.dat
  reference1, native menus/widgets and captured actual Map300 raster remain.
  Object pool owns31 with31 free; separate animation/effect/particle pools
  remain1024/256/512 free. Same33 field events/one retained root and old actor/
  shadow/animation metadata remain owned. Field current40004/next40100,
  return mode3/Map300 are retained.
- A second tick throws the same latched stop before mutation. Complete BC image,
  members/tables, models/pixels/controller clock/call trace, scene/menu/script/
  field raster/event owners and lifecycle work stay unchanged.

## Evidence and validation

Authority remains frozen **FFOracle0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96**. The battle-core handoff delegates
presentation image/MtxAnm/SetStatusPal while preserving original timing and
ownership. Ten complete original function ranges and five retail assets are
pinned in [the source manifest](battle-player-source-manifest.json).
No new vector file or moving sibling-tree expectation is consumed.

Measured battle inventory stays **2,405 passing /0 failed /1,632 pending**;
all150 whole actions remain pending. Field stays **920/0/3,085 across17 lossless
transports**. Allthree existing transport manifests remain byte-equivalent.
Existing expected outputs are unchanged. The new256 literal source appearance
branches and three grouped model/palette/retail contracts are separate from ARM
gameplay totals. They cover immutable member selection, overlapping statuses,
job/override/Stone precedence, unchanged model ownership, requested palette0
fallback, failed image binding, enemy guard, original neutral/Stone palette,
unsupported nonneutral palette and actual Sol completion.

Existing six complete InitBtl source/timing images /21 extracted stores,
30 complete ARM player command records and two grouped edge/retail checks stay
green. Existing396 actor model/source projections and16 ARM actor records stay
green. The live68-case lifecycle and whole render/presentation regressions
remain green. No unique combined test count or whole ARM InitBtl is inferred.

All48 Release CTest targets pass in208.26 seconds. Retail regressions remain
327core/302field/62walking/792collision/553actor, with0 failures.210 frozen
source/asset hash checks pass and allthree transport manifests are unchanged.
Both working and staged git diff --check pass. The native preview was rendered through the actual opening
and visually checked: original forest/two characters, version0.1.63, retained
first-battle footer explaining that enemy setup is next. No visible window was
launched by the snapshot run. Audio and playable battle remain pending.

The first run exposed two test setup assumptions: an isolated neutral palette
case did not set the preceding player factor138=16, and the new retail test
assumed a Jobless replacement image1. Source/table evidence proves Jobless
image0 and actual Sol base image13; native code already selected13 correctly.
The test setup was corrected before final validation. No FFOracle expectation
or original engine mutation was changed to suppress a failure.

[Build](battle-player-build.txt), [focused contracts](battle-player-contract-tests.txt),
[actor regressions](battle-player-actor-regression.txt), [live corridor](battle-player-lifecycle.txt),
[battle inventory](battle-player-battle-inventory.txt), [field inventory](battle-player-field-inventory.txt),
[hash audit](battle-player-hash-check.txt), [native preview](battle-player-preview.png),
[preview trace](battle-player-preview.txt), [saved stop](battle-player-stop.txt).

## Frozen fixture hashes

| Input | SHA-256 |
|---|---|
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

Source appearance projection SHA:
`ad5c5401f9deab881fb23db4ccc1390701d6d071d763a457ea7170e86e74172b`.
Full original source SHA:
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
btlanm_sp.dat SHA:
`0b9dbcf49dc76934e35f9f3efcf2fc574c70f51473488ab79e2ec143298ce388`.
Actual Sol fldchr13_0.png SHA:
`ccf8b8867291015d85ee5e8ad29e2debaf1dcc1a520fbd404ee0033cc9a9f7fc`.
All prior field/retail/function/fixture pins and final native executable SHA
are in [the complete audit](battle-player-fixtures.json). Observed sibling
HEAD13bdfe22995306303c211ccb1668dfe1193cd4b9 remains clean and excluded.
FFSmith HEAD84ad817e88f707a06bf815e0eef85563752f7d9b remains clean and untouched.
Native opening executable SHA-256:
`096471e2329a80d0f4e53d236219933c9aef576634885d9cb591a788c8a02fa7`.

## Reproduction and files

From FFSeraph with existing frozen snapshots:

```powershell
python -B tools/export_battle_player_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_player_model_tests.exe tests/fixtures/battle_player_appearance_source.txt ../Android/proper_obb
./build/Release/seraph_battle_init_tests.exe build/oracle/command_oracle_vectors.fov tests/fixtures/battle_init_source.txt ../Android/proper_obb
./build/Release/seraph_battle_actor_tests.exe build/oracle tests/fixtures/battle_actor_model.fov ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-player-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_player.py
git -c core.safecrlf=false diff --check
```

The verifier reads corresponding build/battle-player-*.log files. Capture the
build/focused/lifecycle/inventory commands there before auditing. It rechecks
prior immutable pins, measured inventory and final suite output, writing only
this milestone's audit. Historical reports and expected outputs are preserved.

Production: CMakeLists.txt; src/battle_models.h/.cpp, battle_init.h,
battle_members.h/.cpp, field_palette.h/.cpp, field_resources.h/.cpp,
field_story.h/.cpp, main.cpp and narration_preview.cpp. Tests:
battle_player_model_tests.cpp, field_map_lifecycle_tests.cpp and
fixtures/battle_player_appearance_source.txt. Tools: export_battle_player_source.py
and verify_battle_player.py. Docs: HANDOFF, PROGRESS, CHANGELOG, README,
BATTLE_PLAYER_MODELS/INIT/STATE/MEMBERS/ACTORS/SCENE, CONFORMANCE, both
reconciliation ledgers and NARRATION. Reports: this report, source manifest,
complete fixture audit, captured build/focused/actor/lifecycle/inventory/hash/
preview/stop evidence, native preview PNG and commit-0.1.63.txt.

## Next retained service

**Ordinary Astra implementation:** SetBtlEnemyParam for actual enemy48 in
formation150, using frozen actor/monster/model contracts and original image/
position/status ownership. No genuinely new Opus semantic question is identified.
After enemy setup, preserve original initiative/background/script/appearance/
ATB/BGM order. Do not skip those calls to reach gameplay. Event scripts must
be rebuilt on eventual battle-return init_reload; no old script survives.
The user wants next reasonable options before another milestone begins.
