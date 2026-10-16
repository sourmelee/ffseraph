# FFSeraph development roadmap

Updated **2026-10-16**. Implementation baseline: **0.1.86**.
Goal: a native PC game driven by recovered original Dimensions logic, playable
from New Game through the ending with supported input, presentation and persistence.

[Detailed dated timeline, evaluation and known full-game backlog](../reports/progress-assessment-2026-10-08.md).
[Current progress](PROGRESS.md). Historical estimates remain labelled historical.

## Current position

The actual opening now executes Sol's selected Attack through original movement,
Fusion eligibility, damage/effects, parent completion and ATB restart. The original
formation monitor requests scripted end. The fade and EndBattle now save Sol's
HP10/MP21 and dispose battle images. Same-frame scene teardown/field initialization
now complete at5302. The actual request reloads Map300 at5305; new boot events
execute FullHeal at 5306, join Diana/Glaive at 7870 and enter Map 301. Retain
7937 in the actor motor after common 280 returns: implement the original
chip-0 fallback for disabled tile layers, then continue this same story.
No old battle-start script survives. See [party ownership](FIELD_PARTY_JOIN.md)
and [first return](BATTLE_RETURN.md).
Attack is usable; other commands and full HUD/audio still need implementation.
See [player action](BATTLE_PLAYER_ACTION.md) and [ending](BATTLE_END.md).
The0.1.83 presentation intake corrects movement rounding, effect clocks and raw
facing using committed FFOracle0.19.0 evidence;200 movement vectors pass and400
remain pending. Equipment intake remains deferred until relevant.
A1–A6 remain the authorized corridor, with coherent commits between milestones.

## Dependency timeline

| Gate | Deliverable | Acceptance criterion | Broad effort |
|---|---|---|---|
| A1 | Execute pending action | Implemented through original swing/effect release at4369; deferred HP application belongs to A2. See0.1.77 validation. | Checkpoint validation |
| A2 | Complete first action | Implemented for the actual first enemy hit through4393, HP71→63 and both stacks cleared. See0.1.78 validation. | Checkpoint validation |
| A3 | Playable player turn | Command/target/cancel/charge and real selected Attack complete in0.1.81. Defend child is covered in focused tests; broader commands/HUD/feedback remain. | Medium–large |
| A4 | First encounter outcome | Scripted F0/phase6 and its original fade complete in0.1.82, without forced KO victory. Broader outcomes remain. | Scripted route implemented |
| A5 | EndBattle and persistence | Actual party writeback, actor-template/image release, BGM stop and mode request complete in0.1.82. Scene teardown/field controls complete in0.1.84; general rewards/results remain. | Medium–large |
| A6 | Real field→battle→field | First scripted cycle proven in0.1.84. Actual request reloads Map300; fresh roots reach FullHeal. Repeat encounters and general outcomes remain. | First cycle implemented |
| B1 | Free story-field play | Real movement/talk/select input, NPCs/hits/triggers, exits/encounters and reached frame order; reuse tested kernels. | Medium–large |
| B2 | Saveable prototype | Title/New Game/continue, original save/suspend/load, essential menus/options and repeatable battle/return. | Large |
| C1 | Broad combat/progression | Remaining actions/status/reactions/AI, general outcomes, EXP/AP/jobs/equipment/abilities and native vector coverage. | Large–very large |
| C2 | General field/menu runtime | Original records/scheduler/waits/boot/commons/references, actor/map operations, shops and chapter/story loading. | Large–very large |
| D1 | Complete story routes | Required split/rejoin/chapter/world-map/transport/boss routes, final battle, ending/credits and persistent checkpoints. | Very large |
| D2 | Production PC quality | Audio/effects/UI/input/options, asset/error handling, packaging and performance/repeated-transition validation. | Large–very large; partly parallel |

Bands estimate additional effort after prerequisites, not cumulative time from
0.1.76. Assume one sustained full-time implementation stream with supporting
research/review available; actual session cadence may differ.
Planning bands describe focused active development: small approximately1–3 days,
medium approximately1–2 weeks, large several weeks, very large several months.
These are low-confidence judgments, not calendar deadlines or automatic background
work. Gates overlap and cannot be added into a credible whole-game ETA. Re-estimate
after a complete action, controllable encounter, reload and saveable field slice.
Each gate can require several smaller coherent verified commits.

The playable battle gate is A3/A4, the integrated story slice is A6/B1, and the
saveable prototype is B2. The full game requires D1 and production validation D2.

## Work alongside the live corridor

| Workstream | Remaining work | Dependency |
|---|---|---|
| Field contract reconciliation | Six partial core subsystems; original10-record/stale-slot semantics, depth256/10,000-command guards, refs/boot/common/waits/frame behavior. | Reliable reload and general story play. |
| Battle HUD/effects | Original status/command/target/results rendering, active objects and image/effect bindings. | A3; keep simulation headless-testable. |
| Audio | SoundCtrl/backend/decoding/loops/fades/lifetimes beyond current logical reservations. | Can progress alongside combat; required for production presentation. |
| Saves/menus | Workflows and original serialization; reuse initial member/ability/equipment kernels. | Separate frozen save intake after reliable persistent ownership. |
| Route coverage | Chapter/map/event/formation/action/asset ledger and real regression routes. | Makes whole-game breadth measurable. |

Current authorized next work: **A4–A6, scripted battle end, EndBattle and verified field reload**.
Connect original command/charge/action flow and presentation without replacing
the real encounter. No current Opus research blocker prevents this implementation.

## Remaining system inventory

The [detailed backlog](../reports/progress-assessment-2026-10-08.md#comprehensive-known-implementation-backlog)
includes partial systems as well as wholly missing ones:

1. Action records/stacks/priority, target/request modes, physical/magic/special
   resolution, result application, status/reactions/death/escape, active scheduler,
   automatic AI/commands, completion and remaining battle phases.
2. Battle control/HUD/results, rewards/writeback, ownership release and original
   reload/boot. Isolated cleanup snapshots are not integrated EndBattle.
3. Field data/records/script-frame/scheduler protocol, triggers/waits/boot/commons/
   references, frame/pause providers and pending native replay families.
4. Free field input/talk/hits, NPC/actor action/appearance, terrain/layer/wrap/
   hazards/encounters, map/view/animation variants and story-pack changes.
5. Party/recruitment/split/rejoin, inventory/use/equipment, jobs/EXP/AP/abilities/
   magic/commands, full menus/dialogue choices and shops.
6. Original normal/suspend/autosave records, checksums/metadata, slot UI,
   continue/load and transient field-state reconstruction.
7. UI atlases/windows/icons/text, active object/effect/weapon/status bindings,
   variant records, graphics/animation/palette/clipping/wipe branches and assets.
8. Audio/backend, production application/input/options/assets/errors/save paths,
   packaging and performance/platform validation.
9. Chapter/world-map/transport/boss/final/ending/credits coverage, repeated
   play/save/load and whole-game state/resource/presentation regression.

Windows is the current target. Other platforms or enhanced/remastered features
need a separate scope decision. Inventory completion alone is not whole-game proof.

## Authority, intake and checkpoints

FFSeraph owns native implementation and the live corridor; FFOracle owns original
semantics/specifications/vectors. FFSmith is useful asset/presentation reference,
with approximate gameplay kept distinct from original authority.

Gameplay remains pinned **FFOracle0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96**. Current upstream0.16.2/
b962eb16829c730d346c5604513eac674957430d was reviewed read-only. Event/battle/save
contracts and graphics guidance are available. Consume deliberately frozen inputs;
do not chase moving siblings, alter expectations, mix assets or opportunistically
import AI/Fusion/win families.

Latest native inventory: **2499 passing/0 failures/1538 pending** across six
battle/progression transports; field **920/0/3085** across17 transports; effects
separately350 passing. All150 whole actions remain pending.
[Current validation and pins](../reports/battle-request-0.1.76.md).

Each implementation milestone needs the appropriate Release/current CTest,
field regressions, source/ARM fixtures, exact frozen hashes, diff checks and
live trace/previews. Report scoped counts, never an invented unique total.
Checkpoint coherent milestones and provide GitHub Desktop Summary/Description.
Do not push or edit FFOracle/FFSmith.

Ask Opus only for a precise source/ARM/vector contradiction or missing semantic,
with exact frame/map/event/block/offset/packet/state/functions and the smallest
needed output contract. Missing native coverage with clear existing authority
is ordinary implementation work.
