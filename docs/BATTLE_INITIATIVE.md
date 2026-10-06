# Native battle initiative setup (0.1.66)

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

Historical0.1.67 continues through native background12, field-element reset and
script1000's absent initialization hook. Retain4274/Map300 before
AppearBtlCharacter; escape59/debt1/no RNG and all owners survive.
[Current scope](BATTLE_BACKGROUND.md). The0.1.66 boundary below is historical.

The real opening now runs `BattleClass::InitBtlStatus` after Sol and enemy48
creation, then the caller's ambush debt store. It retains **frame4274 / Map300 /
generation9 / game4 before battle background load**, original source62835–62838.
Last field request remains4238/common257/block11/payload406/opcode0x50, packet
5001000001000101000201000301000401000501000600, operands150,0,0,2,31,18,2.
This is the same real scene and pending formation150, not an independent fixture.

## Routine and ownership

`src/battle_initiative.cpp` scans present enemies5–12 and party slots0–4 in
original indexed order. It averages signed32 levels, counts KO/Stone actors,
preserves holes and floors each average to1. Enemy class word+a4 suppresses the
initiative roll. Low four start-flag bits also suppress it; escape-forbidden bit4
alone does not. Otherwise use the shared GetRand source with the original256,
256 and100 divisors, thresholds, strict comparisons and first-success break.
Preemptive/sneak/back flags preserve unrelated bits. Sneak/back cancellation
reads modifiers+158/+15c from the persistent member bound at actor+8.

Native member handles resolve into the same persistent roster. An absent member
on that dereference path is explicit unsupported ownership; it never defaults
to a zero modifier. Forced encounters do not dereference members. Malformed
nonbinary presence and a party count beyond five also stop explicitly. Those
are native guards, not claims of original error recovery.

Escape hold frames are signed-truncating time_unit × clamp((enemyAverage<<8)/
partyAverage,64,512)/256. Level sums, shift and product wrap to signed32 without
host undefined overflow. Only BC+7de8 and+7e88 can change in InitBtlStatus;
all actors, members, resources, pools, phase, escape count and other words remain
owned and untouched. The separate caller then copies enemy count+7e00 to debt
+7e80 only when flags&6. Final phase initialization at source62869 remains later.

Live Sol level3/enemy48 level2/time90/startflags26 yield **escape_frames59** and
**enemy_turns1**, with **zero RNG draws**. Original phase0/escape_count0 remain.
Both live object visibilities are still off and controller phases stay0.
Texture12 is still uninstalled: UI-owned battle art remains read-only. No
script1000, appearance, position finalization, SetStartATB, BGM reservation,
initializer tail, combat tick or field return is acknowledged.

## Authority and evidence

Frozen FFOracle0.13.0 commit35d1207868f7ef3b072d0d529b5b08a56b4bdb96 remains
authority. Consume battle-core handoff and canonical battle_resolution§8.10.2/
§8.19, plus committed `ffd/battle/escape.py`; do not use the changing sibling
working tree. The source manifest pins InitBtlStatus and the entire InitBtl caller
against the existing original decompile. No Opus research is duplicated.

Nine existing ARM `driver:init` records are used as **isolated leaf evidence**:
flags, escape frames, RNG count, all actor/member images and unrelated BC-byte
preservation. Full action auxiliary hooks/presentation/queues are not replayed,
so all150 whole-action vectors remain pending. Two grouped native checks cover
roll boundaries, cancellation order, forced/boss guards, holes/statuses, signed
arithmetic, empty averages, missing owners and complete-image preservation.
The real lifecycle regression proves ordering, exact state and unchanged retry.
No new vector family or changed expectation. Gameplay inventories stay
battle2,405/0/1,632 and field920/0/3,085 across17 transports.

[Validation and reproduction](../reports/battle-initiative-0.1.66.md),
[frozen pins](../reports/battle-initiative-fixtures.json).
Next is ordinary native background ownership and script1000/appearance setup
in original order. No new semantic question for Opus.
