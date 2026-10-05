# Original stationary actor jumps - 0.1.50

The actual Map300/event5 packet680004000430313031 starts two stationary jumps
on NPC0/slot1, owner5. Commands30/32 start action4;31/33 are action0 end markers.
The implementation retains the original actor, queue, controller and resource
owners. It does not replace the scene or advance an unsupported instruction.

## Source and ARM scope

Original libjniproxy_c.c: SetCharaCommand103118, SetNextCharaCommand103208,
SetCharaAction105339, GetAfterPositionOfJump106084, MoveCharaAction103595,
MoveCharaActionOfJump104527 and GameClass::GetParabolaY143836. The command table
at ELF offset0x318d40 assigns action4 to30/32 and action0 to31/33.

An immediate end marker after jump start proves zero XYZ deltas and zero turns.
Native setup restores temporary speeds, preserves direction/flags/frequency,
uses CalcCharaAnimeSpeed, selects the original idle-direction animation and
writes height c5a (command32 uses0). The motor increments elapsed, applies the
difference of original signed32 parabola samples, updates cell/layer and animation,
then snaps final Z to32-pixel alignment with original negative handling.
GetParabolaY wraps each multiplication/addition and truncates signed division;
span0 returns-1. This arithmetic helper executes natively in the ARM fixture.

While leaving jump4, SetNextCharaCommand skips known nonzero action rows before
processing action0 properties. Original frequency waits still apply. End markers
can chain to the following jump inside the same call. Type20 actor completion is
a next-frame producer; clearing the event owner is a later actor tick.

[ARM scope](../reports/actor-jump-arm.json):192 direct setup/motor records plus
64 paired queues compare all50 actor words, animation sequence/float phase/rate,
command storage and completion triggers. All original helpers execute, including
GetParabolaY; no prescribed results, NULL hits or stubs. One grouped native case
checks missing/moving/turning markers and collision refusals before owner mutation,
plus queue teardown and zero-span sentinel. Whole event scheduler parity is not
claimed by isolated actor evidence.

Moving/turning jumps, wrap/layer changes, and the collidable zero-delta pass check
remain explicit unsupported paths. The actual NPC0 has collision disabled, so the
original pass check bypass applies. No guessed collision result is attached.

## Real story result

First tail3436 has duration14/height16/z4; first jump ends3449, second3463, both
at13,24/pixels432,784/z0. Owner releases3465, and event5 resumes3466 after0x69.
Inputs3600/3800 continue actual dialogue. Retain3817/Map300/event5/block16/
payload4902/opcode0x6c, packet6c003c00140000: original name entry60/20/member0/
option0. Menu mode0x30003 and its actual name ownership are the next implementation
step, already covered by the dialog/source handoff. No new Opus research question.

Player125 remains member0/1,2/direction0, hidden with collision disabled. Real
actors125/0/1/2,33 event entries,65 shadows, resource images111/112, initial party,
bag0/stock418=0 and wallets300,0 persist. No battle or3817 frame tail.
[Validation and pins](../reports/actor-jump-0.1.50.md).
