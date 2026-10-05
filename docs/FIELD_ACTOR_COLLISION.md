# Native actor collision flag - 0.1.48

MoveScript0x24 decodes unsigned byte eventID and boolean(nonzero byte). It calls
GetCharaOfEventID and SetCharaFlags(actor,0x40,on). Original source
Decomp/Functions/libjniproxy_c.c c126253..126264, shared boolean path c126231..235,
SetCharaFlags c102831. First matching actor wins; missing ID produces a diagnostic
and returns without changes. It does not invert the packet into a passability
value: nonzero ENABLES collision bit0x40, zero clears it.

Native FieldActors::setCollisionEnabled changes only that bit. Queue, action,
position, image, animation, visibility, palette and other actors are preserved.
FieldMachine retains the service until the persistent actor owner applies it;
generic acknowledgement and missing-registry hosts cannot advance the PC.
The existing original-backed fieldMovePass consumes the bit: collision checks
require all0xc40 bits; clearing0x40 bypasses map/bounds lookup. Re-enabling it
restores the checks. It does not hide the actor or change occupancy bit0x800.

64 original MoveScript ARM cases run native GetCharaOfEventID/SetCharaFlags,
checking all64 actors, other field memory and script-result words. IDs0/6/125/255,
byte0/1/128/255, first/middle/last/missing targets, duplicates and free-slot
sentinel are covered. Only missing-target diagnostics use a prescribed service;
no actor helper stubs and no NULL accesses. Expected output fixture is frozen:
01cc4526bca31176d2164c1a219270bb716a4269354d00febebcdbf8468fda98.
Two grouped native ownership/collision and VM-boundary tests are separate.
[ARM scope](../reports/field-actor-collision-arm.json).

The actual opening already hid player125 on entry to Map300. Its packet247d00
at2505/event3/block2/payload4431 clears collision0x40 and continues the same
story/event runtime. [Live validation](../reports/actor-collision-0.1.48.md)
records the exact next retained boundary and subsequent story state.
