# FFSeraph development roadmap

## Player-facing 0.3.x work — 2026-12-22

Agreed after 0.3.1, in this order (fixes first):

1. Done in 0.3.2: the New 3DS stack crash, console crash reports and
   symbols, Save Transfer step limits, Options → Graphics (Mobile assets by
   kind and their device export), Options → Game data, the frame-rate overlay,
   Screen fit with Zoom, Save Transfer cards on both devices, and Save
   Transfer on PS4 and PS Vita (compiled; hardware run pending).
2. New 3DS bottom screen: done on `main` (status page; party menu and shops;
   battle party, enemy and command windows; taps, drag scrolling, sleep).
   The party menu's main page has a compact 320×240 layout; its other pages
   still use the scaled 640×384 design. Android second displays share the
   same code.
3. New 3DS screen flip: done on `main` as **Swap screens** (game and
   dialogue on the touch screen, status page on top). The game's text at
   320×240 needs a hardware look.
4. A PS4 crash report like the New 3DS and Switch ones: done in 0.3.6
   (`src/console_crash.cpp`); a console run has to confirm the register
   layout.
5. Done in 0.3.5 and 0.3.6: the UI overhaul (hand cursor, directional
   input, name screen; then the three menu looks with every menu laid out
   per look, Boosts and typed dialogue).
6. Done in 0.3.7: menu polish, the last screens per look, battle
   and dialogue text on small screens, and FreeBSD packages.
7. Done in 0.3.9: a library of games made with FFArchitect in the launcher,
   with their own names, saves, pictures and music ([Games](GAME_LIBRARY.md)),
   a font with Greek, phone-style stand-ins for F1, and the Wii U preview.
   There is no 0.3.8.
8. Next: a hardware round on every console and handheld, then the small
   finish items it turns up.
9. New consoles (owner decision, 25 December): Wii U, then PS3, then Xbox
   360, each released when it works, and 0.4.0 once all three are out. All
   three are big-endian PowerPC machines. **Wii U** is in 0.3.9 and played
   in Cemu, and **PS3** follows in the next release, played in RPCS3; console
   runs have to confirm both. [Wii U](WIIU.md), [PlayStation](PLAYSTATION.md)
   **Xbox 360** builds on branch `xbox360` and has not run. [Xbox 360](XBOX_360.md)

## Current agreed direction: corpus-driven capability batches — 2026-10-30

Use the whole retail corpus to classify unsupported boundaries, rank generic
capabilities, implement the original abstraction, rerun the corpus and admit
every sibling that now passes full conformance. Retail spells are specimens,
not the implementation queue. Retain historical pins, deterministic replay,
deep representative proofs and separate presentation adoption.

The first strategy review is committed;0.1.151 implements generic BSC targeting
and0.1.152 integrates flat NPC automatic movement. The live route now reaches
13835/map500/tile33,33 in Lux's arrival scene, its tenth distinct map. The next
priority is the generic dialogue/display-control family0x30/0x31, consuming
confirmed Oracle stores/message/text contracts. See
[the live route](../reports/castle-lux-route-152.md). Commit every completed
milestone locally at the user's request; never push. See
[the full review](../reports/coverage-strategy-first-milestone.md) and
[ranked capabilities](../reports/battle-capability-priorities.md).

Track admitted/unsupported retail records, capability classes and completed
families, live story/map boundaries, naturally exercised battles, active menus /
progression / saves, consumed Oracle contracts and genuine original-behavior
blockers. Never invent an overall whole-game completion percentage.

## Historical agreed direction: subsystem batches (2026-10-23)

As of2026-10-23, the user chose bounded automatic capture first, followed by a
combined battle-command batch: equipment, Change and spell selection. The next
field family is owned event/actor/root queries, including the reported castle
entry stop. See [the batch plan and evidence ledger](DEVELOPMENT_BATCHES.md) and
[automatic capture](AUTOMATIC_CAPTURE.md). The earlier dated baseline and
inventories below are historical, not current completion percentages.

## Historical assessment

Updated **2026-10-20**. Implementation baseline: **0.1.93**.
Goal: a native PC game driven by recovered original Dimensions logic, playable
from New Game through the ending with supported input, presentation and persistence.

[Detailed dated timeline, evaluation and known full-game backlog](../reports/progress-assessment-2026-10-08.md).
[Current progress](PROGRESS.md). Historical estimates remain labelled historical.

## Current position

Music now loads on a cancellable background worker. Current playback continues
until replacement PCM is ready; newer requests/stops cancel old work. A 96-MiB
LRU cache counts allocated PCM capacity, with safe voice/in-flight ownership and
low-priority alternate-track prefetch. Voice/gain/status handoff stays on the
caller thread and never ticks gameplay or fade clocks.

F3 opens audio settings: Left/Right chooses Original/Chiptune, +/- changes volume,
M mutes, Enter/F3/Esc returns. Gameplay holds in the panel while music continues
unless already paused/stopped. Soundtrack, volume and mute save atomically in
opening-audio.cfg beside the executable and reload next launch. Snapshot runs
ignore saved preferences and remain silent unless --audio 1 is explicit.

There are 44 Original and 42 Chiptune BGM files. IDs 27/43 fall back to Original;
effects keep normal bank 2. Changed variants restart when ready at the current
gain; reversed pending choices and identical fallback files preserve playback.
The decoder/source/license pins and 512 original ARM fade expectations remain
unchanged. Cold music can start after a short delay; this is full-buffer background
decoding, not Android streaming/mixing parity. Small effects keep their cache.

Release and all **96 CTest targets pass**, zero failures, **142.97 seconds**.
Worker races/cancellation/shutdown, LRU budget including spare allocation,
shared PCM lifetime, exact decoder outputs, saved preferences and real Windows
playback pass. Four actual story corridors (two routes × two soundtracks) agree
with silent gameplay every tick. All 261 retail audio hashes and previous source/
fixture pins match; no original expected output or whole-vector family changes.

The story remains **7852 (Counter) / 8212 (established), Map 1 / generation 12 /
common 267 / block 32 / payload 7882 / opcode 0x3d**, packet
`3d00020b00000004000000040609000000070000000800060022`.
Exact reason: `Field reference target 11 requires an unimplemented service at event 267 block 32 offset 7882`.
GetSceneEffectActive stays unsupported. Party [0,6,-1,7,-1,-1,-1,-1], Sol HP
71/MP 21, result/RNG 0x100/230 or 0x200/144, pending view (0 to 1) and original
black visual fade survive. Settings do not execute story frames or bypass stops.

Gameplay remains 0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96; presentation
remains 0.19.0/c0cc6681b255aace4c8695688b418df374d21897. stb_vorbis remains at
1ee679ca2ef753a528db5ba6801e1067b40481b8. FFOracle/FFSmith are untouched.
Registered native 2635/0/1402, field 1033/0/3172 across 18 transports, 350 separate
effects, presentation 200/0/400 and all 150 whole actions pending remain unchanged.

Recommend resuming the reached scene-effect query. Audio streaming or broader
configuration are alternatives. Broader combat/menus, field input, saves, 3D
presentation and later story remain open. Present choices before further
implementation; one verified local commit per milestone, never push.

[Audio controls/scope](AUDIO.md), [validation](../reports/audio-options-0.1.93.md),
[input/artifact pins](../reports/audio-options-fixtures.json),
[GitHub Desktop description](../reports/commit-0.1.93.txt).

## Dependency timeline

| Gate | Deliverable | Acceptance criterion | Broad effort |
|---|---|---|---|
| A1 | Execute pending action | Implemented through original swing/effect release at4369; deferred HP application belongs to A2. See0.1.77 validation. | Checkpoint validation |
| A2 | Complete first action | Implemented for the actual first enemy hit through4393, HP71→63 and both stacks cleared. See0.1.78 validation. | Checkpoint validation |
| A3 | Playable player turn | Command/target/cancel/charge and real selected Attack complete in0.1.81. Defend child is covered in focused tests; broader commands/HUD/feedback remain. | Medium–large |
| A4 | First encounter outcome | Scripted F0/phase6 and its original fade complete in0.1.82, without forced KO victory. Broader outcomes remain. | Scripted route implemented |
| A5 | EndBattle and persistence | Actual party writeback, actor-template/image release, BGM stop and mode request complete in0.1.82. Scene teardown/field controls complete in0.1.84; general rewards/results remain. | Medium–large |
| A6 | Real field→battle→field | First scripted cycle proven in0.1.84; automatic Counter input route also returns in0.1.88. Both complete Help and enter Map1 through actual story requests. Repeat encounters and general outcomes remain. | Two input routes proven |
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

The next live-story candidate is **persistent member/equipment references** in
common 281. Use existing member images and frozen event_refs semantics, then
continue the retained root without guessing the comparison result. Scoped
Memorandom correction, battle HUD and fuller field projection remain alternatives.
The user chooses the next milestone before implementation.

## Remaining system inventory

The [detailed backlog](../reports/progress-assessment-2026-10-08.md#comprehensive-known-implementation-backlog)
includes partial systems as well as wholly missing ones:

1. Action records/stacks/priority, target/request modes, physical/magic/special
   resolution, result application, status/reactions/death/escape, active scheduler,
   automatic AI/commands, completion and remaining battle phases.
2. Battle control/HUD/results, general rewards/writeback, remaining ownership
   release paths and repeated reload/boot. The first scripted EndBattle and
   field return are integrated; broader outcomes remain unfinished.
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
35d1207868f7ef3b072d0d529b5b08a56b4bdb96**. Presentation authority remains
**FFOracle0.19.0 / c0cc6681b255aace4c8695688b418df374d21897**.
Event/battle/save contracts and graphics guidance are available. Consume deliberately frozen inputs;
do not chase moving siblings, alter expectations, mix assets or opportunistically
import AI/Fusion/win families.

Latest native inventory: **2635 passing / 0 failures / 1402 pending**;
field **1033 / 0 / 3172** across 18 transports; effects separately 350 passing;
presentation **200 / 0 / 400**. All 150 whole actions remain pending. Version
0.1.88 adds no FFOracle intake or vector promotion. Focused source/ARM evidence
is reported separately, without an invented unique aggregate count.
[Current validation and pins](../reports/battle-byte-flags-0.1.88.md).

Each implementation milestone needs the appropriate Release/current CTest,
field regressions, source/ARM fixtures, exact frozen hashes, diff checks and
live trace/previews. Report scoped counts, never an invented unique total.
Checkpoint coherent milestones and provide GitHub Desktop Summary/Description.
Do not push or edit FFOracle/FFSmith.

Ask Opus only for a precise source/ARM/vector contradiction or missing semantic,
with exact frame/map/event/block/offset/packet/state/functions and the smallest
needed output contract. Missing native coverage with clear existing authority
is ordinary implementation work.
