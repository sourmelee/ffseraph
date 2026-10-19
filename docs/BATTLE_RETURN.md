# First live battle return — 0.1.84

Update in 0.1.87 (2026-10-19): the actual post-battle root heals Sol, joins
Diana/Glaive and enters Map 301. Original chip-0 handling for disabled tile
planes now passes frame 7937. The same route retains frame 7977 / Map 301 /
generation 11 / event 1 / block 2 / payload 232 / opcode 0x76 (`76000000`),
before ShowHelpDialog. Party `[0,6,-1,7,-1,-1,-1,-1]`, Sol HP 71/MP 21,
result 512 and battle RNG 144 survive. See [disabled-layer implementation](FIELD_DISABLED_LAYER.md)
and [current validation](../reports/runtime-continuation-0.1.87.md).

The separately reproduced automatic Counter route now releases its original
Miss effect at 4941, then retains another battle-script instruction at 4951 /
Map 300 / PC 6895 / opcode 0x07 / owner 5 / bank 5 key -32767. That input route
has not completed field return. See [miss effect scope](BATTLE_MISS.md).
The first-return evidence below records the historical 0.1.84 checkpoint and
its then-retained boundary.

The actual New Game opening now completes its first field/battle/field cycle.
This consumes frozen FFOracle0.13.0 field-runtime and battle-core contracts;
the separate0.19.0 presentation authority remains unchanged. No new vectors,
modified expectations, whole-family promotion or fresh destination fixture.

## Ownership and order

The request-frame field tail now performs PaletteSync, ReserveSE(0), ReserveSE2(0),
FieldSceneEnd, BattleSceneInit and game-mode commit at4273. InitBtl still starts
on the next BattleMain frame. ReleaseScriptButton precedes widget finalization;
ReleaseOfEnd releases primitives, then the existing ReleaseProcess, completed
field-effect prepared assets and FieldImageDispose. The latter disposes43,
108/109,44..107, referenced111..126 and110, invalidates chip cache keys, releases
character image ownership and clears actor flag0x8000. Actor arrays, command
buffers, party, banks and map overrides survive. The old field event roots do
not survive scene exit. The cached inspection raster is separate from those owners.

At5302, the existing EndBattle writes the real party state and disposes battle
images. After PaletteSync, ChangeMainFunc stops both effect sound channels and
calls BattleSceneEnd: EndBottomMessage; physical particle/effect/object manager
release with actual embedded model finalizers; BSC buffer release; party-override
alias clear; Auto selection save; main-widget finalization/deletion; six subwidget
finalizers in ascending order and array destruction in reverse; six sublist
releases in ascending order and array destruction in reverse. Borrowed lists
are released through their widgets and again in the explicit sublist pass.
Original dangling BC menu/object aliases remain; native owners are actually freed.
Unknown attached objects or live unsupported effect payloads remain boundaries.

FieldSceneInit creates the main widget, slide pad and localized buttons32/443,
secondary widget, and eight real MtxPrimitive(4,1,3276) owners. Each has9828 float
position cells and6552 float UV cells, zero draw counts, white color and no
normal/color arrays. Category8 is restored after the exact scalar writes.
The desktop supplies its font measurement; headless tests inject explicit text
metrics. No actor/event/map reset is hidden inside this constructor. Game mode
commits4→3 in the same5302 frame, with no extra battle scene0 tick.

## Reload

The existing ModeBattlePause executes40100 at5303 and41000 at5304, producing
the actual request `300,-1,0,0,0,1` and mode10003. At5305, UpdateMode runs InitInit
before UpdateSoftkey. Existing release/image/subsystem/effect/shadow phases run
in their established order. ModeInit clears only work0..31, preserves flag banks,
all persistent pages, aliases32..511 and page selectors, and loads the request.

LoadMap rereads Map300, chips/attributes, resource images, events and character
images. It skips InitChara/InitPlayer/look replacement; preserves actor words
except refreshed image bindings, current encounter ratio/current BGM/battle BGM
and the current map-name flag; updates header copies. Initial scroll uses the
retained camera actor, offsets and map options. Player appearance comes from
the persistent member's b6/b8/b9 fields. Animation bindings, control ownership
and palettes are restored. Fresh local/common records have zero roots/waits;
the complete trigger queue, including battle_end, is discarded. Observer bits
accumulate. ModeInit records kind3 and resets fade/BGM fade/menu state.

At frame5306 entry, generation10 has7 local/33 total events and zero roots.
Fresh boot conditions execute events3,5,6 and stop at **Map300/event6/block5/
payload5146/opcode0x13**, original bytes **13ff** (FullHeal every party slot).
That instruction is not acknowledged or executed. Sol retains HP10/MP21,
result0x200 remains, enemy48 retains HP23 and the battle RNG remains144.
No forced victory, rewards or recovery are substituted for the scripted end.

## Evidence limits and next work

The new source-derived tests cover concrete destruction/order, partial unsupported
owners, aliases, bank/image preservation and field construction. The live test
replays New Game, command/cancel/target inputs and original combat. These are not
whole InitInit/field_reload ARM execution claims. Existing portable inventories
remain unchanged. See [validation](../reports/field-return-0.1.84.md) and
[exact frozen hashes](../reports/field-return-fixtures.json).

FullHeal is ordinary native implementation under `ffd/field/party_ops.py` and
the existing `field_op` evidence, not a new Opus question. Implement it after this
coherent checkpoint, then advance the same rebuilt root. The post-battle boot instructions restore visible map/actor presentation before FullHeal.
Repeat battle initialization is deliberately guarded until its native work
continuations are rearmed; broader outcomes, active field effects at exit,
map-name drawing/input, event-start gating/autosave execution, free player input,
full menus/audio and save/continue remain outside this verified slice. The
noEventStart/autoSavePending fields currently represent original reset state only.
