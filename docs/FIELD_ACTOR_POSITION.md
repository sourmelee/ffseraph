# Scripted actor position — 0.1.38

Current0.1.39 adds [view commands](FIELD_VIEW_COMMANDS.md), reaching frame833,
event10/block6/payload3464/opcode0x68. The0.1.38 stopping point below is historical;
position semantics and its ARM fixture are unchanged.

Opcode0x20 updates an existing actor through the live field registry and the
loaded map's dimensions. The opening's packet `201000060000000002` requests
actor6 elevation2 tiles. It runs after Map101 entry at832 and visibility at833;
it does not instantiate another map or actor.

## Packet and original behavior

The nine bytes are opcode, update mask, indirect mask, target, layer, x, y,
direction and elevation in tiles. Each of the six operands is an unsigned byte
unless its indirect bit0–5 selects a signed32 value from work bank2. Indices
32–255 therefore use the existing verified work/page aliases. Update bits0–4
select layer/x/y/direction/elevation; unused mask bits have no effect.

Unselected fields come from the existing actor, including moveDirection rather
than look/facing. Preserved elevation is divided by32 with truncation toward
zero. Even when only elevation changes, the helper always:

1. Clamps x/y to the map dimensions, including coordinates selected from the actor.
2. Recenters pixel coordinates as `(tile << 5) | 16`, with32-bit wrap, and derives
   tile coordinates from the resulting signed pixels divided by32.
3. Stores elevation as `zTile << 5` and repacks the origin using raw OR shifts:
   `x | y<<8 | layer<<20 | zTile<<16`, without masks.
4. Writes moveDirection and table-derived facing. Unless flag0x100 locks look,
   it moves old look into previousLook and writes the new facing into look.

The helper preserves all other actor words, including action/state, elapsed time,
commands, visibility and appearance. It neither executes a movement command nor
changes animation, image/resource ownership or palette controllers. Elevation
can be quantized when its update bit is clear: old pixel elevation-33 becomes-32.

Lookup scans all64 literal actor IDs and takes the first match. Unlike0x21's
byte-only target, an indirect0x20 target may be-1 and match an unused slot.
The original has no missing-actor guard and dereferences NULL on a miss. FFSeraph
retains an explicit unsupported boundary before mutation in that case. It also
refuses nonpositive map dimensions and directions outside the verified0–7 table;
these safety guards are not claims about original invalid-input behavior.

Original source: `Decomp/Functions/libjniproxy_c.c`, MoveScript0x20 at126156,
GetCharaOfEventID at102503, five-operand SetCharaPosition at102847, and
CompressPosition at120489. The binary and fixture digests are pinned in the report.

## Runtime ownership and stopping point

The VM decodes and retains resolved operands as a service. Generic acknowledgement
refuses it. `applyPositionService` requires the actor registry and map, then advances
the PC only after a successful mutation. `FieldEventLoop` borrows the actual map
owned by `FieldStoryRuntime`; hosts without either owner retain the request.

After the live packet, actor6 remains hidden with flags18442 and state2. It has
layer0, tile0,21, pixel16,688, elevation64, packed origin0x21500 and direction/facing3.
Its image-info1/image77 and animation parent11/sequence4 remain owned.

The next retained instruction is frame833, Map101 event10/block2/payload3437,
opcode0x1b, packet `1b0008`. It selects actor8 as the look/camera target. Original
source defines the selection; it is ordinary Astra implementation work, not an
Opus research question. No destination frame tail, elevated-actor motor integration,
camera selection or rendered/playable Map101 is claimed by this checkpoint.

Tests replay native ARM MoveScript with lookup, math, position and packing helpers.
The live opening test retains all previous transition ownership checks and extends
through the actual elevation packet. The older visibility suite uses an unknown
opcode0xff sentinel so its boundary test stays independent of position support.
Reproduction, exact counts, evidence limits and hashes:
[actor-position-0.1.38.md](../reports/actor-position-0.1.38.md).
