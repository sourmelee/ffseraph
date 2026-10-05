# Character-image teardown — introduced0.1.35, integrated0.1.36

Current0.1.44: the same lifecycle runs the third real transition at1396,
from the pending`101,0,2,1,0,0` request produced1395 after actual story dialogue.
Retain1407/Map101/event7/block9/payload3108/opcode0x68 before actor6's queue.
[Message ownership/evidence](FIELD_MESSAGE.md); earlier boundaries below are historical.

Current0.1.43: the existing release/init/reset/load lifecycle is unchanged.
The actual Map100 event now awards300 gil and completes NPC2's pose/animation
lock sequence. Retain1289/Map100/event1/block6/payload2528/opcode0x36 (ReserveSE66).
See [current ownership](FIELD_STORY_MONEY.md) and [validation](../reports/story-money-0.1.43.md).
The earlier checkpoint descriptions below retain their historical boundaries.

Current0.1.42: the live actor8 queue completes and the same image teardown runs
again on the story's Map100 transition. The opening retains1083/Map100/event1/
block0/payload2490/opcode0x07. See [view-tail continuation](FIELD_VIEW_TAIL.md).
The previous checkpoint details below remain historical.

Current integration: [the live lifecycle](FIELD_MAP_LIFECYCLE.md) calls this
unchanged phase after ReleaseProcess and before resource-image disposal. The
opening enters Map101 at832 and Map100 at1082; the independently verified
character-image phase is preserved unchanged.

The character-image phase of InitInit is implemented independently of the rest
of scene teardown. `FieldActors::disposeImagesForMapInit()` coordinates persistent
actor bindings with `FieldResources::disposeCharacterImages()`. The latter is
also usable by resource owners that do not have a FieldActors registry.

The phase disposes all64 character palette/texture slots44–107, invalidates all
character image keys and actor image bindings, and clears actor flag0x8000.
Actor IDs, positions, visibility, commands and every other actor word survive.
This is not InitChara and does not reset the actor registry to fresh defaults.
Map-chip textures, cached chip keys and palette slots outside44–107 are untouched
by this phase. Later phases still need their own ownership contracts.

Bulk invalidation differs from decrementing each actor's shared image reference:
the original disposes every character texture slot, including unused/stale ones.
Native code drops each owned decoded asset and clears its logical owner count,
then invalidates all palette-target image indices. Repeated disposal is safe,
and subsequent image assignment decodes and acquires fresh ownership. Identity
and visibility in the palette-target table remain intact.

The original image-info table retains stale palette/count words after setting
each key to-1. `FieldCharacterImage::owners` is native live ownership bookkeeping,
so it becomes0 once its decoded asset is destroyed; inactive metadata is reset.
This is not a byte-layout emulation of the original inactive table entry.

## Evidence and tests

Original source: `../../Decomp/Functions/libjniproxy_c.c`, InitInit at99565.
After ReleaseProcess, its64-iteration loop disposes palette IDs44–107 in order,
writes-1 to each image registry key at+9a78+i*12 and actor image at+c6c+i*200,
then clears bit0x8000 at+cb0+i*200. No other actor words are changed by this loop.

`tools/export_map_images_arm.py` executes original InitInit with16 synthetic
cases. Each compares the complete50-word records for all64 actors and records
the ordered64 disposal calls. The exporter separately checks all image registry
keys and the original preservation of their two inactive metadata words.

This is a deliberately isolated slice: ReleaseProcess, DisposeImage and the
remaining InitInit subsystems are recorded no-op services. GetBuffToWord executes
natively, the NULL guard must remain clean, and unexpected calls fail export.
The fixture proves inline actor/key writes and disposal arguments, not complete
scene teardown or the internals of the prescribed services. Existing palette
tests cover the native DisposeImage implementation.

The new C++ suite has16 ARM replay cases and3 ownership checks: shared-image
disposal/reacquisition, all64 occupied image slots, and preservation of chip and
neighboring palette state. All64 actors in each case are one replay case, not64
separate passing tests. See `../reports/field-map-images-arm.json`.

## Historical0.1.35 integration boundary

ReleaseProcess must first release event roots and animation-controller bindings.
This new image phase then runs at its original point in InitInit, followed by
resource-image disposal, the other scene subsystems, effect work and shadows.
Only after that can ModeInit run the existing map-select bank reset and LoadMap.

The opening still stops at832 before InitInit. Neither image disposal nor the
bank reset is called prematurely in the live transition. Map101 has not been
entered. Opus's effect contract is reused unchanged; this work does not replace
or extend its evaluator/lifecycle research.
