# FFSeraph progress assessment and development timeline

Assessment date: **2026-10-08**. Implementation baseline: **0.1.76**, clean
HEAD **79fc95d172239b4df83c86bf964d8e7be3f562a4**. This is a documentation
assessment, not a new gameplay release. No game instructions were implemented,
fixtures imported, expectations changed, or sibling projects edited for it.

The user selected FFSeraph with supporting research, a dependency timeline with
broad effort estimates, and the known backlog to a complete playable game.
The assessment uses the current tree, source guards, committed history and
recorded validation. Older estimates and isolated previews are kept distinct
from actual story execution.

## Evaluation

FFSeraph has crossed from isolated reconstruction fixtures into a continuous,
verified **New Game opening → real first encounter → first enemy Attack request**.
The important achievement is genuine state provenance: the map requests, event
roots, persistent party, resources and battle actors arise from original story
execution. The engine no longer needs a fabricated battle roster to reach this
point.

It is still an **opening preview with a partial native battle runtime**. There is
no integrated playable battle, applied combat damage, completed encounter, field
return, free story-field control, complete menu system, save/continue flow or
New Game-to-ending proof. Available original-engine research is much broader
than the native implementation. The main work is implementation, integration and
conformance, rather than another general reverse-engineering pass.

No defensible whole-game completion percentage exists. Versions are checkpoint
numbers, and vectors have unequal scopes and weights. Passing an isolated routine
with prescribed callees is not equivalent to implementing all of its live owners.
Unimported families, presentation, input and unseen story routes are also outside
the current inventory denominator.

| Area | Current assessment | Proven scope / important limit |
|---|---|---|
| Native foundation | Established | C++17 Windows build, original-format readers, fixed-width state, explicit retained boundaries, frozen inputs and regression reports. |
| Opening story | Proven through the current battle boundary | Real map lifecycle, scripted movement, dialogue, naming, money/item queries and encounter request; deterministic test confirmations are supplied at specified frames. |
| Field VM / scheduler | Partially conformant | Working route and focused contracts; original stack, complete references/waits/boots/commons and full frame parity remain incomplete. |
| Map/resource ownership | Proven for the opening route | Actual release/init/reset/load, images, actors, shadows and roots; battle reload, other stories and general variants remain pending. |
| Free field play | Separate fixture only | Walking/collision/talk kernels exist; story host does not yet connect free player movement or selection input. |
| Battle startup | Proven for actual formation150 | Real Sol and enemy48, models, initiative, background, appearance, ATB, fade/message, initialization and formation-monitor scripts. |
| First battle action | Request only | TARGET2 chooses Sol; ACTION0,1 queues Attack1. Active execution, damage and completion have not run. |
| Battle UI / control | Owners and preview subset | Numeric command owners and neutral gates exist; usable command/target input and original HUD remain pending. |
| Persistent gameplay | Initial state and numeric kernels | 21 members, tables, initial jobs/equipment/abilities, bags and wallets; full mutations, rewards, menus and shops are incomplete. |
| Presentation | Useful Windows preview | Actual field/battle assets, captions and some effects; broader effects/UI/audio and original raster fidelity are unproven. |
| Saves / full story / shipping | Not integrated | Contracts are available; native workflows, later chapters, ending, packaging and production validation remain ahead. |

## Exact current live state

The retained stop is **frame4357 / Map300 / generation9 / game4 / phase2**, before
**ChrActionExec active action dispatch**, scheduler driverstage6. This is a callee
boundary, not an unsupported field opcode that may be acknowledged and skipped.

- Enemy48 is actor5/object30; pending slot5 holds action18 (`0x12`), depth0,
  action sequence2, acting1. Attack command1 was requested by its actual script.
- Bank0/script48/mode4 has owner5/selected5, saved/local PC6827, current opcode
  `0x64`, frame sequence1/shared sequence2. There are38 completed instructions
  and4 popped earlier frames. The next script packet52 at6827 remains unexecuted
  while the pending action owns priority.
- Original TARGET packet `0a02` at6821 selects Sol0, consuming **one shared RNG
  draw even with only one eligible actor**. ACTION packet `64000001` at6823
  queues command1. No attack movement, action animation, damage or outcome yet.
- Sol0/member0/object31 remains at400,80,0; enemy48/actor5/object30 at156,140,0.
  Both are active, non-auto-release and drawable. Textures14/image13 and
  19/image532, background12, palette/animation/resource owners survive.
- Sol ATB is32/1440; enemy1584/1568, front row, charge16/11; turns0/1.
  Scheduler tick3/debt0, HP/MP timers344/344, wait0/flags0,72 completed Main
  frames/groups and73 gates. These are precise state counters, not completion
  percentages.
- The same21 persistent members,640 item/512 magic/645 monster definitions,
  50 command gameplay bodies, Map300 raster,33-event field root, field actors,
  banks and wallet300/0 survive. Command names/descriptions are not loaded for
  menu rendering. BGM31 is reserved; playback is not implemented.
- Last field source: **4238 / common257 / block11 / payload406 / opcode0x50**,
  packet `5001000001000101000201000301000401000501000600`, operands
  `150,0,0,2,31,18,2`. Its real encounter effect completed the handover.

The retained old field root is provenance/ownership evidence. It is **not** a
continuation strategy after battle: the verified reload contract requires a
rebuilt event system, and **no old event script survives battle return**.

Sources: [current handoff](../HANDOFF.md),
[0.1.76 validation](battle-request-0.1.76.md),
[native request scope](../docs/BATTLE_ACTION_REQUEST.md),
[source manifest](battle-request-source-manifest.json).

## Historical timeline

Dates below are documented milestone dates from [CHANGELOG](../CHANGELOG.md)
and reports. They are not necessarily commit dates. Git has no release tags,
and some early versions were committed together:0.1.18 is dated September20 but
appears in commit a459b10 on September21;0.1.28–34 were bundled at9584468;
0.1.36 was included with0.1.37 at1055c0d. There is no assumption of one version
per commit or of uninterrupted work on dates without a checkpoint.

| Date (2026) | Checkpoints | Result and scope |
|---|---|---|
| Sep19 | 0.1.0–4 | Native build/harness, original formation/BSC readers, bounded script execution and isolated ending/party-cleanup contracts. No real New Game encounter. |
| Sep19 | 0.1.5–8 | Character records, abilities, job growth, equipment and passive numeric foundations. Explicit snapshots/probes, not a live battle party. |
| Sep20 | 0.1.9–12 | Ability/knowledge/slot and linked-spell work extends initial-state derivation. |
| Sep20 | 0.1.13–16 | Original background/enemy visual and animation previews; sprite-axis correction. Presentation fixtures, not combat. |
| Sep20 | 0.1.17–18 | Scenario seeds and static map/event route readers establish evidence for the opening. Scheduling/encounter execution still absent. |
| Sep26 | 0.1.19–20 | 2,137 BSC vectors pass natively; real Map0 starts dispatching and gains palette logic; image ownership arrives0.1.21. Full battle services remain outside those VM vectors. |
| Sep27 | 0.1.21–23 | Live image bootstrap/ownership enables actual narration53 at frame52; explicit confirmation533 advances to effect0x25 at659. Original effect assets prepared, playback still pending at this checkpoint. |
| Sep27 | 0.1.24–25 | Room501 walking/camera preview with PC keyboard input; original controller integration follows0.1.26. Separate inspection scene with no live story corridor. |
| Sep28 | 0.1.26–28 | Stabilization, lossless intake of150 pending actions, collision/hit selection and persistent field-actor/motor contracts. Live opening still retained at659. |
| Sep29 | 0.1.29–31 | Original logo effect plays, wait releases660, key wait697, scripted removal737, Prologue title748. Explicit input700/800 advances the real script. |
| Sep29 | 0.1.32–35 | Map-init/request work reaches Map101 request831; MapSelect reset and character-image release independently verified. Stop832 before full destination lifecycle. |
| Sep30 | 0.1.36 | **Actual Map0→Map101 transition** through the pending request at832; old scene released and real destination roots/actors/images installed. |
| Sep30 | 0.1.37–38 | Destination actor6 visibility and elevation2 tiles execute at833, preserving requested direction0 and persistent state. |
| Oct1 | 0.1.39–41 | Camera/view, queued actor movement, actor waits and speed; FFOracle event-runtime handoff pinned. General scheduler parity still incomplete. |
| Oct5 | 0.1.42–44 | Fourteen actor steps complete; Map100 entered1082,300 gil awarded, real dialogue shown; Map101 entered again1396. |
| Oct5 | 0.1.45–48 | Elevated26-step queue, Map2001616, Map12254, map flags/offset/teleport/item418 query, then Map3002504 and eight-step camera-follow sequence2616. |
| Oct5 | 0.1.49–52 | Shake, genuine Map1/Map300 returns, stationary jumps, real name-entry lifecycle and member-name substitution. Sol accepted4000; named dialogue displayed4056. |
| Oct5 | 0.1.53 | **First genuine battle packet**4238/Map300/common257/block11/payload406/op50, with actual Sol/member0 party and formation150. |
| Oct5 | 0.1.54 | Actual effect6/45 runs32 ticks, releases4273 and hands over to battle mode4; stop4274 before BattleSceneInit/InitBtl. |
| Oct6 | 0.1.55–56 | Native battle state/RNG foundation and actual item/magic/monster tables; launchable opening preview. No action-family promotion. |
| Oct6 | 0.1.57–58 | Real maps/actors now draw behind text; tombstone/knight depth and stale stop-caption problems repaired. Gameplay boundary remains4274. |
| Oct6 | 0.1.59–61 | All21 persistent New Game members, actor numeric services and real scene/menu/script/resource owners installed. Still not combat. |
| Oct6 | 0.1.62–64 | Actual Sol stats/commands/model/equipment and enemy48 actor5/image532/animation/equipment created from the live encounter request. |
| Oct6 | 0.1.65 | Read-only battle art displays actual actor assets at labelled projected stationary anchors; live placement remains pending. Rendering preparation does not execute a battle action. |
| Oct6 | 0.1.66–69 | Initiative/ambush debt, background12, appearance/pose/wait, enemy row and original initial ATB setup. |
| Oct7 | 0.1.70 | InitBtl tail completes, reserves BGM31, updates original objects once and returns1 at4274. Stop4275 before fade. |
| Oct7 | 0.1.71–73 | Ten fade frames4275–4284, startup wait4285–4289, “Sneak attack!”4290–4349 and waiting poses4350. Stop4351 before BattleScaduleMain. |
| Oct8 | 0.1.74 | Actual enemy initialization and formation1000 monitor scripts execute; both actors gain original no-death flags. Stop4353 before CalcBattleFieldParam. |
| Oct8 | 0.1.75 | Native calculation/neutral status/death checks, ATB charge4353, queue4354, actual enemy turn4355 and HP condition4356. Stop at TARGET2/PC6821. |
| Oct8 | 0.1.76 | TARGET2 chooses Sol and ACTION0,1 queues real Attack1; stop4357 before active ChrActionExec. No applied damage, outcome or return. |

Key proof reports:
[Map101 entry](map-transition-0.1.36.md),
[first encounter packet](first-battle-0.1.53.md),
[battle handover](battle-handover-0.1.54.md),
[current first request](battle-request-0.1.76.md).

This sequence explains why many versions were needed for a short on-screen
opening: each establishes original state mutations, lifecycle order and a
retained boundary, rather than simply advancing the script cursor.

## Supporting research and project roles

| Project | Actual inspected checkpoint | Role and limits |
|---|---|---|
| FFSeraph | 0.1.76 /79fc95d172239b4df83c86bf964d8e7be3f562a4 | Native implementation, conformance and the live New Game→story→battle corridor; field return pending. |
| FFOracle (`../Python`) | 0.16.2 /b962eb16829c730d346c5604513eac674957430d, clean | Authoritative recovered models, executable specs and portable vectors. Latest state was reviewed read-only, not silently consumed. |
| FFSmith (`../Engine`) | 0.5.0 /75412626fc4f715e4b668ff6e5d566b621e70df4, clean | Broader visual prototype and useful asset/platform references. Its approximate battle timing/damage/rewards do not establish native original-gameplay conformance. |

FFSeraph gameplay remains pinned to **FFOracle0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96** and its recorded input hashes.
Existing event/battle contracts explain the next native implementation. The
latest0.16.2 graphics/UI/save guidance is available for separate, deliberately
frozen intakes. FFOracle's reported447 tests were not rerun by this assessment.

Authority available now:

- [Event VM/field contract](../../Python/docs/development/contract_ffseraph_event_vm.md):
  scheduler, stacks, waits, triggers, boot, commons, references, frame ordering,
  map select/load/reload. Its verified reload coverage supersedes older
  battle-document wording that reload was decompile-only.
- [Battle-core contract](../../Python/docs/development/contract_ffseraph_battle_core.md):
  initialization through ATB/scripts/actions/reactions, results/progression,
  EndBattle and field return. Consume the models in dependency order.
- [Save contract](../../Python/docs/development/contract_ffseraph_saves.md):
  original normal/suspend records, checksums, summaries, loading and preserved
  unnamed fields. FFSmith's FSAV format is not the original save contract.
- [Graphics guidance](../../Python/docs/development/engine_notes_0_16.md):
  original UI atlas/gradient, character/weapon/status/effect image binding and
  asset conversion. New graphics evidence is labelled DEC/DATA, not new ARM
  gameplay coverage. Converted assets need their own frozen manifest.

Current contracts identify **no known event-system or battle-core research
blocker for advancing the story**. This does not promise every unseen retail
path will be trouble-free. Narrow residues are documented: which retail member
record a scripted JOIN_PARTY associates; stopping an already active BG_EFFECT
with nonzero stop mode; some mover/passability timing; exact original generator/
clock seeding; unused format fields. Unknown field names with pinned behavior
are not implementation blockers. See the contracts' gap-analysis sections and
[current unresolved questions](../../Python/docs/reverse_engineering/unresolved_questions.md).
None is the present enemy48 action-dispatch boundary. Escalate only a precise
live contradiction or missing semantic, with exact state and packet evidence.

## Future timeline: dependency gates and broad effort

These are **planning judgments**, not measured delivery promises or calendar
dates. Each band estimates additional work after its prerequisites are satisfied,
not cumulative time from0.1.76. The assumed capacity is one sustained full-time
implementation stream, with supporting research/review available; actual session
cadence may differ. They assume regular focused development, the recovered contracts/assets
remain usable, and scope stays faithful to the original. They do not imply work
will run unattended between user sessions.

Effort bands: **S** roughly1–3 focused development days for bounded work;
**M** roughly1–2 weeks for a connected subsystem; **L** several weeks for multiple
owners/branches; **XL** several months for broad integration and route coverage.
Early gates have medium confidence in order, low confidence in duration. Later
estimates are lower confidence. Bands overlap, cannot be added into a credible
whole-game ETA, and should be revised after actual action/return integration.
Each gate may require several smaller verified commits.

```mermaid
flowchart TD
    A[0.1.76: real Attack queued] --> B[Execute and complete first action]
    B --> C[Playable player turn and encounter]
    C --> D[Original encounter outcome and EndBattle]
    D --> E[Verified reload and real field return]
    E --> F[Free field play and saveable prototype]
    F --> G[Menus progression and broader combat]
    G --> H[Chapter routes through ending]
    H --> I[Full-game validation and PC release]
    J[Field contract reconciliation] --> E
    J --> F
    K[HUD effects audio and PC services] --> C
    K --> I
```

| Gate | Next deliverable | Dependencies / acceptance | Effort judgment |
|---|---|---|---|
| A1 | Execute pending action18 | Resume4357; native ChrActionExec→reached EneActionStart/SetPlayAction, original pose/motion/effect ownership. No copied stores on retained retries. | S–M; recommended next bounded milestone. |
| A2 | First complete physical action | Original target/hit/damage/status pending→commit→apply order, RNG trace, HP feedback, waits/action cleanup; resume actual scriptPC6827 at the correct point. | M–L; reassess after A1. |
| A3 | Usable player turn | Real ready-player start, command/target menu, keyboard selection/cancel, Attack and required defense/item paths, status/gauge/damage feedback. | M–L; HUD can proceed alongside A1/A2. |
| A4 | Correct first encounter outcome | Original formation monitor, no-death rules, action completion and scripted phase/result path. Do not force ordinary KO victory onto this scripted encounter. | M–L; depends on A2/A3 and reached status/reaction services. |
| A5 | Native EndBattle and persistence | Correct outcome-dependent rewards/writeback, result controls, release order, palettes/sound/mode transition. Isolated cleanup snapshots are reused, not mistaken for integrated completion. | M–L. |
| A6 | First real field→battle→field cycle | Original0x10003/init_reload rebuilds events/actors/resources and post-battle boot/persistent-state flow; no old script resumes. Advance to the next real field boundary. | M–L; field reload/stack reconciliation is a prerequisite. |
| B1 | Freely playable field slice | Real player movement and talk/select input, actor/hit/range triggers, exits/encounters and full frame ordering in the story host. | M–L; existing motor/collision kernels reduce scope. |
| B2 | Saveable prototype | Title/New Game/continue, original save/suspend/load reconstruction, basic options, required menus and stable input; repeatable opening battle and return. | L; separate frozen save intake, after persistent/transient ownership is reliable. |
| C1 | General combat and progression | Remaining actions/status/reactions/AI, rewards/EXP/AP/jobs/equipment/spells/items and general outcomes; broad native vector replay. | L–XL; many incremental commits, not a single patch. |
| C2 | Complete field/menu systems | Scheduler/refs/boots/commons, remaining actor/map operations, shops/menu workflows and chapter/story loading. | L–XL; prioritize earliest actual route and reuse conformant kernels. |
| D1 | Story coverage through ending | Both party routes/splits/rejoins as required, chapters/world-map/transport, bosses, final battle, ending/credits and save/load at real checkpoints. | XL; no credible completion date before a route inventory and earlier gates. |
| D2 | Production PC release | Audio/presentation coverage, application/options/input/asset errors, packaging and performance/resource-lifetime soak tests; supported-platform acceptance. | L–XL, partly parallel; Windows first, other platforms are separate scope. |

The first useful **playable battle prototype** is A3/A4, not the current stationary
preview. The first **integrated story prototype** is A6/B1. A **saveable prototype**
is B2. A **complete playable game** requires D1 with all systems its routes use,
then D2 quality validation. These gates should remain separate in progress reports.

## Comprehensive known implementation backlog

This is the known backlog at the baseline, including partially implemented
systems. It is not a claim that every original function or unseen retail branch
has already been enumerated. A later route/asset/service coverage ledger is needed
to turn whole-game breadth into individually verified requirements.

### 1. Battle action, formulas and scheduler

- Pending action dispatch, ChrAction/EneAction start/update/finish, original
  record/stack/priority rules and reached movement/pose/action timing.
- Every target mode/list/buffer beyond reached TARGET2; player, default,
  magic/item/party requests, restrictions, taunt/cover/alternate routing and
  status-effect release. A scoped native leaf does not promote the full family.
- Physical and magical attack parameters, hit/critical/swing/cast calculations,
  defense/row/range/element/race modifiers, signed/overflow/clamp semantics,
  fixed/special/scripted damage, healing and MP use/restoration.
- Pending result construction, commit/apply ordering, actual HP/MP/status writes,
  damage feedback and source/target identity through completion.
- END_ACTION, ATB reset/action waits, script continuation and all active scheduler
  branches. Current neutral/inactive paths are not whole-BattleScaduleMain proof.
- Status intervals/expiry and simultaneous-effect ordering; regen/poison/songs,
  Confuse/Berserk and other required ailments; active counter cleanup/hooks.
- Death/revival, dead scripts/flags/clearing, no-death exceptions, party/monster
  living checks and formation-monitor sequencing.
- Counter, Cover, Reflect, Runic, Backup, counter stance and other reaction
  ownership, including nested target/action/RNG/wait behavior.
- Automatic enemy/player commands and AI/Fusion-related mechanics from separate
  frozen intakes when needed; do not copy FFSmith battle approximations.
- Escape timing/eligibility/results, ordinary victory/defeat and special scripted
  endings; every battle phase and scene/mode-change stop rule.
- General commands/abilities/magic/items, command-memory/member mutation and
  all150 currently pending whole-action vectors.

Relevant native guards: [scheduler start](../src/battle_scheduler_start.cpp),
[request](../src/battle_action_request.cpp),
[scheduler Main](../src/battle_scheduler_main.cpp),
[script runtime](../src/battle_script_runtime.cpp).

### 2. Battle control, results and return

- Non-neutral menu/widget input, ready-player action start, command and target
  selection, cancellation, unavailable-command reasons and item/ability lists.
- Status/HP/MP/ATB panels, target cursor, battle messages, damage/status feedback,
  results/reward panels and all init/update/draw/close owners used by them.
- CheckBattleEnd, original result bits and outcome-dependent drop/pool/reward
  handling; EXP/AP/JP, learned abilities, level/job gains and bag/wallet writes.
- Live party HP/MP/status/equipment/command writeback and cleanup, preserving
  original recovery quirks. The tested snapshot API is not whole-EndBattle proof.
- Original scene-owned resource/controller/object/script/menu release ordering,
  palette restoration, sound transition and return/title mode selection.
- Reload0x10003/init_reload, battle-end trigger and boot from persistent state.
  Rebuild the event system; prove the original post-battle story resumes through
  new roots, not by retaining or acknowledging the old battle-calling script.
- Repeat encounters, normal victory, loss/game over, Escape and special outcomes
  as separate live branches, beyond this first scripted encounter.

Sources: [battle Main](../src/battle_main.cpp),
[isolated cleanup](../docs/BATTLE_CLEANUP.md),
[field reload/load host](../src/field_story.cpp).

### 3. Field VM, event records and frame protocol

- Reconcile all six partially conformant subsystems in
  [FIELD_RUNTIME_RECONCILIATION](../docs/FIELD_RUNTIME_RECONCILIATION.md): data
  machine, event list/records, script frame, MoveEventScript, scheduler and frame.
- Original ten seven-word record slots, raw/stale wait storage, exact overflow,
  duplicate-ID behavior and seventeen-word script protocol. Current depth256
  guard differs from original10; duplicate IDs are refused.
- Original execution until actual yield; the current10,000-command guard is
  explicit debt, not permission to insert silent yielding.
- Full operand/operator/reference semantics, including target0 operator-table
  behavior; character/event/map/member/item/timer references from the contracts.
- Indexed scheduler order, one synchronous chain, parallel records, synchronous
  drop, wait suspension, call/return, mode/scene stop and stack handling for
  every path, not just the opening subset.
- Complete trigger producer/order/queue rules, same-frame versus next-frame
  timing, non-consuming matches, whole-queue discard and pause-end delivery.
- All boot/activation classes: call-only, select, active/passive hit, auto,
  parallel, range trigger/always/select and original no-start byte.
- Engine-run common events with actual execution side effects/stacks, not pure
  queries; complete waits for called chains, actor actions, input/sound/dialogue/
  menus/modes and timers.
- Original frame order for map-name/script timers/save/suspend/background/player
  control and other pause providers; keep current proven actor/resource/bank work.
- Complete native replay of scheduler/frame/calls/references/reload and the
  remaining imported/reference families, without modernizing original quirks.

### 4. Playable field and map ownership

- Connect existing keyboard/controller/motor/collision kernels to actual story
  player ownership. The live host currently refuses free player movement.
- Connect select/talk input and active/passive/range hits to original event order.
  The live range scan currently supplies selectPressed=false.
- General NPC movement/AI, appearance, command queues and animation/image/speed/
  flags/naming/passability actions beyond the implemented opening subset.
- Required nonflat terrain/layer/wrap/attribute movement, moving/turning jumps,
  offsets and remaining actor action types; preserve exact movement completion
  and collision-trigger timing. Room501 walking/NPC interaction is a fixture.
- Doors/exits/warps, player-controlled map changes, random encounter production,
  field hazards/disease, map names/timers and remaining frame work.
- Remaining map/tile/fill/flags/palette/tile-animation/camera/view/scroll branches,
  intermediate presentation and background animation.
- Original distinction between select/load/continue/reload, persistent actor
  association, event/character roots, image/resource references and cleanup in
  every reached lifecycle. Do not replace teardown with an empty fresh scene.
- Scenario/story changes and other map packs: current host is scenario0/story0
  with story-change loading guarded. Extend pack/table ownership from actual
  requests, not direct destination fixtures.

Sources: [live story host](../src/field_story.cpp),
[motor limits](../src/field_motor.cpp),
[walking scope](../docs/FIELD_WALKING.md),
[map lifecycle](../docs/FIELD_MAP_LIFECYCLE.md).

### 5. Persistent party, inventory, progression and menus

- Event-driven party/recruitment/split/rejoin/side/player-data/progression
  mutations, persistent member associations and row/formation/control changes.
- Inventory add/remove/use, three bags/slots, caps and consumable effects; magic/
  ability knowledge, castability, command-memory/list mutation and regrant rules.
- Equipment eligibility, equip/unequip/optimization, recalculation and relevant
  menus. Initial numeric equipment derivation already exists and should be reused.
- Job switching, limits/mastery/AP/JP, EXP/level gains, learned entries, ability
  allocation and passive/command updates. Initial job/stat/slot kernels already
  pass their recorded cases; award/progression families remain pending.
- Complete original menu init/update/input/draw/close and pause/resume flows:
  items, magic, equipment, jobs/abilities, status, party, shop, save/load/options.
  The live host currently accepts name-entry menu15, not all menu modes.
- Dialogue choices, append/system messages, other name/choice providers and
  names/descriptions for command/menu rendering. Existing narration/name
  substitution and fresh message services do not complete all dialog families.
- Shops: original stock/list/pricing/caps, buy/sell/item/magic transactions and
  shop-event/UI lifecycle. All120 frozen shop vectors remain pending.
- General reward/persistent-state validation across menus, chapter changes and
  repeated battles; prevent partial mutation when a service retains a boundary.

### 6. Saves, continue and suspend

- Freeze and import the dedicated current save contract and ARM vector families.
  There is no integrated native save module at the baseline.
- Original save.bin layout, slot records, header preservation, checksums,
  metadata/summary quirks, normal/suspend/autosave rules and unnamed fields.
- Native storage paths, create/read/write/error handling, slot UI and title
  continue; native round trips and original-format compatibility checked separately.
- Restore persistent data and reconstruct transient map/actor/resource/event
  owners at the correct lifecycle point. Saving does not serialize live native
  pointers or authorize resuming stale post-battle scripts.
- Real story checkpoints, menu/save restrictions, suspend/resume and corrupt/
  missing slot behavior. Verify repeated load and progression, not only serialization.

### 7. Graphics and presentation

- Original HUD/menu/window gradient, system atlas/animation, icons/cursors,
  status/command/target/result displays and complete text presentation.
- Active battle object movement, standalone animations, particles/effects and
  their manager update/release paths. Current neutral manager tails stop at
  nonempty unsupported owners.
- Actor/target/monster/weapon/special/status image bindings, weapon bank2,
  status bank6, nested effects, interpolation/environment colors, combat palette
  events, rotations/blends/transforms and supported variants.
- **Known parser debt:** effect section23 has nine-word/36-byte records;
  current unsupported variant parser assumes4 bytes. Variant-free opening
  playback is unaffected, but fix it before consuming variant effects.
- Field background/tile animation, terrain/oblique clipping and layering,
  minimap/HUD, additional wipes/fades, encounter event layers and palette phases.
- Preserve already fixed sprite axes, tombstone/knight depth and stop captions.
  Establish visual comparisons for new paths rather than assuming screenshot
  similarity proves Android raster parity.
- Decide/test desktop text scaling/localization, viewport/aspect/resolution,
  sampling and animation cadence. English language1/Windows fonts/GDI+ flat2D
  are current PC choices, not proof of full original presentation.
- Separate manifests and validation for any newer converted asset pack; do not
  mix moving FFOracle asset outputs into a frozen gameplay milestone.

Sources: [story renderer](../docs/FIELD_STORY_RENDER.md),
[battle renderer](../src/battle_render.cpp),
[Main-tail ownership](../src/battle_main_tail.cpp),
[effect parser](../src/field_effect.cpp),
[0.16.2 review](fforacle-review-0.16.2.md).

### 8. Audio and PC application services

- Original SoundCtrl init/update/synchronization and independent sound clock;
  consume BGM/SE reservations using the verified lifetime/wait contract.
- Audio decode/stream/mix/loops, volumes/fades, effects lifetimes, stop/restart,
  battle/field music transitions and pause/resume. Current reservations are
  logical only; the preview does not play audio.
- Production title/application flow, options and supported keyboard/controller
  input, remapping, focus behavior and usability beyond inspection hotkeys.
- Fixed stepping/catch-up/pause choices, rendering responsiveness and deterministic
  simulation seams. Current33ms timer is a preview choice.
- Asset discovery and actionable missing/corrupt-data errors, save/config paths,
  logging/crash diagnostics, packaging/install/update strategy and clear runtime
  asset requirements.
- Windows release/performance/long-session resource tests. Additional operating
  systems, mobile parity or enhanced features need a separate scope decision.

### 9. Whole-game route coverage and completion

- Build a route ledger of scenario/chapter/map/event services, formations/hooks,
  commands/jobs/items/status/reactions and asset bindings actually required.
- Advance each real route until its earliest retained boundary; implement from
  existing authority and add focused tests plus a reproducible live trace.
- Required chapter/story-pack loading, split/rejoined parties, world-map and
  transport systems, progression gates, shops/menus and major boss sequences.
- Correct ordinary/scripted victory, defeat/game over, Escape and special
  encounter outcomes; final battle, ending and credits.
- Save/load/suspend at real checkpoints, persistent story flags/wallet/bags/
  members, side-route behavior and no-softlock progression across the full game.
- Native replay of all consumed families; progressive intakes for reference-only
  and newer AI/Fusion/win/save/graphics families, with expectations preserved.
- Original/runtime comparison where feasible, deterministic injected RNG/order
  checks, resource-lifetime/repeated-transition tests, presentation/audio/input
  checks and full-route regression. A zero-pending VM inventory alone would not
  establish a complete playable game.

## Frozen inventory and validation baseline

The numbers below were recomputed from the **committed0.1.76 inventory logs**,
not inferred from older intake summaries or current upstream fixture counts.
They are native record classifications, not unique assertions across all tests.

| Native battle/progression input | Passing | Failing | Pending | Total |
|---|---:|---:|---:|---:|
| bsc_vm_vectors.json | 2,137 | 0 | 0 | 2,137 |
| job_oracle_vectors.json | 180 | 0 | 360 | 540 |
| battle_oracle_vectors.json | 152 | 0 | 784 | 936 |
| command_oracle_vectors.json | 30 | 0 | 124 | 154 |
| shop_oracle_vectors.json | 0 | 0 | 120 | 120 |
| action_oracle_vectors.json | 0 | 0 | 150 | 150 |
| Total | **2,499** | **0** | **1,538** | **4,037** |

Job passes are SetJobStatus60/Passives60/slot30/selected-ability30. Pending job
work is AddAp180, AP-enable60, AddExp30, LevelUp30, LearnLv30 and mastery30.
Battle passes are equipment24/loaders18, numeric timer/actor leaves, startup
ATB/wait, screen/shake/background and isolated script-start/action-wait records.
Command passes are30 btlability records; separately tested command-enable leaves
are not automatically counted as selcmd family passes.

| Native field input(s) | Passing | Pending |
|---|---:|---:|
| scene200, screen300, message300 | 800 | 0 |
| handover180 | 120 | 60 |
| sched217, frame231, calls237 | 0 | 685 |
| evref300, reload140, mapinfo200, select300 | 0 | 940 |
| hits300, vmop200, op200 | 0 | 700 |
| flow250, dialog250, subref200 | 0 | 700 |
| Total:17 lossless transports /4,005 records | **920** | **3,085** |

Field failures are0. Passing message/screen/scene/handover records have their
declared prescribed-callee scopes; they do not establish whole-frame parity.
Existing field_vm/party/side/prog/pdata/hazard and producer/sentence snapshots
include reference-only inputs or separate native leaves. They are not silently
included as passing imported families. Effect suites separately report350 passes.

Latest **recorded execution validation**, from
[0.1.76 report](battle-request-0.1.76.md): Release build and all66 CTest targets
pass,0 failures,208.94 seconds. Existing327 core/302 retail field/62 walking/
792 collision/553 actor checks and68 map-lifecycle cases remain green. New6
grouped source-derived request checks are separate from ARM inventory totals.
373 frozen hash references verified (368 implementation/5 historical review;
not373 unique files/tests); three actual previews were inspected. This assessment
does **not** claim a fresh build or full test rerun.

Exact eight-file native pins:

| Input | SHA-256 |
|---|---|
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

Full inherited field/ARM/source pins:
[battle-request-fixtures.json](battle-request-fixtures.json),
[field-runtime manifest](field-runtime-0.13.0-manifest.json),
[source manifest](battle-request-source-manifest.json).
The additional frozen0.13.0 auto.py SHA is
fbeedd4c9e0578e06fca4b907301d2ca0057610ab77c5a9dc236aec5aad436df.
The current opening executable SHA is
7e87c61fc264b8668c6a13c9791ebb4f9e8c589b0a9436c0be8ecf63fa28564b.

## Risks, decisions and next checkpoint

The largest schedule risks are active action/manager integration, original event
record quirks on reload, player UI/controls, and breadth of later story paths.
Every newly executed active branch may expose several nested owners. Strong
leaf evidence reduces uncertainty but does not remove that integration work.
Exact original RNG/raster/audio preservation is a distinct fidelity objective
from a playable native port; record choices explicitly rather than claiming parity.

Recommended next implementation: **A1, resume the live pending enemy action**.
An original battle HUD milestone is the reasonable presentation alternative.
Continue asking the user to choose at coherent checkpoints. Do not switch to a
synthetic scene or begin several versions in one accumulating dirty tree.

Each implementation checkpoint should record: starting/ending HEAD, exact live
start/stop, native mutations and owners, authority/pinned hashes, passing/pending
classifications, focused tests and the appropriate Release/current CTest checks,
previews where relevant, next boundary and whether it is implementation or a
precise Opus question. Provide a GitHub Desktop Summary/Description. No push or
sibling edits are authorized by this assessment.

Documentation audit found stale current pointers/counts in PROGRESS, ROADMAP,
README and reconciliation sections. They are refreshed by this documentation
checkpoint. Historical reports, estimates, fixture expectations and test logs
remain historical and unchanged. Assessment checks passed:370 document file links and64 frozen input hash
references, with historical progress sections preserved and the executable hash
unchanged. These checks are separate from the prior373-reference gameplay audit.
Documentation checks and final tree state are recorded in [assessment validation](progress-assessment-2026-10-08-validation.json).

**Re-estimation gates:** first complete action, controllable encounter, correct
EndBattle/reload, freely playable/saveable field slice, then a chapter route
inventory. Until those gates, a full-game date would overstate the evidence.
