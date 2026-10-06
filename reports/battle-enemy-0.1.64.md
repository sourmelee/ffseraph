# FFSeraph 0.1.64 — real opening enemy initialization

2026-10-06. Starting HEAD: `4233679898dc46957bfcebdd55922528250929f3`, clean.
Ending HEAD is the local checkpoint containing this report; reproduce with
`git log -1 --format=%H -- reports/battle-enemy-0.1.64.md`. The final chat also
records it. No push. FFOracle and FFSmith remain untouched and never staged.

## Exact live starting and ending boundaries

Start: scheduled **frame4274 / Map300 / generation9 / game4 before
SetBtlEnemyParam**, actor5/enemy48. Existing real BattleSceneInit and complete
Sol/player initialization remain owned.

End: the same live opening completes SetBtlEnemyParam for the actual formation150
enemy48, then stops **before InitBtlStatus**, source62831. Frame/map/generation/
game mode remain **4274/300/9/4**, because this advances within the retained
original initializer before its next engine frame. Enemy48 is created through
the pending encounter, not directly instantiated in another scene.

Last field source stays frame4238 / common257 / block11 / payload406 /
opcode0x50, packet `5001000001000101000201000301000401000501000600`, resolved
operands **[150,0,0,2,31,18,2]**. It is serviced; this new stop is the next
original native battle call. No field opcode is skipped or newly implemented
in this milestone. Interactive confirmation timing changes ticks; the user's
earlier3277 identifies the same encounter request.

## Native enemy lifecycle now implemented

SetBtlEnemyParam applies the existing partial BTLACT reset, marks the actor
present, allocates the next object from the same scene pool and installs the
original ID/side1/scriptID/raw-position fields. Monster numbers come from the
existing frozen native derivation and the actual immutable definition. Speed
uses one RNG draw only when max>min. The actual48 record has fixed11 and no draw.

Formation flag bit1 selects model66/palette0 and state bit16; otherwise use the
monster's signed model/palette. Set model_sub-1 and animated byte628 for positive
model_sub. Initialize both original actor controllers, preserving every raw
word outside source stores; active-controller830 becomes0. SetBtlEnemyModel
loads reserved texture actorSlot*2+9+controller and initializes the selected
controller again. Models<512 use the exact mon resource without palette0
fallback. Models>=512 load fldchr(model-512) through the existing character
fallback. Animated models parse actual btlanm_sp.dat bank0/subentry with fixed
32x48 box; static models require original logical image dimensions.

The native template owns immutable parsed parent data and its texture-binding
vector. CopyAnimeData shares that parent and copies bindings into an independent
object-owned vector. Execution/draw work resets and destination flag18 remains
owned separately. Original ARM address aliases are normalized to zero; native
owners replace the pointer graph. Actor images represent original scalar
Initialize stores, counts, flags, box and priority. Whole pointer/ABI parity or
complete battle transform/drawing execution is not claimed. The preexisting
sharedSizes marker denotes an association with the deferred original global
transform seam; it is not a verified size-list pointer.

SetBtlEnemyModel sets834=0/838=-1, clears selected controller flag18, sets
object/controller priority1, binds image slot0 and sizes the same object.
The actor's formation coordinates become the model center using original
float32 conversion/addition and truncation toward zero, including negative
half-pixel cases. Object x/y are not moved early; later appearance/placement
reads actor63c/640.

Formation flag bit0 initializes a reserve: HP0/result bit26/KO, invisible static
draw or animated sequence9, excluded from enemy count. Otherwise BC7e00 increments
inside SetBtlEnemyParam. Real monster hand IDs run the existing equipment leaf;
cached definition handles at8198/81a0 use portable item IDs+1. Visit automatic
timed-status bits0..17 only after equipment. Any set bit is an explicit
SetMagicStatus(bit,10) boundary. Actual enemy48 has mask0, proving that original
execution calls no status service here; no required phase is acknowledged as a noop.

The live host visits formation entries in their original order, actor5+i,
advances its native completion cursor after each complete call and retains
before InitBtlStatus. No new clean scene is constructed or old root abandoned.

## Actual state proven

- Enemy48/actor5 owns **object30 / handle31** after Sol's object31. Present1,
  side1/scriptID48, level2, HP43/MP5, fixedSPD11, model532/palette0/model_sub3,
  animation index2. Actual fldchr20_0.png owns texture19; bank0/entry2 has17
  frames/18 sequences and one image binding. Controller0/copy share immutable
  parent, with independent binding vectors. Controller1 is initialized but
  has no loaded image.
- Raw **140,116 → center156,140**, box32x48/priority1, sequence0/phase0/rate1,
  execution/draw enabled, selected flag18 clear. Actor628=1,834=0,838=FFFFFFFF,
  active controller830=0. The scene object's visibility stays off until
  AppearBtlCharacter; embedded draw enabled does not mean the object is visible.
- Hands20/0/types2/0, usable hand mask1, BC8198=item20 portable handle21,
  BC81a0=0. Automatic timed-status mask0; enemy count7e00=1; player count7dfc=1.
  No battle RNG draw or animation execution during setup. Only actors0/5 are
  present; the remaining11 are absent.
- Same Sol/member0/object31 with image13/palette0/texture14/animation0,
  original stats/commands/equipment and complete player state. Same21 member,
 640 item/512 magic/645 monster owners, immutable enemy48 definition,
  formation150/background0/palette0/BGM31, flags10/startflags26, script1000,
  Auto off, no party override, return3/Map300.
- Same actual field map/33 events/one retained root/actors/shadows/animation
  metadata, banks0:13=1,0:10/11/12=1/2/0,0:60=5, wallets300/0, item418 stock0.
  Field actor125/member0 remains hidden at tile1,2/pixels48,80/layer0/direction0.
  NPC0/1/2 remain13,24 /13,1 /14,24. Field current40004/next40100.
- Completed BattleSceneInit resource/menu/script owners and captured actual
  Map300 raster survive. Same object pool owns31/30 with30 free slots. Separate
  animation/effect/particle pools remain full1024/256/512; the embedded enemy
  controllers do not consume them. bsc.dat reference count stays1.
- Retry throws the same latched stop before tick/mutation. Complete BC image,
  members/monster, model parent/bindings/pixels/clocks/call traces, allocator
  order, completion cursors and field/menu/script/raster/event owners survive.

## Validation and frozen authority

Authority remains **FFOracle0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96**. Consume existing battle-core
dependency2 / battle_resolution sections4/8.19 / derive.py enemy/equipment
contracts. Original presentation ordering follows the pinned decompile.
[Seven complete function ranges and two asset hashes](battle-enemy-source-manifest.json).
No moving sibling input, new vector family, altered expectation, FFSmith
approximation or battle action implementation is consumed.

All **49 Release CTest targets pass in213.48 seconds**. Retail regressions stay
327core/302field/62walking/792collision/553actor,0 failures. The live68-case
map lifecycle and whole render/presentation regressions pass. Both working
and staged git diff --check pass. **220 frozen source/asset hash checks** pass;
allthree existing transport manifests are unchanged.

Measured battle inventory remains **2,405 passing /0 failed /1,632 pending**;
all150 whole-action records stay pending. Field stays **920/0/3,085 across17
lossless transports**. New288 literal original-source branch/center projections
and two grouped retail/guard contracts are separate from ARM gameplay totals.
They cover animated/static boxes, odd extents, negative truncation, reserve /
model-override flags, preserved controller words, independent copied binding
ownership, real enemy48, fixed-speed RNG, palette lookup, automatic-status
ordering and selective texture release. No unique combined count is inferred.

Previous256 source player appearances/three grouped player contracts, six
complete InitBtl prefix images/21 stores,30 complete ARM player-command records/
two grouped edge/retail checks and396 actor model/source projections/16 ARM
actor records remain green. Whole SetBtlEnemyParam/InitBtl ARM execution is not claimed.

The updated native executable runs the actual story to the new stop and was
visually checked: original forest/two field characters, version0.1.64, first-battle
footer explaining that initiative is next. The captured field stage remains
visible until original appearance and battle drawing are implemented. No visible
window was opened by this snapshot check. Audio/playable battle remain pending.

[Build](battle-enemy-build.txt), [focused checks](battle-enemy-contract-tests.txt),
[actor regressions](battle-enemy-actor-regression.txt), [live trace](battle-enemy-lifecycle.txt),
[battle inventory](battle-enemy-battle-inventory.txt), [field inventory](battle-enemy-field-inventory.txt),
[hash audit](battle-enemy-hash-check.txt), [preview](battle-enemy-preview.png),
[preview trace](battle-enemy-preview.txt), [saved stop](battle-enemy-stop.txt).

## Exact fixture hashes

| Frozen input | SHA-256 |
|---|---|
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

Source projection SHA:
`f400dbfdf0bc7406f26e338443ec2f9041c8e3e8f46de15b48f96c8945e9f797`.
Full original source SHA:
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
Actual fldchr20_0.png SHA:
`590a35f03e9ca3858af1dbb45a9ace3cbcefc58804f0533615cc9352becf6231`.
Pinned mon66_0.png SHA:
`921482bfa4cdb4678ecb0d618c84669cc851d84f104dced86325e5e984488565`.
Native opening executable SHA:
`6b57f4bd3801a89930325446629e422f8c0bfcc4c07c3580d1e6d5bdfcc1b739`.
All previous field/battle/function/retail pins are preserved in
[the complete fixture audit](battle-enemy-fixtures.json).
Readonly sibling FFOracle HEAD13bdfe22995306303c211ccb1668dfe1193cd4b9 remains
clean and excluded. FFSmith HEAD84ad817e88f707a06bf815e0eef85563752f7d9b remains
clean and untouched.

## Reproduction and files changed

From FFSeraph with existing frozen snapshots:

```powershell
python -B tools/export_battle_enemy_source.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_enemy_tests.exe tests/fixtures/battle_enemy_position_source.txt ../Android/proper_obb
./build/Release/seraph_battle_player_model_tests.exe tests/fixtures/battle_player_appearance_source.txt ../Android/proper_obb
./build/Release/seraph_battle_init_tests.exe build/oracle/command_oracle_vectors.fov tests/fixtures/battle_init_source.txt ../Android/proper_obb
./build/Release/seraph_battle_actor_tests.exe build/oracle tests/fixtures/battle_actor_model.fov ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-enemy-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
python -B tools/verify_battle_enemy.py
git -c core.safecrlf=false diff --check
```

The verifier reads build/battle-enemy-*.log outputs. Capture the build/focused/
lifecycle/inventory commands there before auditing. Prior immutable pins and
measured inventories are rechecked; only this milestone's audit is written.
Historical reports and all existing expected outputs stay unchanged.

Production: CMakeLists.txt; src/battle_enemy.h/.cpp, field_resources.h/.cpp,
image_assets.cpp, field_story.h/.cpp, main.cpp and narration_preview.cpp.
Tests: battle_enemy_tests.cpp, field_map_lifecycle_tests.cpp and
fixtures/battle_enemy_position_source.txt. Tools: export_battle_enemy_source.py
and verify_battle_enemy.py. Docs: HANDOFF, PROGRESS, CHANGELOG, README,
BATTLE_ENEMY_SETUP/PLAYER_MODELS/INIT/STATE/MEMBERS/ACTORS/SCENE, CONFORMANCE,
both reconciliation ledgers and NARRATION. Reports: this report, source manifest,
complete fixture audit, captured build/focused/actor/lifecycle/inventory/hash/
preview/stop evidence, native preview PNG and commit-0.1.64.txt.

## Remaining unsupported behavior and next choice

Next live service is **ordinary Astra implementation: InitBtlStatus**, using
existing FFOracle initiative/escape rules and vectors. No genuinely new Opus
question is identified. Do not skip it to reach script1000 or appearance.
Alternate-controller color/visibility transfer, static logical dimensions
absent from converted PNG metadata, and nonzero automatic timed statuses are
explicit future boundaries; none occurs in actual enemy48 setup. Global battle
transform/drawing remains a separate presentation seam. Whole InitBtl, actual
appearance, background/script1000 execution, starting ATB/BGM, combat and field
return are pending. No old event script survives eventual init_reload.
The user wants options and a choice before the next milestone begins.
