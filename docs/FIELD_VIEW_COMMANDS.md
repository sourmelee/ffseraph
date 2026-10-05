# Live camera and immediate map-view commands — 0.1.39

Current0.1.46: the real Map1 event pass executes map flags, actor19 offsetX16,
camera selection, teleport66,80 and14 upward commands. Retain2255/common280/
block6/payload18693/opcode0x3d before item418 stock lookup; the2255 tail has not
run. [Camera offsets](FIELD_CAMERA_OFFSETS.md) and
[validation](../reports/camera-offset-0.1.46.md) give exact evidence and hashes.

Current0.1.40: the live actor8 queue is initialized; the opening retains833/Map101/
event10/block7/payload3484/opcode0x69. See [actor command ownership](FIELD_ACTOR_COMMANDS.md).
The previous checkpoint details below remain historical.

These operations continue the real opening at frame833 in Map101. They update
existing scene ownership without replacing the map or advancing a frame tail.

- `0x1b`: resolve an unsigned-byte actor ID, or signed work-bank2 value when
  packet byte1 bit0 is set. Scan literal IDs in slot order, including indirect-1.
  If found, copy actor word20 into the canonical look slot; if absent, complete
  without change. The selected slot is independent of player/control ownership.
- `0x43`: clamp the unsigned angle to constants0x9a/0x9b. For the supported
  duration0 path, store previous/current/target and zero elapsed/duration using
  existing selection-work indices12–16. IsObliqueActive is false, even when the
  packet requests waiting. Nonzero durations remain an explicit timing boundary.
- `0x64`: decode signed BE16 selector/value words. Selector bit6 maps to native
  flag0x200; value bit0x200 determines set/clear. Update the raw map flag word and
  its independent dc33 mirror. Other defined selector bits remain unsupported;
  upper six unused bits are ignored as in the original.

`FieldViewServices` borrows actors, map, look slot, selection work and constants.
Missing owners retain the service. It introduces no duplicate oblique or control
state. LoadMap initializes the look slot after InitPlayer and before InitScroll.
Raw map flags initialize to0 independently of serialized mirrors; dc33 initializes
false. In particular, `clampCamera` is dc32 and must not be overwritten by dc33.
The reference mirrors dc30/dc31 are unchanged by the supported flag operation.

Original source in `Decomp/Functions/libjniproxy_c.c`: MoveScript0x1b126106,
SetLookChara106636, MoveScript0x43126564, SetOblique113004,
IsObliqueActive110963, MoveScript0x64126746, and LoadMapInfo106317.
The map selector table is at original ELF VA0x319524. The new ARM exporter
executes the actual packet and native helpers without prescribed callees.

The live sequence now selects actor8/slot7 at payload3437, sets angle70 immediately
at3441, clears flag0x200/dc33 at3447, and executes the already-supported no-wait
fade at3453. It retains **event10/block6/payload3464/opcode0x68**, bytes
`680804000e0000000000000000000000000000`. Actor6 remains hidden at z64;
player125 stays the control/trigger actor. No destination frame tail has run.

Next0x68 installs actor8's command sequence and is ordinary Astra implementation.
The subsequent0x69 wait must consume Opus's event-VM timing contract rather than
duplicate its scheduler research. That contract was found as a newer uncommitted
delivery; freeze it and its vectors separately before intake, after this milestone.
No camera drawing, timed oblique, general map flags or actor command progression
is claimed here. See [validation](../reports/field-view-0.1.39.md).
