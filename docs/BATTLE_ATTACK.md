# Native pending attack and combat effects (0.1.77)

The real New Game opening advances from frame4357/Map300/formation150 before
ChrActionExec to frame4369 before DamageActionExec. Enemy48/actor5 executes its
nested Attack1, selects actual Sol0 again, computes a pending -8 HP hit and plays
the retail sword motion2/4 and impact4/2. HP remains71 until the deferred damage
application runs. This is not a completed action or a playable battle yet.

## Native action and physical work

ChrActionExec traverses the existing pending table in original order, with shared
sequence, wait and actor-dependency gates. The current actor is bound during
dispatch and cleared after a normal completed pass. Unsupported calls retain it.
EneActionStart pushes Attack1 while incrementing the old parent's record; the
child's completion pops only the child and requests deferred damage. Parent18
remains at step1, pending slot5, depth0. The suspended enemy script remains at
saved/localPC6827, next packet0b01000000 (SELECT party0), last executed opcode64,
with38 completed instructions/4 popped prior frames.

The native physical leaves preserve signed word arithmetic, target selection,
weapon setup, critical/hit/damage/status random order and hit provenance. Exactly
136 existing physical ARM records now pass through the native replay adapter.
Expected outputs are unchanged. All150 whole-action vectors remain pending;
isolated native action tests supply presentation callbacks and do not promote
whole-action, scheduler or damage-application families.

The swing consumes four additional draws after the earlier TARGET draw: total5.
Sol result=0x19, pendingHP=-8, committedHP=0, hit provenance actor5/command1 and
hit flags0x101. Enemy HP43/MP5 and Sol HP71/MP21 remain unchanged. The live original
no-death flags remain1 for both combatants. Do not force a KO victory in this
scripted encounter.

## Effect and object ownership

BattleEffects uses the same FieldEffects controller/animation pools and actual
borrowed actor objects31/30. It prepares retail EFD/ANM/image resources and gives
the existing keyframe evaluator an immediate layer callback. Later layers see
earlier bound-object writes in the same tick, as pointer-based original anchors do.

First source/target animation layers bind the existing objects. Additional layers
allocate effect-owned animation controllers; their standalone active byte is zero,
so EFD evaluation owns their clocks. Weapon20's actual image2/palette0, motion1,
impact3 and variant0 fields determine the reached resources. The original weapon
animation allowlist is read from boot_data section12.

Shared texture references use the original packed key, ascending first-free slot,
increment-on-lookup and release-on-last-reference rules within35..511. Borrowed
actor animation images are not released. Completion evaluates at elapsed time,
then increments and releases at duration. The live two controllers each execute
10 times; both temporary animations/images release by frame4368. Actor textures14
and19 and object ownership survive. EFD key flip8 is preserved; original
CalcFlipMatrix maps values outside1..7 to identity.

Bound objects receive position, zero Z, color, rotation, scale, visibility, sequence,
animation phase and flip in original order. Visible type3 keys update the cached
draw transform immediately. Generic object movement caches before interpolation,
reaches the endpoint while still moving and clears movement on the following tick.

IsPlaying scans active controllers with byte1c clear and flag3c bit0 clear; it does
not infer completion from elapsed time. Original event-layer sound reservations
and screen-color output run after the manager pass. ReserveSE2 has its independent
secondary owner and preserves primary menu sounds. Audio playback is still absent.

The desktop effect raster draws original animation parts through the EFD transform
stream and merges effect priorities with actor priorities. It remains a desktop
presentation seam, not Android pixel-equivalence evidence. Nested/special-number/
character-bank effects, unsupported blend/variant paths and nonunit bound-actor
transforms remain explicit boundaries. Required damage numbers are next.

## Exact retained state

Frame4369, Map300, generation9, game4, phase2, scheduler driverstage0 before
DamageActionExec; damage bytes7db0/1=1/1. Parent18/step1, pending1/slot5,
sharedsequence3. No event instruction was skipped or acknowledged to advance.
Main84 frames/groups,85 gate calls; scene counter95; scheduler passes11.
Actor embedded clocks19/1, object executions85/85; enemy template clock0.
Battle RNG5. Sol's position400,80 and enemy's156,140 survive; enemy flip8.
All21 persistent members, actual tables, Map300 scene/event roots and wallets300/0
remain owned. Last field request is common257/block11/payload406/op0x50 at4238.

Next implementation: DamageActionExec, damage presentation, ReflectionDamage and
required action cleanup, followed by script0x0b and the real player-turn corridor.
This uses the existing FFOracle contract and is not an Opus research blocker.

[Validation](../reports/battle-attack-0.1.77.md),
[frozen inputs](../reports/battle-attack-fixtures.json).
