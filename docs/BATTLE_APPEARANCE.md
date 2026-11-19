# Native character appearance on the real opening (0.1.68)

## Battle-script player model

HIGH: BattleScriptExec opcode `0x38` replaces the selected party member's
appearance override, refreshes the player model and then its wait animation.
Model zero disables the override; invalid selections and enemy actors do
nothing. The opcode does not test actor presence or consume RNG
(`libjniproxy.so_new.c:75067`; ARM `bsc_oracle.py`, loader calls stubbed).
Missing persistent or live presentation owners remain explicit boundaries.

On a copied Map 1327 entry save, the runtime executes all four original model
operations at frame 753071, then returns to field mode at 753090. The next
observed stop is field effect cleanup at 755147. This continuation is not an
exact replay of the original battle snapshot.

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

The actual formation150 initializer now executes AppearBtlCharacter in original
order after background12, field-element reset and the absent script1000 init
hook. Retain **frame4274 / Map300 / generation9 / game4 before CheckEnemyPosition**,
source62862. Last field request remains4238/common257/block11/payload406/op50,
packet5001000001000101000201000301000401000501000600, operands150,0,0,2,31,18,2.
No independent scene, extra tick, acknowledged unsupported opcode or early main
script is introduced. Gameplay authority remains FFOracle0.13.0/35d1207.

## Original ordered work

Party slots are scanned up to the original five-slot count, preserving holes.
Back-attack bit2 flips every present party actor's row using `~row & 1`.
The current32-byte action-stack cell is cleared, signed depth decremented and,
when old depth<1, action-active cleared. A queued byte still set **after** the
clear is cleared and BC+6ce8 decremented with32-bit wrapping. Negative depth-1
aliases flag bytes504..506; this source quirk is preserved. Image bounds are an
explicit native guard, not an original recovery rule.

Each party actor then clears638, selects its original wait pose, resets status
display and computes home x. Edition0 uses400/front or412/back plus slot×12;
edition1 uses440/460 plus slot×8; other editions and side1 retain x. Original
home/current positions, facing and movement work now have a native object owner.
They remain separate from actor BC coordinates. Standing ordinary starts set
current x=BC home+272 and create the original12-tick movement toward home, with
Confused home=slot×12+376 and result bit15; KO/Stone, start bit7, initiative or
state-bit10 conditions suppress the corresponding work. SetAnimeID resets phase
without changing animation rate/Exec. No movement/controller tick occurs here.

Enemy slots5–12 then pop their stack and receive their existing model-center
positions. Only a standing, static enemy without reserve state gets facing1 on
a preemptive start. Every present actor is next scanned for eighteen automatic
status bits and receives its original status palette. Finally the startup wait
is raised to at least5 and wait bits are ORed with6, preserving larger waits and
unrelated bits. Native progress cursors preserve the original party/enemy/status
order and prevent an explicit later boundary from repeating earlier stack work.

Wait-pose selection, facing/result bit15, suppression byte629, status-display
flags and neutral/KO palette paths are implemented. Nonzero actor-bound wait
effects, timed start statuses and remaining palette effects retain explicit
callee boundaries; they are not guessed or acknowledged. The actual encounter
has no such timed start bits or wait-effect owners. This milestone verifies its
whole appearance call and isolated supported leaves, not every possible roster.

## Actual retained state

Sol actor0/member0/object31 remains level3/HP71/MP21, model13/palette0/sub0,
texture14. Home/current are **400,80,0**, row0, facing1, wait pose0/clock0, no
movement. SetChrStatusNoDisp clears834 and505; the previous838=-1 survives.
Enemy48 actor5/object30 remains level2/HP43/MP5/SPD11, model532→fldchr20_0/sub2,
texture19; home/current **156,140,0**, facing0, clock0, no movement. Both action
depths are now-1. Wait time5/flags6, escape59/debt1/time90/start26/phase0 and zero
RNG are proven. Actual objects remain hidden: this function positions actors
but does not change the original scene visibility flag. Scene reveal belongs
to later initialization/update work and must not be inserted here.

Both models/images, background12, pool order31/30, all21 persistent members,
field event roots,33 local events, banks and300 gil remain owned. Retained retry
does not move/rebind/reset clocks, repeat palettes or pop stacks again. The
labelled stationary battle preview reads actual placement/facing now; B still
shows the captured real Map300 scene. Painting does not advance gameplay.

## Evidence and next work

The [source/spec manifest](../reports/battle-appearance-source-manifest.json)
pins six original functions and committed FFOracle start.py from the existing
0.13.0 checkpoint. Five grouped native source/stack/placement/wait/resume checks
cover complete BC preservation, row/edition/Confusion/initiative/movement cases,
static versus animated enemies, clocks, explicit missing-owner/status boundaries
and retries. Live lifecycle/render checks prove integration. No new ARM vector
is generated, no expected output changes, and no whole-action promotion occurs.
Battle inventory2,405/0/1,632; field920/0/3,085; all150 actions remain pending.

[Validation](../reports/battle-appearance-0.1.68.md),
[complete frozen pins](../reports/battle-appearance-fixtures.json).
Next recommended is original enemy-row calculation and initial ATB setup in
order. BGM, initializer tail, scene reveal/Exec, formation main and combat follow
later. These use the existing FFOracle battle-core handoff; no new Opus blocker.
