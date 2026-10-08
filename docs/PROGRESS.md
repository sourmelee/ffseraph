# FFSeraph progress and prototype outlook

Assessment date: 2026-10-08. Current version: 0.1.76.

We have a working native Windows foundation and an increasingly accurate visual
preview. We do not yet have an integrated, playable battle. The original engine
and asset research remain useful enough to justify continuing FFSeraph. Toolkit
and FFSmith remain valuable references and are preserved.

The [native battle state/RNG foundation](BATTLE_STATE.md) closes the frozen
contract's first dependency. [Native table loaders](BATTLE_TABLES.md) now compute
all18 complete ARM loader records and populate the live startup's actual640 item,
512 magic and645 monster definitions. Enemy48 is level2 with43 HP. [Persistent
member initialization and numeric derivation](BATTLE_MEMBERS.md) now populate
all21 actual New Game records. Sol/member0 starts level3/HP71/MP21/ATK12 with
his original equipment and Counter5; the same member owners survive the opening.
Native [actor numeric services](BATTLE_ACTORS.md) now transfer member/player/enemy
stats and hand state, preserve the partial reset and compute timer/parameter/
weapon queries. Sixteen existing original ARM records pass unchanged; the 396
frozen model/source cases are separate evidence. The live BattleSceneInit
numeric prefix resets all 13 actors/queues and installs return mode 3. The
[scene ownership continuation](BATTLE_SCENE.md) now finishes shared texture/
effect reset, command/script/scalar work, actual bsc.dat load, persistent
command-memory resets and native menu/widget ownership. The [InitBtl prefix](BATTLE_INIT.md)
now resets timing/work and prepares real Sol actor0/object31 with refreshed
stats and original enabled commands. [Player model ownership](BATTLE_PLAYER_MODELS.md)
now installs Sol's real character image/battle animation, restores the neutral
palette and finishes equipment/caller count. [Enemy setup](BATTLE_ENEMY_SETUP.md)
now creates actual enemy48/actor5/object30 with real image/animation, original
center position and equipment. [Battle rendering preparation](BATTLE_RENDER.md)
now shows their real assets and the requested background in a labelled read-only
stationary preview. B switches to the captured field stage. Object release ownership and embedded
model draw visibility are separate. [Native initiative](BATTLE_INITIATIVE.md) now sets59 escape frames
and one enemy turn of ambush debt without RNG. [Background ownership](BATTLE_BACKGROUND.md)
now installs native texture12, clears field-element work and checks the real
formation's absent initialization hook. [Character placement](BATTLE_APPEARANCE.md)
now pops original stacks, selects poses/positions/facing and sets wait5/flags6.
[Startup timing](BATTLE_TIMING.md) now computes enemy rows and original ATB: Sol
SPD12/base12/gauge0 of1440, enemy48 front row/gauge1568 of1568, no RNG.
Before the later waiting-pose reset, Sol400,80/facing1 and enemy48 at156,140/facing0
are active drawable models.
[Startup completion](BATTLE_STARTUP.md) now reserves BGM31, applies exact tail stores,
restores allocation category1 and updates actual objects31 then30 once. Both
embedded phases/counters become1; templates and all field/persistent owners stay
unchanged. Object byte18 is release ownership; older reveal wording is corrected.
[Battle fade-in](BATTLE_FADE.md) now executes ten original state1 frames4275..4284,
including cached actor tint, outer palette synchronization and original enemy
row/group preparation. No animation, startup wait, turn gauge or RNG advances.
[BattleMain startup](BATTLE_MAIN.md) executes neutral controls and the original
status/manager/screen/palette tail. [Scheduler startup](BATTLE_SCHEDULER_START.md)
shows the actual “Sneak attack!” message and real actor0/5 waiting poses.
[Native script execution](BATTLE_SCRIPT_RUNTIME.md) runs enemy48 initialization
and formation1000 monitoring. [First-turn scheduling](BATTLE_TURN.md) now completes
the real calculation/counter/status/ATB path and starts the actual enemy48 turn.
[Native target/action requests](BATTLE_ACTION_REQUEST.md) now execute the actual
TARGET02 and ACTION0,1. Double-click Opening Preview.cmd for the updated build.
Retain4357/Map300/phase2 before ChrActionExec, pending actor5/action18/sequence2.
SavedPC6827/instructions38; Sol0 selected with one original RNG draw. Same party/
field/resource owners; clocks7/executions73/Main frames72/gates73. No damage yet.
Touch/key widget dispatch, full HUD, audio, playable combat and field return
remain pending. Saved stop diagnostics preserve the boundary after closing.
The stopped scene retains the actual field raster before releasing its shared
texture payloads. Its optional battle art view reads installed native texture12,
without advancing clocks; inspection now reads the original placed positions/facing. 32 complete source images and five grouped owner contracts
are separate from gameplay conformance. Six new initializer-prefix source/timing
images and two grouped edge/retail contracts also remain separate from ARM totals.
[Current validation](../reports/battle-turn-0.1.75.md).
The new256 source appearance projections and three grouped native contracts
remain separate from ARM gameplay totals.288 enemy branch/center projections and
two grouped retail/guard contracts are also separate evidence.48 source background
projections and three grouped rendering contracts are separate from ARM totals.
Nine existing ARM init-driver records are isolated leaf evidence, with two grouped
branch/arithmetic checks. Whole-action inventory is not promoted by these checks.
Three grouped resource/reset/hook/retail checks and five new grouped appearance/
stack/placement/wait/resume checks stay separate from ARM totals.
Release/all65 CTest targets pass (210.21 seconds), with327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases, zero failures. Native inventory remains2499/0/1538; field920/0/3085/17 transports. Two new native targets each execute6 grouped source-derived contracts, separate from ARM totals. All150 whole actions and all8 endaction/16 scadule/24 sched/16 schedauto records remain pending. 358 frozen hash references verify (353 implementation/5 historical review; not unique inputs or tests); allthree transport manifests remain unchanged. Opening executable SHA-256: e756880c12e62783e325209fe0785750360b90e0480643ba94c7ea7767c23546.
40 existing ARM shake/screen/background records now join the native inventory;
all150 whole actions remain pending. Eight original actwait queries and eight script-start records now pass.
Message4/driver6/Main5/script5/controls7, tail5 and screen3 source groups remain separate
from ARM evidence. Allthree frozen transport
manifests are unchanged. [Opus review](../reports/fforacle-review-0.16.2.md) records
a latent effect-variant parser correction and UI/effect/save follow-ups.
Correct Dimensions
actor depth keeps Map200's tombstone behind its knight. Mode0 naming captions
and mode1 scrolling are now drawn; painting errors show their stop immediately.
Three presentation cases include755 sentence-slot draws and1122 knight pixel
comparisons. The full live render corridor also checks active captions;
these observations are not a unique combined gameplay total.
[Drawing scope and remaining presentation seams](FIELD_STORY_RENDER.md).

## What works

- [Live map transition](FIELD_MAP_LIFECYCLE.md): the opening enters Map101 at832
  through its pending request, with original release/init/reset/load ordering.
  Frame833 executes destination boot logic, [actor6 visibility](FIELD_ACTOR_VISIBILITY.md)
  and [elevation2 tiles](FIELD_ACTOR_POSITION.md), then [view commands](FIELD_VIEW_COMMANDS.md).
  Actor8's [command queue](FIELD_ACTOR_COMMANDS.md) starts its first upward walk.
  Event10 waits on its actor actions; parallel common0x105 executes player
  speed0xff, DungeonReset and view toggle. Native far/minimap work runs in the
  real tail. Actor8 completes fourteen steps at1028; the story requests Map100
  at1081 and enters it at1082. The live event awards300 gil and moves/poses/locks
  NPC2. Native sound/message ownership displays actual story message50;
  confirmation1360 resumes the event, requesting Map101 at1395/loading1396.
  Actor6's speed/right-walk queue completes26 elevated steps at1562.
  Real requests enter Map200 at1616 and Map1 at2254. Native map flags and actor19 offset/teleport/queue execute in the2255 event pass.
  Native item418 stock reads the persistent New Game bag/catalog. Actor19 completes2450; the real pending request2503 loads Map300 at2504.
  Native collision0x24 clears player flag0x40; actual event4 follows NPC0 through eight down steps, finishing2616.
  Native screen shake runs before scroll/far; inputs3000/3200 permit real Map1 load3206 and Map300 load3372.
  NPC0 executes two original stationary jumps, completing3449/3463; owner wait resumes3466.
  Inputs3600/3800 reach original name entry60/20/member0. Menu opens3826, confirms Sol4000, closes4005 and resumes4007.
  Actual member-name substitution displays Sol4056; native party/caller queries now reach the first real battle request4238/Map300/common257/block11/payload406/opcode50, formation150/operands150,0,0,2,31,18,2. [Reference ownership](FIELD_PARTY_REFERENCES.md). [Text ownership](FIELD_NAME_TEXT.md). [Name entry](FIELD_NAME_ENTRY.md). [Jump evidence](FIELD_ACTOR_JUMP.md). [Elevated actor evidence](FIELD_ACTOR_ELEVATED.md). Real player/actors/resources and
  persistent300 gil survive. Native op50 loads formation150; actual encounter effect6/45 runs32 ticks and releases4273, requesting game mode4/return3/Map300. BattleSceneInit completes, then InitBtl finishes real Sol actor0/member0/object31 and enemy48/actor5/object30 with actual image/animation/equipment ownership and counts1/1. Initiative sets59 escape frames and one enemy turn of debt, no RNG. Native background12, field-element reset and absent formation init hook now execute. Original actor placement/stack/pose/palette/wait work, enemy rows and initial ATB now execute. InitBtl reserves BGM31, restores allocation tags and updates original objects31,30 once, then returns1 at4274. The fade-in, initial waits, initiative message and phase1 poses now execute; retain4351 before BattleScaduleMain, phase2/wait0, clocks1/executions67. [Scheduler startup](BATTLE_SCHEDULER_START.md). [Main scope](BATTLE_MAIN.md). [Fade scope](BATTLE_FADE.md). [Startup completion](BATTLE_STARTUP.md). [Handover](FIELD_BATTLE_HANDOVER.md), [player setup](BATTLE_PLAYER_MODELS.md), [enemy setup](BATTLE_ENEMY_SETUP.md), [initiative](BATTLE_INITIATIVE.md), [background](BATTLE_BACKGROUND.md), [appearance](BATTLE_APPEARANCE.md), [timing](BATTLE_TIMING.md). No completed battle or field return is claimed.
  At Map101 entry, nine actors,
  image/animation ownership,65 shadows,
  far parent2, geometry/scroll and37 event entries are installed. The same scene,
  banks and actor/resource registries survive both transitions. Historical0.1.59: Release/44 CTest
  targets pass;130 actor-command cases,196 view cases,260 position cases,67 visibility cases,68 lifecycle cases and302
  retail field checks pass. No combined unique total is inferred.
  [Validation](../reports/battle-members-0.1.59.md) pins
  eight battle/effect files; six-file inventory2,329/0/1,708, all150 actions pending.
  Seventeen field families pinned to FFOracle0.13.0 report920 native passes (message/screen/scene plus120 encounter/reference records),
  0 failures/3,085 pending; all60 full pause records remain pending, expected outputs unchanged. [Reconciliation](FIELD_RUNTIME_RECONCILIATION.md) records
  partial native scheduler/frame coverage and remaining implementation debt.
  The opening UI now draws those real maps/actors, retaining PC presentation
  limits; it is still a story preview without playable battle or free field control.

The following milestone counts and former boundaries are historical records.
Character-image cleanup and MapSelect reset are now integrated as described above.

- Historical0.1.35 [character-image teardown](FIELD_MAP_IMAGES.md): shared resource/actor cleanup
  preserves actor state and chip/other palette ownership.16 ARM cases and3 local
  checks pass. This phase awaits complete teardown integration; the opening remains
  at832. Release and16 CTest targets pass (10,488 unique checks, zero failures).
  Upstream job additions raised pending inventory to1,856; BSC remains2,137/0.
  [Current validation](../reports/map-images-0.1.35.md) records exact tested hashes.

- [Map-select bank reset](FIELD_MAP_SELECT.md):72 original ARM cases and1 local
  metadata check pass. The reset preserves all persistent pages and clears only
  the original local banks. It awaits scene-teardown integration; the live opening
  remains at832. Release and15 CTest targets pass (10,469 unique checks, zero
  failures). [Current validation](../reports/map-select-0.1.34.md) records the
  tested sibling hashes; battle inventory remains2,137/0/1,796. Earlier milestone
  totals below describe their respective validation runs.

- [Opening effect playback](EFFECT_PLAYBACK.md): original logo layers, allocation,
  per-tick evaluation and wait15 trigger timing. All350 upstream effect cases and
  six additional boundaries pass. [Keyboard waiting](FIELD_KEY_WAIT.md) now handles
  opcode0x67 at697; confirmation at700 reaches original logo removal737 and the
  Prologue title748 and another key wait749. Third input800 schedules the original
  music/visual fades; at831 common0x104/block35/payload2362 requests map101.
  [Music scheduling](FIELD_BGM.md) and wait11 pass416 original ARM cases plus4
  boundaries. The [map request](FIELD_MAP_CHANGE.md) now schedules the transition
  and finishes old-frame cleanup, then stops at832 before destination initialization.
  Its256 ARM records and5 boundaries pass. Map101 has not been entered; audio
  playback and destination-map loading remain unimplemented. Six title
  frames match the reference renderer exactly. Key waiting's576 ARM records and4
  boundaries pass. Release and all14 CTest targets pass (10,396 unique checks);
  retail field suite:302 checks. Concurrent upstream fixture changes increased
  pending battle inventory from1,740 to1,796; all150 action records remain pending.
  Their current inputs/expectations differ from the historical intake. See
  [current validation](../reports/map-change-0.1.33.md); FFOracle was not modified.

- [NPC inspection fixture](FIELD_MOTOR.md): room501 event2 renders from its original
  image/animation, blocks Sol, responds to talk selection, and appears/disappears
  through explicit fixture flags. Persistent flat actor motor and animation clocks
  pass576 original ARM cases without helper stubs (581 motor checks). Release and
  all10 CTest targets pass; walking has62 retail-inclusive checks. Dialogue and
  the real opening are not connected to this fixture. Older milestone counts below
  are retained as their respective validation records.

- Native C++17 build and original asset readers; no Android binary execution.
- Native [field walking preview](FIELD_WALKING.md): original room501 and Sol,
  ground/overhead tiles, original character/wall-clock animation, directional map
  collision and six-tick stepping. Original per-layer camera tracking now follows
  the map's clamp/scroll settings. Original keyboard arbitration, blocked turns
  and move-completion signaling now drive the fixture. Timer cadence is a PC choice; story
  events, NPCs, map transitions and menus are not connected.
- Original background and enemy rendering, original animation keys/loops/parts,
  verified sprite source axes, formation base position and resting selector.
- Native BSC execution passing all2,137 unchanged FFOracle VM fixture cases.
  It still needs hooks, ATTACK/services and full battle lifecycle integration.
  Formation150/script1000 remains an explicit enemy-only retail fixture.
- An isolated battle-ending/fade path and party recovery/writeback contracts.
- Starting records for21 characters, jobs/level growth, equipment and learned
  abilities/magic, linked spells, ability slots and passive effects.
- Native scenario startup records and the party-array seed before field events;
  this identifies initial leaders but not the eventual battle roster.
- Native map archives, default spawn and field-event records; field banks,
  appearance/triggers, calls/returns, arithmetic, timer waits and root ordering.
  Real map0 executes through palette/fade/timer waits and common0x105/110/118,
  reaching event1/block3's narration53 at frame52. The remaining route to
  formation150 is still static evidence, not an executed encounter.
- An integrated partial starting-stat probe:20 results, one explicit unsupported
  eighth-field boundary. This is not complete actor combat initialization.
- Native character image sharing and chip ownership, original ICP/INP/PNG
  decoding, fresh opening image bootstrap, palette controllers and fade waits.
  Original character/chip ICP pixels match the Toolkit PNGs. Connecting field
  rendering to story state and intermediate palette rendering remains pending.
- Native English opening narration, original sentence timing/input waits and a
  Windows narration preview. Confirming continues through original image effect0x25
  and its wait to the key prompt at697, then scripted removal after confirmation.
  The Prologue title then appears and waits for another key. The PC font/backdrop are
  presentation choices; no map is drawn.
- Native effect resource preparation identifies the original opening logo, reads
  its layered effect and resolves its shared animation/texture. Original packed
  pixels match the Toolkit copy. Opening playback and live ownership are now
  implemented in the scope described above; general effect presentation remains pending.
- Original field camera position, scroll phase/history and map-shake calculations,
  checked against 768 executions of synthetic inputs on original ARM routines.
  The walking preview uses normal following; auto-scroll/shake are isolated contracts
  awaiting script and renderer integration. See [camera evidence](FIELD_CAMERA.md).
- Native keyboard controller gates and ordering, direction/pass-mask selection,
  normal-speed command setup and movement-completion signals. 3,216 ARM reference
  cases verify these contracts with explicit collision/event/RNG/motor service
  boundaries. This is not full original player/event integration.
- Native flat-map actor occupancy, ordered appearing-event lookup, active/passive
  hit, counter reach, Boolean event selection and talk-trigger/look-change contracts.
  768 synthetic worlds cover 5,376 original ARM calls with explicit appearance and
  destination services. The walking fixture still has one actor; persistent NPC
  rendering and full movement/interaction dispatch remain integration work.
- Persistent64-slot field actor registry, original event-header initialization,
  shared image ownership, appearance/hide state and command/animation selection.
  An explicitly supplied registry connects appearance changes to the native event
  loop before dispatch and after observed bank writes.512 ARM reference cases and
  room501 event2 integration checks verify this scope. RNG results and animation
  controller execution remain explicit services; no live NPC renderer is connected.
  See [actor lifecycle](FIELD_ACTORS.md).
  Release and all9 CTest targets pass; the actor suite adds553 retail-inclusive
  checks (including536 synthetic/inventory checks), with zero failures.
- 661 passing reconstruction checks:536 synthetic,125 retail/retail-packet; separately2,137
  native FFOracle BSC cases. Another1,740 imported records remain unimplemented.
  Source/ARM evidence and fixture hashes are recorded. This is not a full runtime
  comparison against the original game. Another 788 camera, 3,226 controller and
  11 presentation checks pass. Collision adds792 checks (786 synthetic/inventory,
  6 retail). All eight CTest targets and the Release build pass at stabilization.
  Initial walking scene matches245,760 reference pixels; both binary audits pass.
  See `../reports/stabilization-0.1.26.md` for the complete validation record.

## What still prevents play

The real opening now establishes party/encounter provenance and creates Sol
and enemy48 with their native image/equipment/controller owners. Initiative
and caller debt execute. Native background ownership and the real absent
initialization-hook gate, appearance, enemy rows/ATB, BGM/initializer tail, fade,
startup waits, initiative message and wait poses execute. Next is the real
BattleScaduleMain enemy48 initialization hook and subsequent formation1000
monitoring under the frozen handoff.
After that come scheduler/ATB, command input/targeting, action/hit/status/RNG
execution, enemy decisions, completion and a field return that rebuilds events.
The headless simulation and desktop presentation remain separate seams.
Audio, saves and full menus also remain integration work. Field story execution
through the actual first encounter is proven; playable combat is not.

## Historical limitations assessment before the later opening milestones

The story target is now Map101 event10/block6/payload3464/opcode0x68 at833,
followed by field rendering and subsequent events/map transitions to establish
the genuine opening encounter party. Live Map101 entry is proven. Opus's effect7/72 contract from FFOracle commitc48ae62
now has native playback and350 passing imported effect cases. Full actor derivation and the decoded battle kernel follow that
proven state. FFOracle has resolved much of the old research backlog: formulas,
commands, progression, ATB/status and death/results now need native implementation
and conformance, not another reverse-engineering pass. Whole ChrAction/EneAction,
Counter, Cover, Reflect, Runic, Backup, counter stance and Escape are now decoded
and vector-covered in FFOracle. They remain largely unimplemented in FFSeraph.
The150 `fforacle.battle.action/1` vectors are imported and pending native implementation;
they are included in the current pinned1,900 pending count. See CONFORMANCE.md,
FFORACLE_RECONCILIATION.md and FIELD_RUNTIME.md.

Field movement and map collision now have a separate visible inspection fixture.
The keyboard branch and shared collision query are connected in that fixture.
The occupancy/hit/selection kernels are implemented with explicit state inputs;
persistent actors and appearance transitions now feed the event-loop fixture; live
general motor actions, dialogue dispatch, original process RNG parity and scripted
camera lifecycle remain pending. Map101's actual character/control/resource
bindings are connected; later story services still stop explicitly.
Battle command and target UI belongs with real player actors and supported actions.
The existing battle preview is preserved and unchanged by this checkpoint.

## Historical provisional timetable (2026-09-20)

The estimates below predate FFOracle0.10.0 and are retained as historical planning
context, not a fresh delivery forecast. Reduced research uncertainty does not
remove the native implementation/integration backlog. Re-estimate after the real
opening state and first supported action path are connected; no playable-prototype
date has been established in0.1.19.

These are planning judgments about focused active development time, not measured
completion forecasts, promises, or automatic work scheduled in the background.
Assume regular continued work, the supplied decompilation/assets remain usable,
and a deliberately small battle scope. Reference captures/tests from the original
game would reduce uncertainty. Keep the prototype's reduced scope explicit.

| Milestone | Estimated cumulative active work from here | At about15 hours/week |
| --- | --- | --- |
| One controllable original battle: targeting, basic attacks, required enemy response, HP changes and an encounter outcome | 60-150 hours | About4-10 weeks |
| A small opening field-to-battle-to-field slice | 160-400 hours | About3-6 months |

The first milestone can launch directly into a scoped battle. It excludes full
job/ability coverage, full menus, saves, audio/presentation polish and story
progression. It must use recovered battle rules, not a replacement combat model.
If the chosen encounter requires substantial scripting or unsupported status
behavior, either explicitly narrow the selected test encounter or revise the
estimate; do not silently invent behavior.

Major schedule risks are actual party/state provenance, dependencies buried in
large decompiled functions, RNG/ATB ordering, startup/event scripts, and divergence
that only appears when compared with original execution. The recent X/Y correction
shows why passing local tests alone cannot establish whole-engine correctness.

Re-estimate after the first complete action round trip. No defensible full-game
completion date or percentage exists yet.
