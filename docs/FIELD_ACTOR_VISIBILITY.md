# Scripted actor visibility — 0.1.37

Current0.1.38 also executes [scripted position](FIELD_ACTOR_POSITION.md), reaching
event10/block2/payload3437/opcode0x1b at833. The0.1.37 boundary and evidence below
are historical; visibility semantics and the ARM fixture remain unchanged.

The live opening enters Map101 at frame832 through the established lifecycle.
At833, event10/block0/payload3423 (`21 06 00`) now hides actor6. The next packet,
`20 10 00 06 00 00 00 00 02`, remains unexecuted at block1/payload3427. Actor6
still has elevation0; no destination frame tail has run. No map rendering or
general movement integration is claimed by this milestone.

## Original behavior and ownership

Original `MoveScript` reads the actor ID as an unsigned byte. `GetCharaOfEventID`
scans all64 actor records in order and returns the first matching ID. There are
no aliases:125 and255 are literal IDs;255 does not mean the unused-slot ID-1.
For a match, `SetCharaFlags` sets/clears only actor word18 bit0x400 according to
whether the final packet byte is nonzero. A missing actor only emits a diagnostic
and returns, allowing script advancement without mutation.

Source: `Decomp/Functions/libjniproxy_c.c`, `GetCharaOfEventID` at102503,
`SetCharaFlags` at102831, opcode0x21 at126227, missing-actor diagnostic at127154;
script advancement at125330. The original binary digest is pinned in the report.

`FieldActors::setVisible` performs that mutation and updates the existing palette
target's active bit. It preserves the image-info slot, texture references, decoded
image, palette controller, animation controller, action, position and appearance
bit0x4000. It must not invoke `fieldActorHide`/`fieldActorAppear`, which implement
different appearance transitions and can change commands, animation and RNG state.
An unchanged appearance refresh therefore does not reveal a script-hidden actor.

`FieldEventLoop` executes the service against its actual persistent registry.
When the target is the control actor, it also updates `controlVisible`. This
connects earlier opening visibility packets to the actor/resource state. A known
registry may complete a missing-ID instruction; a host without that registry
retains NPC requests and keeps its preexisting logical control-only service.

## Evidence and next boundary

The exporter executes original ARM `MoveScript` with native lookup and flag
helpers, allowing only missing-ID diagnostic logging as a prescribed service.
It checks all64 actor records for unexpected writes. The64 replay records cover
IDs0/6/125/255, bytes0/1/128/255, first/middle/last/missing slots, duplicate IDs,
and a free-slot sentinel. Each row retains the native full50-word target result.
The C++ suite compares all64 records and checks palette/control mirrors through
the actual event loop. Three local cases exercise shared image/palette ownership,
appearance refresh and hosts without an actor registry. The existing live opening
test now validates both control visibility throughout the opening and actor6 at833.

After visibility, actor6 flags are18442 (`0x480a`), state2, animation sequence4,
image-info1/image77 with one owner; appearance bit0x4000 survives. The next opcode
0x20 requests elevation2 tiles with update-mask0x10, preserving layer/x/y/direction.
It is retained by the VM as an unsupported instruction rather than acknowledged.
Original source defines this path; the next implementation does not need a new
Opus contract. Opus's battle result/EndBattle research remains separate.

Reproduction, precise fixture hashes and logs:
[actor-visibility-0.1.37.md](../reports/actor-visibility-0.1.37.md).
