# Opening images, resources and fades (0.1.21)

Update0.1.35: [character-image cleanup](FIELD_MAP_IMAGES.md) now invalidates all
character texture slots and shared owners while preserving chips and other
palettes. It is a verified InitInit phase, awaiting full scene-teardown integration.
The opening currently stops at832; earlier boundaries below are historical.

The original opening now reaches map0/event1/block3/payload331, narration53,
after53 field event passes (zero-based frame52). Both converted PNG and original
ICP image inputs reach this same boundary. This is headless execution; field
rendering, narration layout/timing and player input remain unimplemented.

## Resource bootstrap

`image_assets` decodes ICP palette/index containers and INP-wrapped PNG using
a native Windows GDI+ PNG backend. It retains physical pixel dimensions,
optional logical dimensions and the original filter bit. Converted PNGs have
unknown logical/filter metadata. Other platforms stop at PNG decoding until
a platform decoder is supplied. Normal runtime uses neither Python nor Android.

ICP's first decoded pixel specifies the channel permutation. The recovered
packed stream skips4 bytes, reads256 RGBA entries, then one index per output
pixel. Alpha-zero RGB and magenta placeholder entries are preserved exactly;
the Toolkit's optional magenta-to-transparent treatment is not applied.
Bounds and incomplete channel markers fail explicitly. Requested image/palette
files fall back to palette0 only when absent; a present corrupt file fails.

`FieldResources` owns64 shared character image/palette pairs with per-pair owner
counts and2 map-chip images. Reassigning the same pair does not add an owner;
the last release disposes its image and palette work. Character owner count is
distinct from texture-manager reference work, which startup clears to zero.
New pairs use the first free slot. Chip replacement uses the direct texture path
and preserves palette work. Chip ID-1 disables selection but retains allocation,
as the original does. Failed native loads retain the old scene for diagnosis.

Fresh bootstrap follows the existing original scenario party seed, ReadStartData,
LoadMapInfo, InitChara/InitPlayer and SetControlMember chain. Map0 has no NPC,
far background or background animation; other such bootstrap cases stop rather
than fabricate resource ownership. Its actual resources are:

| Resource | Original key | Controller | Physical pixels |
| --- | --- | ---: | --- |
| Control actor125, initial group0/member0 appearance | fldchr13_0 | 44 | 256x512 |
| First map-chip image | mc0_0 | 108 | 512x512 |
| Second map-chip image | absent (-1) | 109 unselected | none |

The raw character ICP also records logical250x300, filter bit0. Both original
ICPs decode to exactly the same RGBA pixels as their independent Toolkit PNGs.
This proves these two inputs, not every asset in the game. The initial leader
image does not establish the eventual formation150 battle party or stats.

Startup InitPaletteChange selects mask7, not mask1: the decompiler's Boolean
annotation loses bits. ARM at ELF0x3bbd38 and the inline LoadMap call0x3b232c
both use `mov w6,#7`. The audit pins these bytes. The resulting18 selected
targets are44,108 and111..126; only44/108 have valid images. The reset leaves
controller44 inactive, so the instant opening blue change can release its wait
on the next event pass without a supplied test snapshot.

## Opening execution

| Frame | Observed native event behavior |
| ---: | --- |
| 0 | Local event0 reserves music1 and hides control125; event1 applies blue palette and yields. |
| 0 | Common0x105 configures encounter effect3, calls its own music branch and starts fade-in12. Parallel0x110/118 also run. |
| 1 | Palette wait releases; event1 starts fade-in30, replacing the shared fade12. Both roots wait for generic fade completion. |
| 31 tail | MoveFade completes fade30 and queues triggers6 then4. |
| 32 | Both fade waits release; common0x105 finishes; event1 starts timer20. |
| 52 | Timer releases; event1 requests narration53 and remains at that instruction. |

Parallel0x110/118 each execute52 times before the narration service stops the
next pass. None of these events is suppressed. Common0x105's map flag checks,
work variable/music call, flag mutations and call/return are executed normally.
It passes24 to SetEncountEffect, but the original callee ignores that argument:
kind3 uses `15*3/2=22` ticks and flags15. Only configuration is implemented;
there is no encounter start, animation or battle transition here.

`FieldFade` retains original state/next-state ordering: creation consumes no
duration, fade-in counts down and clears, fade-out counts up then holds. Completion
queues direction5/6 before generic4. MoveWait's fade wait accepts generic4 without
checking its parameter. Triggers are bounded to32 and shared by roots; a full
queue can prevent completion. Zero-duration fades preserve the original behavior
of stepping past the endpoint rather than ending immediately. Flash and visual
wipe rendering are not implemented.

Map references retain default and current music/rate separately and count/sum
encounter records. Control event activity derives from its initialized movement
counters and current pass's trigger0x13/parameter0; it is not hardcoded to idle.
Movement/input itself remains pending. InitScriptButton establishes8 empty slots;
removing an absent ID is a faithful no-op. Unknown slots or removal of an existing
widget remain explicit UI boundaries, and AddScriptButton is not implemented.

## Source evidence

Primary source: `../Decomp/Functions/libjniproxy_c.c`. ELF addresses in the audit
are0x100000 below Ghidra export addresses.

| Routine | Source line | Contract |
| --- | ---: | --- |
| LoadICPDataBuffer | 56829 | PNG channel marker and packed stream |
| MtxTexture::Initialize / InitReferenceWork | 57249 / 57276 | neutral texture colors and separate reference work |
| LoadTextureFromICPBuffer | 57712 | ICP header, stream+4 palette and index decode; INP wrapper |
| BattleClass::init | 61261 | startup reference-work clearing for35..512 |
| FieldClass::Initialize / InitChara / InitPlayer | 96305 / 96972 / 102327 | initial resource/actor/movement state |
| LoadMap / LoadMapInfo | 99172 / 106317 | startup chain, map images and metadata (MoveLoadMap setup also98978) |
| LoadChipImage / LoadCharaImage | 106521 / 107312 | chip direct replacement, character pair ownership |
| SetControlMember | 108253 | leader image/palette from original member appearance |
| SetEncountEffect | 111096 | table duration/flags; incoming duration unused |
| GetEventActiveState | 112604 | control movement counters and completion trigger |
| SetFade / MoveFade | 114774 / 114799 | state machine and completion ordering |
| ScriptSentence | 115335 | next pending presentation service |
| GetReferenceEvent / GetReferenceMap | 122065 / 122679 | bounded implemented reference families |
| MoveScript | 126358 / 127027 / 127249 | fade, effect and button-removal packets |
| RemoveScriptButton / InitScriptButton | 127615 / 127795 | absent-item return and eight cleared slots |
| ReadStartData | 135327 | image/palette/animation appearance bytes |
| GameClass::LoadCharaImage | 150471 | original filename and palette-zero fallback |

Tests cover ownership, image/channel bounds, exact retail pixels, map references,
control activity, absent-button guards, fade edge timing/trigger overflow, shared
root ordering and the actual narration boundary. See the checkpoint for counts.
Unsupported NPC/map-transition lifecycles and full render/audio/UI integration
remain separate work; the existing battle preview is unchanged.
