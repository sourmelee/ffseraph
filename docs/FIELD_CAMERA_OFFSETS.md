# Native map flags and actor camera offsets - 0.1.46

Original source: Decomp/Functions/libjniproxy_c.c MoveScript126746..126821
(0x64),126242..126258 (0x22/0x23), GetScrollPosX117063 and GetScrollPosY.
LoadMapInfo106506 initializes dc33/dc34/dc35 to0, dc36 to1. The source/table
maps selectorbit6 to raw flag0x200/mirror dc33 and bit8 to0x1000/dc34.
Selected entries update in ascending index order, replacing only their raw bit
and mirror. Unselected mirrors need not agree with raw bits and are preserved.
Ignored selectorbits10..15 retain their original no-op behavior. Other defined
owners refuse before any supported entry mutates; those phases are not no-ops.

Offset packets are opcode, unsigned byte eventID, signed BE16 pixels. Original
GetCharaOfEventID selects the first matching slot.0x22 writes actor+0x34 (word13),
0x23 writes+0x38 (word14). No position, action, queue, image, animation, palette,
trigger or field word changes. Missing actor returns after an original diagnostic;
native caller preserves actors and advances. Generic service completion refuses
until persistent actor ownership applies the operation.

GetScrollPosX/Y use actor pixel centers+0x54/+0x58, and add offsets+0x34/+0x38
only when mirror dc34 is set. This corrects the live host's previously unused
word8/9 offset inputs; earlier corridor had dc34 clear. Standalone camera math
already matched the original and is reused. Serialized map mirrors remain distinct.

128 original flag cases preserve all other field memory/script result;128 offset
cases preserve all other words and compare256 native camera returns with mirror
on/off, clamp/parallax/frozen layers, signed offsets and first-slot selection.
No helper stubs, clean NULL guards. Grouped malformed/missing-owner/mixed-selector
checks remain separate; no whole-frame/scheduler parity is inferred.

Live Map1 at2255:6401401000 clears0x200/dc33 and sets0x1000/dc34. Event14 executes
22130010 (actor19 offsetX16),1b0013 (look actor19),200f00130042500000 (tile66,80/
layer0/direction0),4346000001 and the flag packet, then starts14 up steps and waits.
Actor19 remains on its actual slot10/parent0/image-slot3; state4/owner14/queue1/14/
elapsed0. Parallel common0x118 then stops before the item418 stock query at block6.
The2255 frame tail has not run. No synthetic camera actor or destination scene.
[Validation](../reports/camera-offset-0.1.46.md).
