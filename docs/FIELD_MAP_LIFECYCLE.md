# Live Map0 to Map101 lifecycle — introduced0.1.36

Current0.1.84 extends this lifecycle to the actual battle-return request
300,-1,0,0,0,1 at5305. InitInit precedes UpdateSoftkey; ModeInit10003 clears only
work0..31; LoadMap preserves actors/look/map overrides and rebuilds event roots.
See [precise ownership and limits](BATTLE_RETURN.md). Earlier checkpoints below
remain historical; map-select reset semantics are unchanged.

Current0.1.58: repair only actor depth and caption presentation. Real scene/event/
resource/party lifetime remains unchanged, with4274/Map300/generation9/game4
retained before native battle initialization. All43 Release CTest targets/retail
checks pass; no ReleaseProcess/InitInit/MapSelect or reload phase changes.
[Validation](../reports/story-presentation-0.1.58.md).

Historical0.1.57: the opening draws its actual loaded maps/actors/resources through
a read-only presentation seam. Every live tick through4274 is rendered without
advancing ownership, RNG or animation clocks; Map300 generation9 and the native
battle-initialization boundary remain exact. No ReleaseProcess/InitInit/MapSelect
or reload phase changes. All42 Release CTest targets/retail checks pass.
[Drawing scope](FIELD_STORY_RENDER.md), [validation](../reports/story-render-0.1.57.md).

Historical0.1.56: native data tables attach at real New Game startup, retaining the
same Map300 generation9/actors/resources/banks and frame4274 battle boundary.
All41 Release CTest targets/retail checks pass. No ReleaseProcess/InitInit phase,
map selection, reload or return behavior changed. [Validation](../reports/battle-tables-0.1.56.md).

Historical0.1.55: [battle state/RNG foundation](BATTLE_STATE.md) shares the existing
handover memory owner and preserves the exact4274 boundary. All40 Release CTest
targets/retail checks pass; no map/scene ownership or return semantics change.
[Validation](../reports/battle-state-0.1.55.md).

Historical0.1.54: [native handover](FIELD_BATTLE_HANDOVER.md) services the actual
4238 request and reaches4274 before BattleSceneInit/InitBtl, requesting game4/
return3/Map300. The same Map300 generation9, actor/resource registries, party and
persistent banks remain owned throughout the pause. ReleaseProcess/InitInit/
MapSelect semantics are preserved; no fresh scene or new teardown is fabricated.
Battle return/reload is still unexecuted and must rebuild events without surviving
scripts. [Validation](../reports/battle-handover-0.1.54.md).

Historical0.1.53: the real opening reaches its first battle instruction at
**4238/Map300/common257/block11/payload406/opcode50**. Packet
5001000001000101000201000301000401000501000600 resolves actual work operands
**150,0,0,2,31,18,2**. Native party/player queries and immediate-caller lookup
preserve real player1,2/caller5/Sol's party/resources/inventory/300 gil. The typed
battle request remains pending; no4238 tail/battle entry/return is claimed.
[References](FIELD_PARTY_REFERENCES.md), [validation](../reports/first-battle-0.1.53.md).
All38 Release CTest targets/retail checks pass;66 frozen party-query records and
three grouped cases are separate. Field800/0/3025, battle2137/0/1900/all150 actions
pending unchanged. Eight battle contract documents are now pinned from the same
FFOracle35d1207 release. Next is battle handover/core implementation, no Opus blocker.

Historical0.1.52: persistent member names substitute before body/speaker layout and
name-entry prompts. Actual message63 displays Sol4056; input4200 continues to
**4238/Map300/common257/block1/payload240/opcode03**, packet
0305000000000a00000000000100000001. GetReferenceParty target5/type1/index1
needs actual player X, covered by frozen field_subref. No4238 tail/battle/new
Opus question. [Text ownership](FIELD_NAME_TEXT.md),
[validation](../reports/name-text-0.1.52.md). All37 Release CTest targets/retail
checks pass;192 ARM+one grouped parser cases are separate. Field800/0/3025 and
battle2137/0/1900/all150 actions pending remain pinned.

Historical0.1.51: the real name-entry menu suspends the field, confirms Sol4000,
closes4005, queues its end trigger4006 and resumes the original root4007.
Retain4056/Map300/event5/block21/payload4944/0x00, packet00003f0000007200, before
message63 <cha0> substitution. [Name ownership](FIELD_NAME_ENTRY.md),
[pause modes](FIELD_PAUSE_MODES.md), [validation](../reports/name-menu-0.1.51.md).
Scene200 now passes at its prescribed-callee scope; whole scheduler/frame remain
pending. No battle, lifecycle teardown rewrite or new Opus question.

Historical0.1.50: the real NPC0 jump queue runs at3436; two stationary jumps end
3449/3463, owner releases3465, wait resumes3466. Retain3817/Map300/event5/block16/
payload4902/opcode0x6c, packet6c003c00140000, before original name-entry ownership.
[Jump contract](FIELD_ACTOR_JUMP.md); [validation](../reports/actor-jump-0.1.50.md).
No portable family promotion, battle or new Opus question.

Historical0.1.49: native triangle shake runs through the actual story; inputs3000/
3200 permit request1,0,0,1,0,0 at3205/load3206, then300,0,1,2,0,0 at3371/load3372.
Original InitInit clears shake on each real pending-request transition. Retain
3436/Map300/event5/block9/payload4834/0x68 before NPC0's first jump command.
[Screen ownership](FIELD_SCREEN.md); [validation](../reports/screen-0.1.49.md).

Historical0.1.48: player collision0x40 clears2505; real Map300 event4 selects NPC0
for camera and executes eight down steps, finishing2616 at13,24. Retain2618/
event4/block6/payload4574/opcode0x2c before screen-shake setup. Original map and
persistent inventory/party/resources retain ownership.
[Collision](FIELD_ACTOR_COLLISION.md); [validation](../reports/actor-collision-0.1.48.md).

Historical0.1.47: the real item418 stock query returns0 from the persistent New Game
bag/catalog. Actor19 finishes2450; request300,0,1,1,0,0 at2503 loads Map300 at2504.
The same scene/actor/resource registries and inventory owner persist; old event/
controller ownership is released. Actual four actors,65 shadows and two resource
images are installed. Retain2505/event3/block2/payload4431/opcode0x24.
[Item ownership](FIELD_ITEM_STOCK.md); [validation](../reports/item-stock-0.1.47.md).

Historical0.1.46: the real Map1 event pass executes map flags, actor19 offsetX16,
camera selection, teleport66,80 and14 upward commands. Retain2255/common280/
block6/payload18693/opcode0x3d before item418 stock lookup; the2255 tail has not
run. [Camera offsets](FIELD_CAMERA_OFFSETS.md) and
[validation](../reports/camera-offset-0.1.46.md) give exact evidence and hashes.

Current0.1.45: native speed commands0x25..0x29 and elevated walking let the
actual opening enter Map200 at1616 and Map1 at2254 through pending requests.
Retain2255/Map1/event0/block3/payload44295/opcode0x64, packet6401401000.
[Speed/elevation evidence](FIELD_ACTOR_ELEVATED.md) covers320 ARM cases;
[validation](../reports/actor-elevated-0.1.45.md) covers all28 CTest targets.
The0.1.44 phrase "frequency increment" for command0x25 below was a label error:
original ARM writes the speed word. Historical trace outcomes remain unchanged.

Current0.1.44: the same lifecycle runs the third real transition at1396,
from the pending`101,0,2,1,0,0` request produced1395 after actual story dialogue.
Retain1407/Map101/event7/block9/payload3108/opcode0x68 before actor6's queue.
[Message ownership/evidence](FIELD_MESSAGE.md); earlier boundaries below are historical.

Current0.1.43: the existing release/init/reset/load lifecycle is unchanged.
The actual Map100 event now awards300 gil and completes NPC2's pose/animation
lock sequence. Retain1289/Map100/event1/block6/payload2528/opcode0x36 (ReserveSE66).
See [current ownership](FIELD_STORY_MONEY.md) and [validation](../reports/story-money-0.1.43.md).
The earlier checkpoint descriptions below retain their historical boundaries.

The opening genuinely enters Map101. `FieldStoryRuntime` is the shared owner used
by the narration preview and the live regression; there is no public destination
fixture entry point. It starts scenario0 and consumes the request produced by
common0x104 on frame831. Inputs remain533/700/800. Frame832 runs UpdateMode,
InitInit and ModeInit. Frame833 runs Map101 event0 (sets global flags10/11).
Current0.1.42 executes actor6 visibility, [elevation2 tiles](FIELD_ACTOR_POSITION.md)
and [camera/map-view commands](FIELD_VIEW_COMMANDS.md), then initializes actor8's
[command queue](FIELD_ACTOR_COMMANDS.md). Event10 waits on its actor owner;
parallel common261 sets player speed and dungeon/view state. Native
[far/minimap frame work](FIELD_VIEW_TAIL.md) allows actor8's fourteen steps to
finish at1028. The story requests Map100 at1081; the same lifecycle enters it
at1082. The retained boundary is1083/Map100/event1/block0/payload2490/opcode0x07.
The0.1.36/0.1.37 reports retain their original boundaries; lifecycle implementation
is unchanged. The event loop now borrows the actual map for position clamping.

## Ownership and release order

The same scene, bank, resource and actor-registry objects survive the transition.
They are not replaced with a clean scene. The old dispatch table has31 events and
three retained roots at832; their owned programs/call stacks are released explicitly.
The immutable26 common-event definitions survive separately and are reattached.

ReleaseProcess follows the original order:

1. ReleaseScriptButton. This host has eight initialized empty slots. An injected
   occupied widget refuses before mutation; no widget is silently acknowledged.
2. ReleaseMap: release layer tile/attribute/effect arrays, chip-attribute tables,
   retained map/encounter bytes; clear minimap mode. Keep chip texture/cache owners.
3. ReleaseEvent: destroy every old root/call stack, local program and dispatch
   table. Common definitions remain globally owned.
4. Release all64 character animation bindings and their parsed controller data.
5. Release the three far controllers and background animation controller.
6. Release screen filter, message lines/widths and message work, then sentence
   strings/work. The original dialogue default at+34c becomes6.
7. Release remaining map allocation ownership (including scroll storage).

Actors' scalar words remain intact during release. Their old lifetime ends at
the later LoadMap/InitChara phase, which resets the existing64-slot registry.
Shadows and global resource-animation parents survive ReleaseProcess. Effect
work is not released there: its four old texture references persist until InitEffect.
The PC effect asset cache retains immutable decoded inputs, separately from live
texture references and object/controller ownership.

## InitInit and ModeInit

After release, call the existing verified character-image phase exactly once:
dispose44–107, invalidate shared images/bindings, clear0x8000, preserve other actor
words and chip/unrelated palette state. Then dispose referenced resource images
111–126, zero their owner counts and retain inactive image/palette keys.

Next initialize message/selection scalar work, minimap, three new far controllers,
one background controller, scroll information, screen filter, message state,
selection, sentence buffers/work, effect work, shake and shadows in original order.
Scalar offsets without recovered UI names are explicit in `FieldInitWork`.
InitMiniMap preserves unwritten words+fa30..fa38. InitScrollInfo has zero layers
after ReleaseMap, as in the original; destination InitScroll allocates four layers.
InitEffect finalizes live controllers, restores original descending free-list
order, resets borrowed actor/record work and clears texture-reference work.
LoadShadow binds64 controllers to resource animation1/sequence1 and the extra
player shadow to sequence2, loading feimg1 and feimg2 once each.

ModeInit repeats the empty script-button release, calls the already verified
`resetForMapSelect()` and only then loads the pending six words
**101,0,1,1,0,0**. It clears continuation-pending, writes the mode variable,
initializes fade/BGM-fade work, sets previous-map sentinel-1 and schedules0x20000.
The host explicitly has no system MenuWidget/touch provider. Both original menu
reset paths are guarded by that absent widget; this is not a generic UI no-op.
SceneMain calls ModeInit only on832, not MoveEvent/MoveMainProcess. The global
palette sync still occurs; InitMain is originally empty on833.

## Actual destination data

Map101 is read from mpkh0/mpk0_0, chunk offset119330/length3568. It is27x45 with
four layers, eleven local events and eight character events: IDs1,2,3,4,5,6,8,9.
Its header direction is1; requested direction0 wins. The player is event125 in
slot0, layer0, cell1,1, pixel48,48, facing/look0, control member0 from the preserved
scenario party. Initial player setup is compared against the original ARM routine.

| Slots | Event IDs | Image-info / image | Animation parent | Initial appearance at833 |
|---|---|---|---|---|
| 0 | 125 | 3 / 1 | 1 | control state3, sequence1 |
| 1–5 | 1–5 | 0 / 0 | 0 | hidden state5, sequence0 |
| 6 | 6 | 1 / 77 | 11 | state2, sequence4 |
| 7 | 8 | 0 / 0 | 0 | state2, sequence0 |
| 8 | 9 | 2 / 10 | 9 | state2, sequence1 |

Image0 is absent in the actual asset set. Original LoadCharaImage retains its
image-info entry and references even when the underlying ICP load fails. The
six owners therefore share an **invalid texture**, not invented pixels. Their
actors/animations still exist. Nonzero images1/77/10 decode and bind normally.
The missing-file branch is distinct from a corrupt present file, which still fails.

Map chip0 is reused where its key matches, chip1 remains unused. Chip attributes
and camera scroll state are loaded. Resource texture slots111–114 contain images
1/2 (shadows) and3/4 (far), palette0, one field resource reference each. Far parent2
has original rectangle0,0,640,120. The background controller exists but Map101's
background-animation enable byte is false. All nine actor animation bindings and
65 shadows are installed. The event runtime has37 entries (11 local+26 common).
Appearance uses explicit PC mt19937 seed0x53455241 with the original signed31-bit
modulo rule. Rand(0) does not draw; two nonzero appearance draws occur. This does
not claim Android's original process RNG stream.

## Evidence and scope

`tools/export_map_lifecycle_arm.py` produces64 InitPlayer full50-word/controller
snapshots with native command/math/SetAnimeID helpers, no prescribed player
services and a clean NULL guard. It also records isolated original top-level
ReleaseProcess/InitInit/ModeInit call ordering; those callees are prescribed seams,
so that evidence **does not prove whole InitInit ARM parity**. Additional probes
execute GetAnimeRect on actual feanm parent2, and LoadMapInfo on actual Map101
bytes with explicit ROM/allocation services to verify LoadFar arguments2,0.

Source: `../../Decomp/Functions/libjniproxy_c.c`: ReleaseProcess97767,
ReleaseMap97939, LoadMap98914, SceneMain97584, UpdateMode99523, InitInit99565,
ModeInit99777, LoadShadow100470, InitPlayer102327, LoadMapInfo106317,
LoadCharaImage107312/150471, LoadResourceImage107601, SetControlMember108253,
InitEffect116039, InitScroll117376, InitFar117519, LoadFar117605,
InitMiniMap118697, ReleaseEvent124285 and LoadTextureFromICPFile57813.

The native suite has68 executed cases:64 ARM replays plus resource ownership,
effect reset, missing-character-image ownership and the complete live opening.
Its lifecycle trace checks ordering, retained owners, released controller lifetime,
bank sentinels, actor/resource state, boot-event writes and retained instruction.
The existing302-case retail field suite still checks its deliberately lower-level
frame832 boundary when no lifecycle host is supplied.

This milestone establishes logical map entry, not a rendered/playable Map101.
The narration window still uses its inspection backdrop. General movement,
dialogue and later story transitions remain work. Actor visibility is connected
in0.1.37, scripted position in0.1.38 and immediate view commands in0.1.39. Next
opcode0x68/actor8 command setup is ordinary implementation; subsequent action-wait
timing must consume Opus's delivered contract rather than duplicate its research.

See [validation and pinned fixture hashes](../reports/map-transition-0.1.36.md).
