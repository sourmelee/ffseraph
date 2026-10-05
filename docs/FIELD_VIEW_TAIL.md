# View tail and live second transition — 0.1.42

The actual opening continues past DungeonReset at833/Map101/common261/block13/
payload2591. No synthetic destination or unsupported acknowledgement is used.
Source/model authority: frozen FFOracle0.13.0 (`35d1207`), `vm_ops.py`0x5e and
canonical event/frame contract; source-defined view and resource functions below.

## Persistent game and view state

DungeonReset decodes four signed16-bit operands using the work-bank mask, clears
ten scratch words, and writes GameClass+25348..25354 in a,b,c,d order from the
packet's a,d,b,c order. The owner persists across field loads. Packet
`5e00ffff000000000000` sets[-1,0,0,0]. Twelve original portable cases check these
mutations, scratch outputs, preserved operand banks and script continuation.
All200 VM-op vectors remain pending full native-state replay.

ChangeViewMode sets next mode to(current!=1), without changing current mode.
SceneMain commits it after ModeMain; mode1 calls LoadMiniMap, mode0 calls the
original empty ReleaseMiniMap. Texture110 consequently survives that release
and unrelated character/resource disposals. It is replaced when the next minimap
is created. Source: ChangeViewMode112984; SceneMain97616; LoadMiniMap118719;
ReleaseMiniMap118733; CreateMiniMapImage112686; LoadChipAttribute106645.

## Native minimap

The field resource registry owns CPU pixels, logical/padded dimensions and wrap
flags, with texture110 represented in the existing palette registry. Creation
preserves palette controller work and manager references. The original palette
is count0xab/RGB0xac; entry0 alpha0, others255. Chip class is attribute A>>28,
mapped through constants0xb8. The first layer's tile grid repeats through the
power-of-two texture padding; an inactive/absent layer uses chip0. Layer0's wrap
flags determine texture wrapping. Map101 produces27x45 logical/32x64 padded pixels.

Twenty-four ARM cases run the original palette/class/tile/padding loops and capture
upload bytes/wrap arguments. Memory allocation and GPU texture methods are
prescribed platform seams, listed in the ARM report. This proves CPU output,
not native GPU rendering; the narration preview still uses its inspection backdrop.

## Far background

MoveFarScroll uses layer0 base minus previous presented position, including its
original map-width/height correction for large deltas. It accumulates signed32-bit
work0/1, then halves sequenceCount*constant0x98 for each further layer. Horizontal
period=width*factor; vertical=height*factor*2. Signed remainder retains negative
values; zero period retains the accumulator. Other work words are preserved.
The existing three bound animation clocks then advance. Source117769/117860.
128 ARM scalar cases cover wrap corrections, zero periods, signed overflow and
controller counts0..3 without helper stubs;32 view-toggle cases likewise use none.

## Live proof and remaining work

At833 all active actors tick, including hidden elevated actor6. Actor8's first
negative-Y delta is2 pixels; fade state1 only schedules state2 on that first tail.
Minimap creation follows ModeMain. Actor8 completes fourteen steps at1028,
tile12,20/pixels400,656; tail trigger0x14(slot7) carries to the next pass. The
owner wait releases and story proceeds through its timer/fade/call path.

Common0x104 requests`100,0,1,1,0,0` at1081. Release/init/reset/load runs at1082,
releasing old Map101 event/animation owners and installing actual Map100 actors,
images,30 events and shadows. The same scene/banks/resource/actor registry persists.
Retained next instruction:1083/Map100/event1/block0/payload2490/0x07,
`07000000012c`. Full SceneMain/scheduler conformance, input, timers/menu/save,
other actor commands and battle integration remain implementation work.

[Validation](../reports/view-tail-0.1.42.md) and
[field reconciliation](FIELD_RUNTIME_RECONCILIATION.md) preserve the evidence limits.
