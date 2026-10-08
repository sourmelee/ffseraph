# FFSeraph development roadmap

Updated **2026-10-08**. Implementation baseline: **0.1.76 /
79fc95d172239b4df83c86bf964d8e7be3f562a4**.
Goal: a native PC game driven by recovered original Dimensions logic, playable
from New Game through the ending with supported input, presentation and persistence.

[Detailed dated timeline, evaluation and known full-game backlog](../reports/progress-assessment-2026-10-08.md).
[Current progress](PROGRESS.md). Historical estimates remain labelled historical.

## Current position

The actual opening has entered Map101 through its pending request, continued
through Map100/200/1/300 and established the first real encounter with Sol/member0.
Battle startup, fade/message, initialization/monitor scripts and the first enemy
turn execute. TARGET2 selects Sol with one RNG draw; ACTION0,1 queues Attack1.

Retain **frame4357 / Map300 / generation9 / game4 / phase2 before ChrActionExec**,
pending enemy5/action18/sequence2, savedPC6827. No damage, completed encounter
or field return yet. Free story-field control, playable combat, complete menus,
saves and audio remain ahead. No whole-game completion percentage is established.

## Dependency timeline

| Gate | Deliverable | Acceptance criterion | Broad effort |
|---|---|---|---|
| A1 | Execute pending action | Resume4357 through original ChrActionExec and reached start/play services; correct poses/motion/owners and retained retry behavior. | Small–medium |
| A2 | Complete first action | Original hit/damage/status/RNG/commit/apply/wait/end order; actual HP changes and scriptPC6827 continuation. | Medium–large |
| A3 | Playable player turn | Ready-player start, usable commands/targets/cancel, required Attack/Item/defense paths, HUD and feedback. | Medium–large |
| A4 | First encounter outcome | Original formation monitor/no-death/scripted ending and result state, without forcing ordinary KO victory. | Medium–large |
| A5 | EndBattle and persistence | Required rewards/writeback/result controls and resource/palette/sound/mode release in original order. | Medium–large |
| A6 | Real field→battle→field | Verified0x10003/init_reload rebuilds roots/actors/resources; post-battle boot uses persistent state and battle-end trigger. No old script survives. | Medium–large |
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

Recommended next choice: **A1, continue the actual queued enemy attack**.
Original HUD rendering is a reasonable presentation alternative. No current Opus
research blocker prevents the action-dispatch implementation.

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
