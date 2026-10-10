# Live counter and command-menu startup (0.1.79)

The real New Game encounter advances from4393/Map300 before CheckCounter to
4484 before SetBtlPlayerCommand. No synthetic actor, turn or command request is
inserted. Formation150, Sol0/member0/object31 and enemy48/slot5/object30 remain.
The first enemy action is complete; the command widget and usable player input
are the next implementation step. This is not a playable encounter claim.

## Native behavior

CheckCounter clears its global in-progress bit, resets prior counter modifiers
for present actors, then visits all13 slots in index order. It clears reaction
eligibility before invoking mode1 scripts; hook execution precedes passive
Counter. Status lock, side, physical-hit, persistent member and attacker guards
match the frozen contract. Passive RNG occurs before the final KO/Stone test.
A successful passive sets target/Attack/pass/type/damage-rate50, starts action10,
and requests the original Counter message. Script yield or passive success
returns early with the original remaining hit flags intact. A completed scan
clears visited hit flags, including absent slots, and the original global mask.
The scheduler now calls this service at its original stage11 and returns the
whole pass when it reports a reaction. Unsupported downstream actions stay explicit.

The actual first reaction has script id-1 and persistent Counter rate50. Its
one Rand(100) draw fails the probability test: combat RNG count5→6, no new action.
An isolated test uses a representative failing value75; it does not claim that
75 was the live raw RNG result. HP remains Sol63/enemy43. The number completes
its30 ticks in the actual corridor and releases five temporary animations;
texture2 and actor textures14/19 survive.

Original scheduler gauges continue. Sol reaches1440/1440, enters the menu queue
and receives result bit19. BattleMain pops exactly one entry at frame4480, then
StartBattleMenu binds that actual actor. The queue pop precedes initialization;
the same frame does not execute BattleMenuExec. Start clears only command work
474..4d3, fills the original selection arrays, clears original stance bits,
resets the eligible wait pose, reserves SE9 and initializes the existing six
empty list owners. No fresh battle scene is constructed. Song-effect cleanup
remains an explicit callee if encountered.

BattleMenuExec advances its original counter/soft-key/cooldown/four-call delay.
After that delay it checks eligibility and automatic mode, copies command flags,
reuses native SetBtlPlayerAbility, then checks the list again. IsAbilityUse uses
the original signed status/weapon masks and Focus limit. Duplicate entries,
sealed commands/state-bit17 override, unconditional Defend/Change enable flags,
and unrelated list tail bytes are preserved. The actual list is1,2,3,4 and all
four enable bytes are1. Execution retains before SetBtlPlayerCommand allocates
the selectable widget; subsequent menu/target/cancel handlers are not skipped.

## Exact retained state

Frame4484, Map300, generation9, game4, phase2; formation150. Menu active1,
state1, owner handle1/slot0, timer2, counter4; queue head/tail1/1, first cell0.
Sol HP63/MP21, result0x80000, hit flags0, both action stacks idle/depth-1.
Enemy HP43/MP5, result0x2000000. Sol/enemy positions400,80 and156,140; poses0,
clock phases4/85, flip0. Damage pending/committed0, no forced death or outcome.

Main199 completed frames,200 gates, scene counter210; scheduler111 passes,
stage0, no pending scheduler continuation. BSC cursor108121 after formation
monitor completion,961 instructions,97 popped frames, no live script frame.
Four effects played/four released; no temporary effect animations remain.
Persistent21 members,7 local/33 total field events and one event root survive.
Field provenance is still4238/common257/block11/payload406/op0x50 with operands
150,0,0,2,31,18,2. Battle execution has no field event/block/payload PC of its own.

## Evidence and limits

Frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96:
action.py CheckCounter, commands.py IsAbilityUse/CheckBattleMenuCommand and the
original source functions in the [pin manifest](../reports/battle-menu-fixtures.json).
Existing eight fixture files and three import manifests remain unchanged.
No new imports, expected-output changes or whole-family ARM promotions.

Six focused counter groups, three menu-start groups, a scheduler return-order
case and the real New Game test cover the implemented path. Earlier damage
regression now observes its original completed4393 prefix (before the following
monitor/counter pass); the new test owns the4484 boundary and read-only retry.
The latter distinguishes7 local events from33 total entries and observes the
actual nonzero Counter chance rather than assuming no passive ability.

Next: SetBtlPlayerCommand ownership/rendering, BattleMenuMain, target selection
and original SetCommand/charge/action flow. Existing contracts/source cover this;
there is no new Opus research question. Auto, populated-list restart, cancellation,
skills/items/target handlers and encounter completion remain explicit future work.
