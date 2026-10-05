# Field map-request handoff — 0.1.33

Current0.1.44: the same lifecycle runs the third real transition at1396,
from the pending`101,0,2,1,0,0` request produced1395 after actual story dialogue.
Retain1407/Map101/event7/block9/payload3108/opcode0x68 before actor6's queue.
[Message ownership/evidence](FIELD_MESSAGE.md); earlier boundaries below are historical.

Current0.1.43: the existing release/init/reset/load lifecycle is unchanged.
The actual Map100 event now awards300 gil and completes NPC2's pose/animation
lock sequence. Retain1289/Map100/event1/block6/payload2528/opcode0x36 (ReserveSE66).
See [current ownership](FIELD_STORY_MONEY.md) and [validation](../reports/story-money-0.1.43.md).
The earlier checkpoint descriptions below retain their historical boundaries.

Current0.1.42: the real story completes actor8's queue and calls common0x104
again at1081 to request`100,0,1,1,0,0`. The existing lifecycle enters Map100 at1082;
the retained boundary is1083/event1/block0/payload2490/opcode0x07. See
[view-tail continuation](FIELD_VIEW_TAIL.md).
The previous checkpoint details below remain historical.

Historical0.1.39: [the live lifecycle](FIELD_MAP_LIFECYCLE.md) consumes this request
at832 after its original old-frame tail. It releases Map0 and loads Map101 with
the requested direction0. After actor6 visibility and elevation, the next retained
instruction is833/event10/block6/payload3464/opcode0x68 after view commands.
The former frame832 stop described below remains the
lower-level loop's guard when no lifecycle host is supplied; earlier milestones
and their evidence are historical.

Continuation0.1.35: [character-image teardown](FIELD_MAP_IMAGES.md) is ready for
its position after ReleaseProcess. Full InitInit integration remains pending;
the live frame832 boundary is unchanged.

Continuation0.1.34: [map-select bank reset](FIELD_MAP_SELECT.md) is now implemented
and independently checked against ARM. It is not yet connected to the live
transition because InitInit/ReleaseProcess ownership must precede it. The frame832
boundary and destination-loading limitations below remain unchanged.

The original opening now executes opcode0x41 at frame831, common event0x104,
block35, payload2362. Its resolved request is map101, layer0, cell1,1, direction0.
The old frame finishes and releases the removed Prologue controller. Frame832
stops before UpdateMode/InitInit: destination-map initialization is not implemented.
Map101 has not been entered.

## Request contract

The twelve-byte packet contains opcode, indirect mask and five signed big-endian
16-bit operands. Each mask bit selects a work-variable lookup instead of a literal;
resolved values retain signed32-bit width. The five-argument SetMapChangeSelect
calls SetMapChange with type0, the five values, reload=false and wipe=false.

Within an explicitly initialized GameClass field mode3, SetMapChange writes the
six load words at+c50..c64 and schedules next field mode0x10000/parameter0.
The current field mode remains unchanged until UpdateMode. Opcode0x41 propagates
continuation flag+fc21 into+fc22 when set, then clears+fc21. MoveEventScript advances
the source PC; MoveEventEvent stops further dispatch when IsUpdateNextSceneChange
reports the cross-scene request. Later synchronous and parallel roots do not run.

`FieldMapChange` owns those request words and continuation flags. Its field-host
boolean must be supplied explicitly. Missing ownership retains the VM service;
another game mode, an occupied request or an unsupported field-mode context
refuses before mutation. Generic service acknowledgement remains forbidden.
The event loop returns `FieldOutcome::transition`; its caller must still run the
old frame tail. The next tick refuses before changing modes, consuming triggers,
updating actors or dispatching the retained old roots.

The implemented frame tail already follows MoveSentence/MoveFade/MoveEffect and
palette synchronization. After the opening's removal request it frees the active
effect controller; effect object and animation pools are also empty. The four
texture references remain owned until real scene teardown. Audio remains logical
scheduling only, and the blue snapshot backdrop is an inspection presentation.

## Evidence and validation

Original source: `../../Decomp/Functions/libjniproxy_c.c`, SetMapChange at97382,
five-argument SetMapChangeSelect at98808, IsUpdateNextSceneChange at99499,
UpdateMode at99523, MoveMainProcess at100598, MoveEventEvent at125230 and
MoveScript opcode0x41 at126547. These establish request/dispatch/frame order;
no replacement research on Opus's effect evaluator or lifecycle was performed.

`tools/export_map_change_arm.py` executes original MoveScript0x41 and the native
SetMapChange/short-operand helpers in the pinned ARM binary. Its256 records cover
all32 indirect masks, signed literal/work values and both continuation flags.
GameClass::ModeCheck(3) is prescribed true; mode-name lookup and logging may be
stubbed. Unexpected calls and NULL accesses are rejected. It does not run map load.
`tests/field_map_change_tests.cpp` replays all256 records plus5 refusal/dispatch
boundaries. Three retail checks establish request831, cleanup831 and refusal832.
See `../reports/field-map-change-arm.json` and `../reports/map-change-0.1.33.md`.

## Next implementation boundary

UpdateMode must invoke InitInit, including ReleaseProcess and resource disposal,
before ModeInit can reset select-local banks, call LoadMap, initialize fades/music
and schedule event mode0x20000. The current old roots must be disposed through
that ownership path, not resumed in the destination scene.

Map101 has11 local events, including8 character events (IDs1–6,8,9). Its header
default direction is1 but the script explicitly requested0. Loading it as an empty
scene or reusing fresh-start defaults would discard required state. Establish
map resources, actor/control ownership, bank reset/preservation and root replacement
before advancing beyond frame832. Other map-change opcodes and cross-game-mode
wipe paths remain unsupported.
