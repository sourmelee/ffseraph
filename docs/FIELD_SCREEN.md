# Native shake, fade and flash controllers - 0.1.49

Frozen FFOracle35d1207868f7ef3b072d0d529b5b08a56b4bdb96/0.13.0 authority:
canonical events.md "Fade, flash and shake", ffd/field/screen.py, field_screen300.
The committed tools/event_oracle.py helper answers are separately frozen for
portable presentation seams; no newer sibling changes are consumed.

## Native setup and per-frame behavior

Opcode0x2c ScriptShake reads14 base bytes then the target ID list. Mode/wave,
amplitudes/flags/IDs/count are unsigned bytes; duration/periods are signed BE16.
Original c114615..114675 writes existing da70..daaf work, retaining phase word3
and stale word15. It resets elapsed/offsets/actor masks, selects first matching
actor slot bits, and cancels the wait byte for duration0. Missing IDs add no bit.
MoveScript requests kind14 only when the resulting wait word12 is1.

MoveShake uses signed32 wrapping math, phase modulo INT32_MAX, rising/steady/
decaying amplitudes, signed period remainders and offsets halved toward0.
Triangle/sine/parabola/random waves and invalid-wave offset halving follow the
contract. Rising duration completion becomes steady with duration0; other modes
clear all16 words and state=-1. Completion occurs on the(duration+1)th tick and
queues type15 for the next event pass. Zero-duration rising/decaying clear without
a trigger; steady continues indefinitely. Queue overflow drops with a diagnostic.

Presentation sine/parabola and the single game random stream are explicit
FieldShakeHelpers providers. The portable vectors prescribe synthetic table
answers and a recorded GetRand stream; native replay verifies every helper call
and draw count. The live opening uses only triangle wave0, requiring no helper.
Other live waves stop if their original table/stream provider is absent; no
synthetic answers are attached to the story host.

The existing fade owner now also keeps flash color/counter. MoveFade runs flash
countdown in all states, clearing it with original fade-in completion and adding
flash_end13 at0. Original fade/flash/shake ordering and queue capacity are proven
by full vectors. Opcode0x2b flash setup remains a separate unsupported service.

## Integration and evidence

FieldMachine applies shake setup only with persistent screen work, supports the
non-consuming wait-kind14/type15 trigger, and refuses generic completion.
FieldSceneServices runs shake after message/sentence and before scroll/far;
fade follows view, matching the real frame corridor. InitInit's existing shake
reset remains the same owner and clears at every actual map transition.

All300 complete field_screen records pass native replay: all16 shake words,
all9 fade/flash words per tick, ordered/capacity-limited triggers, helper arguments,
RNG consumption and overflow diagnostics. Expected outputs remain unchanged.
Source SHA2566d146b25b19f0c67a900ecb2ec3436b4f25692c03d7f85d0bc94fbf32e125db4.
64 additional original MoveScript/ScriptShake setup cases use native helpers,
no stubs/NULL accesses; all field/actor mutation scope and20 result words checked.
Native tests compare work/target masks and typed wait, not the full17-word VM frame.
Fixture SHA256c979393851bfebb1a155b45a80d0b4a056b7a7232236d472004e2aaaed236236.
One grouped boundary case verifies retained ownership, duration0, completion
latency/non-consumption, missing helper atomic refusal and truncated packets.
365 checks are separate from the full inventory, not added to a unique total.

The actual2618 packet starts steady triangle X amplitude4/period6, Y0/period2,
duration0/flags7. Wait cancels; its first tail has phase1/offset2,0. After explicit
inputs3000/3200 the real story requests Map1 at3205/loading3206, then Map300 at
3371/loading3372 (load300,0,1,2,0,0). Original InitInit resets shake on both loads.
Retain3436/Map300/event5/block9/payload4834/opcode0x68:
680004000430313031, NPC0 four commands30/31/30/31. First jump is unsupported
before queue/actor commit. Ordinary native actor implementation, no Opus blocker.
[Reproducible report](../reports/screen-0.1.49.md).
