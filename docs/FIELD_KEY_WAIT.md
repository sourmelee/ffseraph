# Opening keyboard wait — 0.1.30

Continuation0.1.31: the former748 boundary below now creates the Prologue title.
Event1 enters another key wait749. Third explicit input800 reaches opcode0x34 at
event1/block16/payload462. See `../reports/chapter-effect-0.1.31.md`; the keyboard
contract and its576 original ARM records remain unchanged.

Opcode0x67 starts wait2. It is a keyboard wait with a same-scene event-mode
request, not a map change. The original opening packet `67 00 00 03 1f` accepts
the low five script input bits and writes the match to global variable3.

With narration confirmation at533, the original logo is created at659 and its
wait15 releases at660. At697 event1/block10/payload417 enters the key wait. The
logo keeps running until input arrives. With explicit confirm at700, the script
resumes in that same pass, runs its fade wait, removes the logo through0x26 at737,
then reaches event4/block3/payload1212/opcode0x25 at748. This next effect is outside
the live player's7/72 binding; the request remains retained and unimplemented.

## Native contract

`FieldMachine::applyKeyService` advances the PC, stores the packed wait word and,
for a synchronous root, requests mode0x20100 with its root index. The caller must
provide an initialized0x2xxxx event context and keyboard state. Without those
services the instruction remains pending. Cross-scene mode changes stop explicitly;
generic service acknowledgement cannot skip the key wait. Parallel roots keep
the wait but do not request this synchronous mode change.

Each polling pass follows the original ordered keyboard table. Script alias bits
are ORed into the same held-state word immediately, so later table entries can
observe earlier writes. A type2 trigger is appended even when its mask is zero,
unless the shared32-entry queue is full. Every type2 trigger writes its masked
value to the packed bank/index, including zero and entries after an earlier match.
Completion is the OR of all nonzero matches. Thus a later zero may overwrite the
variable while an earlier hit still releases the wait. A released root executes
its next command in the same pass.

The desktop provider maps Enter/Space to the original confirm bit and arrows to
the original directional bits. Held input is refreshed each frame; focus loss
clears it. Sentence dismissal still uses a fresh confirmation edge. There is no
automatic logo acknowledgement. Snapshot `--key-tick` supplies an explicit second
input alongside the existing `--confirm-tick` narration input.

This is the keyboard-only path. Touch input and the special scenario7/map350
touch relocation are not implemented. Full scene initialization/transitions,
map rendering and fade/palette composition remain outside this inspection view.

## Evidence and validation

References in `../../Decomp/Functions/libjniproxy_c.c`:

| Routine | Source line | Evidence |
|---|---:|---|
| MoveScript, opcode0x67 |126836|wait2 packet and mode request fields|
| MoveEventScript |125332|PC, SetNextMode, SetWait and yield ordering|
| MoveWait |111819|type2 polling, variable writes and release|
| SetTriggerKeyPush |112188|ordered key table, alias writes and bounded trigger queue|
| SetNextMode / UpdateMode |99395 /99523|pending/current mode and parameter|
| IsUpdateNextSceneChange |99501|same high-word mode stays in the scene|

`tools/export_key_wait_arm.py` records512 original wait/poll/helper chains and64
original opcode packets from the pinned ARM64 binary, with the NULL guard enabled.
Wait cases cover all256 masks, mixed trigger types, empty and full queues, and
held-word alias feedback. Their variable destination is global3; packet vectors
also preserve arbitrary unsigned32-bit payloads. GetTouchInfo returns a supplied
zeroed touch object; overflow logging is the only other allowed external call.
Unexpected callees and NULL accesses fail export.

All576 records replay through native FieldMachine. Four additional tests cover
generic acknowledgement refusal, atomic cross-scene refusal, parallel mode
behavior and same-pass continuation:580 passing key-wait checks. Retail integration
also verifies697/700/737/748, variable3, actual script-driven pool/actor cleanup,
retained texture references and the next unsupported instruction location.

```powershell
./build.ps1 -Retail
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --tick 750 --snapshot build/diagnostics/opening-key-wait.png
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --key-tick 700 --tick 1000 --snapshot build/diagnostics/opening-after-logo.png
```

See `../reports/key-wait-0.1.30.md` and `../reports/field-key-wait-arm.json`.
Original fixture expectations and FFOracle files remain unchanged.
