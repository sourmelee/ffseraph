# Live enemy initialization (0.1.64)

Current0.1.100 recovers original logical sizes for607 exact converted monster PNGs
and supports Float type0 initialization/reapplication. See [random encounters](RANDOM_ENCOUNTERS.md).
The following retains the historical setup checkpoint and its limits.

Current0.1.70 completes InitBtl on the real formation150 request at4274.
Retain **frame4275 / Map300 / generation9 / game4 before the next BattleScene
caller adopts state1 and starts fade-in**; current/requested0/1. Caller entry is source62647;
the next state1 mutation begins62667.
ReserveBGM31,false, exact tail stores, balanced allocation tags and standalone
then object managers execute in order. Actual object order31,30; embedded phases
and execution counters1,1; template phase0; stationary positions/facing and all
persistent/field/resource owners survive, no RNG. Object byte18 is release
ownership, not visibility: autoRelease=false/active=true/model draw=true.
This corrects earlier hidden-object/reveal wording. State0 scene drawing is
white; labelled setup inspection remains separate. Five grouped source/native
contracts do not promote vectors or claim whole-InitBtl ARM verification.
Battle2,443/0/1,594; field920/0/3,085; all150 actions pending. Frozen35d1207,
no new family/expectation. Next ordinary task is ten-frame scene fade-in then
BattleMain/formation monitoring; no new Opus blocker. Audio/combat/return pending.
[Current scope](BATTLE_STARTUP.md), [validation](../reports/battle-startup-0.1.70.md).
Earlier boundaries and hidden-object interpretation below are historical.

Historical0.1.69 executes original enemy rows and initial turn timing on the same
real encounter, after appearance. Sol SPD12/base12/gauge0 of1440; enemy48
SPD11/front row/gauge1568 of1568. Start26 is a sneak attack, no RNG.
Retain4274/Map300/game4 before ReserveBGM, source62864. All actor/resource/
field owners, hidden objects, phase0 and wait5/flags6 survive. Rendering/retry
remain stationary.38 existing isolated ARM timing records pass unchanged;
four grouped row/expiry/resume contracts are separate. Battle2,443/0/1,594,
field920/0/3,085; all150 whole actions pending. BGM/tail/Exec/reveal/combat/
field return follow; no new Opus question. Frozen gameplay remains35d1207.
[Current scope](BATTLE_TIMING.md), [validation](../reports/battle-timing-0.1.69.md).
Earlier boundaries below are historical.

Historical0.1.68 executes original character placement and startup wait on the same
real encounter. Sol home/current400,80/facing1 and enemy48 at156,140/facing0,
stack depths-1, wait5/flags6, no RNG. Both scene objects remain hidden until later
reveal. Retain4274/Map300 before CheckEnemyPosition.
[Current scope](BATTLE_APPEARANCE.md), [validation](../reports/battle-appearance-0.1.68.md).
Earlier boundaries below are historical.

Historical0.1.67 preserves the same enemy/monster/controller owners through native
background12, field-element reset and absent formation init hook. Retain4274/
Map300 before AppearBtlCharacter; the live object remains hidden, clock0.
[Current scope](BATTLE_BACKGROUND.md).

Historical0.1.66 preserves the same enemy/monster/controller owners through
initiative/caller debt. Retain4274/Map300 before background load, escape59/debt1,
no RNG or early appearance. [Scope](BATTLE_INITIATIVE.md). Earlier boundaries are historical.

Historical0.1.65 reads these same actor/controller/image owners for a labelled
stationary battle art view. It preserves the precise live stop and hidden
object state; texture12/appearance/initiative are not executed early.
[Rendering scope](BATTLE_RENDER.md), [validation](../reports/battle-render-0.1.65.md).

The real opening now creates formation150's actual enemy48 through
SetBtlEnemyParam on actor5, using the same BattleClass, persistent monster
definition, scene pool and pending encounter. It stops **before InitBtlStatus**,
source62831, at scheduled **frame4274 / Map300 / generation9 / game4**.
Last field instruction stays4238/common257/block11/payload406/opcode0x50,
packet `5001000001000101000201000301000401000501000600`, operands
`150,0,0,2,31,18,2`. The frame is unchanged because this advances inside the
same initializer. No synthetic encounter, whole InitBtl or combat is claimed.

## Authority and ordered behavior

Frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96 remains authority:
battle-core dependency2, battle_resolution sections4/8.19 and derive's existing
numeric enemy/equipment services. Image/controller/position ownership follows
the original delegated presentation source. Seven complete function ranges and
two retail assets are in [the source manifest](../reports/battle-enemy-source-manifest.json).
No new vector file or changed expected output is consumed.

1. Partially reset the original enemy actor again. Mark it present, allocate
   the next object from the same scene pool and bind its portable handle.
   Record present/active with visibility off, ID/side1/scriptID and raw position.
2. Reuse existing numeric monster derivation. A variable speed consumes the
   original single RNG draw; a fixed speed consumes none. Keep immutable monster
   ownership and original resistance/status/factor fields.
3. Formation flag bit1 selects model66/palette0 and sets state bit16. Otherwise
   read signed model/palette from the actual monster. Positive model_sub sets628;
   actor1c=model_sub-1. Initialize both actor controllers, preserving fields
   outside the exact source stores; set active-controller830=0.
4. SetBtlEnemyModel loads texture actorSlot*2+9+controller. A model<512 reads
   the exact monID_palette resource with no palette0 fallback; a model>=512
   reads fldchr(model-512) with the existing character palette fallback.
   Initialize the selected controller again. Animated models parse the real
   btlanm_sp.dat bank0/subentry, own its immutable parent and image list, set
  32x48, and associate the existing shared global transform seam. Static models
   use original logical image dimensions. Preserve the original834=0/838=-1,
   controller flag18 clear, object/controller priority1 and reserved texture bind.
5. Copy the selected controller to the same scene object. Share immutable parent
   data; allocate an independent native texture-binding vector. CopyAnimeData
   resets draw/exec work but preserves destination flag18. Original ARM address
   aliases in actor controller images are normalized to zero; parsed buffers
   and binding lists have explicit native owners. Scalar initialization stores,
   counts, flags, boxes and priority are represented in the actor image.
6. Add half the model box to raw position using original float32 conversion /
   addition / truncation toward zero. Do not move the scene object's position
   yet: original initialization changes actor63c/640, which later placement reads.
7. Formation flag bit0 makes a reserve: HP0/result bit26/KO, hidden static draw
   or animated sequence9, excluded from BC7e00. Otherwise increment enemy count
   inside SetBtlEnemyParam. Apply real monster hand IDs/types/mode, retaining
   cached item definitions as portable handles in BC8198/81a0.
8. Visit automatic timed-status bits0..17 after equipment. Any set bit is an
   explicit SetMagicStatus(bit,10) boundary until its native callee is implemented.
   Actual enemy48's automatic mask is0, so original execution makes no call.

## Proven actual state

Actor5/enemy48 owns object30/handle31 after Sol's object31. It is level2,
HP43/MP5, speed11 fixed, model532 → fldchr20_0.png/palette0, model_sub3 →
btlanm_sp.dat entry2 (17 frames/18 sequences). Texture19 is valid; controller0
and copied object have independent binding lists sharing the same parsed parent,
sequence0/phase0/rate1, exec/draw enabled, box32x48/priority1. Controller1 has
been initialized without loading an image. Raw140,116 becomes center156,140.
Hands20/0, types2/0, hand mask1; BC8198=portable item20 handle21,81a0=0.
BC7e00=1 and player count7dfc=1. Actor834 remains0, as original enemy setup.

Sol and the enemy scene objects remain invisible until AppearBtlCharacter.
Only actors0/5 are present; other11 remain absent. No battle RNG draw or
animation execution occurs on this real path. The same21 members, actual
formation/script1000, field roots/events/actors/banks/wallets/inventory,
scene menus/bsc.dat and captured Map300 raster survive. Object pool owns31/30
with30 free; separate animation/effect/particle pools remain full1024/256/512.
Retry cannot mutate, tick, reallocate, reload or repeat either actor setup.

## Evidence and remaining scope

288 literal original-source branch/center projections cover positive/negative
positions, odd/even static extents, animated extents, reserve and model-override
flags. Two grouped retail/guard contracts cover actual enemy48, copied parent /
binding ownership, preserved controller words, no monster palette fallback,
automatic-status order and selective texture release. These remain separate
from ARM gameplay vectors; whole SetBtlEnemyParam/InitBtl ARM execution is not
claimed. Battle2,405/0/1,632 and field920/0/3,085 remain unchanged; all150 actions
are pending. [Validation](../reports/battle-enemy-0.1.64.md).

Alternate enemy-controller color/visibility transfer remains explicit. A static
converted PNG without original logical metadata also stops explicitly rather
than using padded pixel dimensions. Neither occurs in the live enemy48 call.
The existing sharedSizes marker denotes a deferred original global transform
association; complete battle transform/drawing execution is not claimed.

Next is ordinary native InitBtlStatus from the frozen initiative/escape contract.
Then retain original background/script1000/appearance/start-ATB/BGM ordering.
No genuinely new Opus question is identified. Field return must rebuild every
event script through init_reload.
