# Native enemy rows and initial battle timing (0.1.69)

Current0.1.76 executes actual TARGET2 and enemy Attack1 request, retaining4357
before ChrActionExec. See [current request scope](BATTLE_ACTION_REQUEST.md).
Earlier checkpoints below remain historical.

Historical0.1.75 continues the actual opening through its first enemy turn, retaining
4356/Map300 atPC6821 TARGET02. See [current turn scope](BATTLE_TURN.md).
The checkpoint described below remains historical.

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

The same actual formation150 InitBtl now executes CheckEnemyPosition and
SetStartATB after AppearBtlCharacter. Retain **frame4274 / Map300 / generation9 /
game4 before ReserveBGM**, source62864. Last field source remains4238/common257/
block11/payload406/op50, packet5001000001000101000201000301000401000501000600,
operands150,0,0,2,31,18,2. No extra frame or synthetic encounter is introduced.

## Original row calculation

Present living enemies5..12 use their actual bound model boxes and actor home
coordinates. Stone/KO/absent actors retain their old rows; party rows are not
touched. A monster is back row when a living monster has a greater truncated
right edge and their truncated vertical bands overlap with the original strict
one-pixel margin. Each top uses its own model height; **both lower edges use
the outer monster's height**. This asymmetric quirk is preserved. Geometry is
float32, with signed truncation toward zero. Native missing owners or
unrepresentable conversions are explicit guards, not fabricated boxes/rows.

This isolated geometry is source-derived and reconciled with committed
ffd/battle/action.py. It is not newly ARM-verified or whole-action coverage.

## Original timing and status order

InitBaseTimer averages raw SPD of present indexed party slots, including
Stone/KO and holes. Signed32 sums wrap; the average is clamped to at least1.
SetStartATB visits present actors0..12 in order. Each first runs InitATBWait:

1. Result bit24 with control word7df0 bit9 skips the entire reset.
2. Boost-A turns decrement; expiry clears its counter/value/flag, then calls
   ClsWaitEffect before computing the new threshold.
3. Clear gauge and result bits19..21. Threshold is max(1, signed32(delay percent
   times CalcMyTimer)/100), then delay resets to100. INT/MND turn boosts expire.
4. Confusion decrements and expires; an idle living actor requests original
   SetStartAction(0x10,true). Re-read status after that call, then expire Berserk.

CalcMyTimer reuses the existing native stat leaf, now compared against eight
frozen ARM records. It includes SPD boosts, signed products/truncation/clamps.

For living actors, start bit0 takes precedence: party gauge full, nonparty
threshold doubled. Otherwise bit1 gives side1 a full gauge and leaves others
empty. Otherwise gauge is signed32(threshold times Rand(8))/24, one draw per
living present actor in indexed order. Bit2 alone follows this ordinary branch;
the formation flip happens elsewhere. Stone/KO reset their timing but do not roll.

Native work cursors retain the exact actor and effect/action stage if an
ownership callee is unsupported, so retries do not repeat decrements, thresholds,
earlier actors or RNG. The live roster needs neither callee. Production supplies
no dummy handler. The fixture adapter records precisely the two hooks stubbed
by FFOracle's isolated timing oracle; their actual effect/action lifecycle stays
an explicit gameplay boundary. No full scheduler is claimed.

## Actual encounter and retained ownership

Sol actor0/member0/object31 has SPD12, row0, **gauge0 / threshold1440**.
Enemy48 actor5/object30 has SPD11, front row0, **gauge1568 / threshold1568**.
Base12, delay percentages100/100 and forced start26 prove the sneak attack.
Battle RNG draws remain0. Escape59/debt1/time90/phase0/escape_count0,
wait5/flags6, stacks-1, Sol400,80/facing1 and enemy156,140/facing0 survive.

Both live scene objects stay hidden. All21 persistent members, actual tables,
script1000/menu/model/image/background12 owners, used objects31,30 and free
allocator pools survive. The Map300 event root/33 events, actors, banks,
wallet300/0 and inventory survive. Neither rendering nor retries advance
animation, movement, actors, wait, phase or field events. The labelled stationary
art preview and B-key retained field view remain available; stop reports now
include the actual timing values. No premature visibility, BGM, initializer
tail, manager Exec, formation main script, combat or field return is claimed.
No event script may survive the future battle-return reload.

## Authority and validation

Gameplay remains pinned to FFOracle0.13.0 commit
35d1207868f7ef3b072d0d529b5b08a56b4bdb96, battle-core handoff and canonical
battle_resolution sections8.5/8.19. Consume three committed executable specs
(scheduler.py, status.py, action.py), never the moving sibling tree. Five
original function slices and those models are hashed in the
[source manifest](../reports/battle-timing-source-manifest.json).

The existing unchanged battle_oracle vectors now genuinely satisfy their
isolated native contract: startatb12, basetimer6, atbwait12, timer8. Compare full
BattleClass/actor images, member and unrelated ownership, target lists,
last-attacker handles, return values, RNG use and ordered hooks. Four grouped
row/initiative/expiry/resume contracts are separate source/native evidence.
All150 whole actions remain pending. No new vector family/file or expectation
is imported/changed. Current measured battle inventory2,443/0/1,594 and
field920/0/3,085 with17 transports. Whole InitBtl and scheduler remain pending.

See [reproducible validation](../reports/battle-timing-0.1.69.md) and
[all frozen hashes](../reports/battle-timing-fixtures.json).
Next recommended: ReserveBGM and remaining InitBtl tail/manager execution, then
the original scene phases. This is ordinary native implementation, no new Opus
question. Alternatives remain effect-variant parser correction or original
battle UI; user chooses before another milestone.
