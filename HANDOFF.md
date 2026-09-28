# FFSeraph next-session handoff

Updated 2026-09-28. Current version **0.1.27**, with persistent field actor/appearance contracts.

## Actor lifecycle continuation — authoritative next step

Read `docs/FIELD_ACTORS.md`. The previous action-vector intake changes are preserved.
New `field_actors` owns64 persistent original actor records, first-free initialization,
shared character-image references, appearance/hide transitions and their three native
command/animation-selection paths. An explicitly supplied registry now allows character
roots in FieldEventLoop, updating appearance at pass entry and immediately after observed
flag/variable commands. Explicit RNG and animation-controller services are mandatory;
no global RNG or live NPC renderer has been invented.

512 original ARM reference records verify initialization, full actor state, appearance,
hidden transitions, command/animation selection and RNG demand. The exporter enables
FFOracle0.11.0's NULL guard and rejects unexpected calls/low-address accesses. Image load,
event index, SetAnimeID and random results are documented seams. Room501 event2 tests
use its original header/image, prescribed flags and a small substituted talk script;
this is still a fixture, not the real opening. See `reports/field-actors-build.txt`.
Release and9/9 CTest targets pass; actor checks536 synthetic/553 retail-inclusive,
zero failures. Existing retail suites retain327 core/280 field/54 walking/792 collision.
See `reports/field-actors-0.1.27.md` for validation scope.

Next implementation: motor-owned flat GetAfterPosition, persistent actor animation
controllers and NPC render/interaction integration. Moving destinations still stop
explicitly in the collision snapshot; autonomous/scripted movement is not implemented.
Recheck Opus's effect7/72 contract before advancing the real opening. Effect research
is still Opus-owned; opening remains frame659/event3/block3/payload922/opcode0x25.
Battle actions remain pending; native conformance remains2,137 pass/0 fail/1,740 pending.
FFOracle was not edited and no commits were made.

## Action intake continuation — completed 2026-09-28

Started from clean FFSeraph dbf43ec (the stabilization documentation is committed).
FFOracle 5f5af6f is clean, version0.11.0; its174 tests pass with no skips.
The150 whole-action vectors are byte-identical to dd0ae2f and now imported
losslessly, all pending: **2,137 pass / 0 fail / 1,740 pending**. No battle action
implementation or expectation change. Release,8/8 CTest targets and retail suites
pass. See `reports/action-intake-0.1.26.md`. No commits made during intake.

After intake, reviewed local FFOracle files/roadmap and available chat inventory:
no delivered Opus effect7/72 execution contract was found. Effect research remains
Opus-owned. Next implementation task selected: persistent field actors from
InitEventDataOfChara and appearance transitions, using the existing source contracts
outlined below. That implementation has not started in this intake checkpoint.
The real opening remains frame659/event3/block3/payload922/opcode0x25.
The older first-task/intake counts below describe the prior stabilization checkpoint.

## Historical stabilized checkpoint

No new subsystem was started during stabilization. The tree was clean at intake:
`dde5bf8` (walk preview, including 0.1.25/0.1.26), `b2b48dd` (field collision),
then HEAD `8f9a6f2` (battle actions documentation). Those changes are already committed.
This handoff refresh changes documentation and validation reports only; commit the
remaining documentation/report diff as one checkpoint. No source or fixtures discarded.
FFOracle HEAD `dd0ae2f` and FFSmith HEAD `189e0ce` were clean and left untouched.

Validation: Release build and **8/8 CTest targets pass**. Inclusive retail totals:
327 core, 280 field, 54 walking, 792 collision checks; separately 788 camera,
3,226 controller, 2,137 BSC and 11 presentation checks, all zero failures.
CTest's synthetic subsets (264/241/31/786) are contained in those retail totals;
do not add them twice. Another 1,590 imported oracle cases remain explicitly
unimplemented. The new 150 action vectors are available upstream, not yet imported.
Binary and field audits pass. Spawn/wall/blocked-turn snapshot commands pass;
the spawn scene matches all 245,760 independent reference pixels. Live desktop
input/flicker was not assessed by these headless regressions.
See `reports/build-and-tests.txt`, `reports/stabilization-0.1.26.md` and
`docs/CONFORMANCE.md` for exact scope and reproduction.

`src/field_collision.*` now implements the supported flat cardinal CheckMovePass,
ordered actor/event lookup, MoveCharaActiveHit, MoveCharaPassiveHit, IsSelectedEvent
and SelectedEvent (talk trigger plus conditional look change). The fixture covers
768 worlds / 5,376 original ARM calls; GetAfterPosition results and CheckEventAppear
booleans are explicit prescribed seams. It does not execute the whole actor lifecycle.
The walking fixture uses the shared collision service with one player and no NPCs.

### Astra implementation work versus research

The listed collision/hit/selection routines are **category A: sufficiently known**,
already ported within their declared flat-map scope. Active hit emits 0x19, passive
hit 0x1a, talk selection 0x1e. IsSelectedEvent is a Boolean query, not the talk action.
SelectedEvent also allows non-character events and records the conditional actor
look mutation; do not replace it with the Boolean query. Local event order, moving
destination occupancy, counter reach, actor flag gates and wait/action exclusions
are covered by the fixture and native tests.

Remaining ordinary implementation: create persistent actors from InitEventDataOfChara,
apply UpdateEventAppear -> SetCharaAppear/SetCharaHide transitions with explicit RNG,
derive supported GetAfterPosition from motor state, then connect selection/hit triggers
to the real event queue and rendering. Source owners are FieldClass::MoveCharaControl,
MoveChara, InitEventDataOfChara, UpdateEventAppear and the above appearance routines
in `../Decomp/Functions/libjniproxy_c.c`. No specific contradictory or missing original
behavior was found that warrants an Opus field-controller research request now.
Jump/wrap/other unsupported terrain must remain explicit boundaries until their
existing source contracts are ported; lack of integration alone is not an RE blocker.

Map501 event2 is a concrete integration fixture: image19/0, ANM1, cell(4,6),
appearance bank1/flag50 set and flag61 clear, boot1. A bump must not start its talk
script. This is fixture state, not claimed real opening state.

FFOracle now decodes and vector-covers ChrAction/EneAction orchestration, Counter,
Cover, Reflect, Runic, Backup, counter stance and Escape. These remain largely
**unimplemented in FFSeraph**, not undecoded upstream. See `docs/CONFORMANCE.md`
for the exact 150-vector intake and `docs/FFORACLE_RECONCILIATION.md` for migration.

**First Astra task after reset:** add `action_oracle_vectors.json` to the existing
lossless import/inventory in the three locations listed in CONFORMANCE.md, marking
all 150 records pending (2,137 pass / 1,740 pending). Do not implement combat or alter
expectations during intake. Then use Opus's scoped effect contract below to implement
the opening runtime; if that contract is not ready, the actor lifecycle work above
is available without asking Opus to rediscover controller behavior.

## Questions for FFOracle / Opus

Only two linked questions, both for the actual opening effect. No asset search or
whole-player-controller rewrite is requested. The decompilation already exposes
much of this logic; the missing deliverable is an unambiguous, source/ARM-verified
execution contract across the controller/actor boundaries, not proof assets exist.

**Reproducer / exact stop:** scenario0/map0, explicit narration confirmation at
frame533, then frame659, event3/block3/**payload offset922**, retained opcode **0x25**.
Packet `2507480103000201400096020000000005`. Native preparation succeeds but
`FieldMachine::completeService` deliberately refuses to acknowledge this request.
No live effect is allocated; no effect wait/completion or later script is executed.
Without a sentence provider/confirmation, the CLI's earlier narration53 stop at
frame52 is a different boundary. The retail field regression proves the 659 route.

**Already known and implemented:** typed request/flag normalization (`0x3005`),
observe ID1, draw order3, variant0; source/target mode2 with preconversion positions
(320,150)/(0,0); effect7/72 at `btlefc_sp.dat` byte2206528; one category1 event layer
(4 tracks), three category0/type3 animation layers (8 tracks each); shared ANM7/3
(4 sequences/4 frames); original title-logo atlas group3/38/0, 512x362.
Archive sections, layers/tracks/keys/loops, variant selection, exact key search/loop
remapping, deduplicated resource preparation and packed-image/PNG equivalence are
native. Duration field2 is **not** an established display lifetime. Do not re-find
these assets. Details/addresses: `docs/FIELD_EFFECTS.md`.

1. **For precisely effect7/72, what state does each type3 layer produce per tick?**
   Inputs: the decoded tracks/keyframes/loops, variant0, ANM7/3 and the above source/
   target modes/coordinates at the original 640x384 viewport. Pin the property
   channel defaults/interpolation, evaluated animation selection/phase, anchor
   transform and visibility/color/scale/rotation outputs actually used by this
   effect. Owners: MtxEfcData::SetViewParam (C39148), CalcLoopFrame/CalcKeyIndex
   (already ported), MtxEfcCtrl::SetEffectData (C40260), and the type3 path under
   BattleClass::EffectPlay (object overload, C77002), reached by FieldClass::SetEffect
   (C116833 / ELF0x3c867c). Needed output: a field/property map and deterministic
   per-layer traces at initial, key/loop-boundary and final ticks, including numeric
   rounding and any external clock inputs. Prefer small synthetic portable vectors
   plus a retail trace identifying ticks/resources. FFSeraph currently has parsed
   values but no evaluated layer state; showing the whole atlas would be a guess.

2. **For that same request, what exact allocation/update/release sequence makes
   wait15 finish and the script continue?** Inputs: observe1/flags0x3005, the prepared
   dependencies and the real opening's effect registry/viewport state. Pin actual
   effect slot, source/target actor/object/controller allocation and texture reference
   ownership, controller clock changes/disappearance, and the first completion tick.
   Owners: FieldClass::MoveScript case0x25 (C126265), AddEffect (C116524 /
   ELF0x3c7fe4), SetEffect, BattleClass::EffectPlay/ReadPackBufferImage (C77942),
   EfcCtrlWorkExec/ObjCtrlWorkExec, FieldClass::MoveEffect (C116113 / ELF0x3c7740),
   GetEffectState (C116340 / ELF0x3c7c28), RemoveEffect (C116409 / ELF0x3c7d74),
   SetTriggerEffectEnd (C112570), and the script wait consumer.
   Already known: MoveEffect runs MoveEffects, EfcCtrlWorkExec, ObjCtrlWorkExec,
   then scans13 slots. Old state1 changing away from1 emits trigger0x10 with the
   slot index; state3 removes the effect. GetEffectState's isolated selector is
   already native: present controller elapsed<duration ->2, otherwise1; absent ->3;
   precedence1>2>3. **Do not redo this comparison.** MoveScript requests wait15 with
   effect record[1] only after successful AddEffect with flag bit0 set. What is missing
   is the concrete ownership/clock progression linking these known pieces, including
   frame order relative to script acknowledgement/trigger consumption. Needed output:
   a compact create-to-remove trace (IDs/owners, clock/state before/after, emitted
   trigger and consumed wait/PC tick), and allocation-failure/early-removal rules for
   these same slots. Never infer completion from duration2 or acknowledge preparation.

All C line references above are to `../Decomp/Functions/libjniproxy_c.c`; ELF VAs
use the pinned Android ARM64 binary (Ghidra labels add0x100000). Broader effect
variants, combat presentation and unrelated research are outside this request.

## Historical controller checkpoint — superseded by stabilization above

Read docs/FIELD_CONTROL.md and FIELD_CAMERA.md. Camera0.1.25 below is preserved.
New field_control module ports the keyboard branch of MoveCharaControl, pass-mask
composition, SetMoveCharaControlParam and supported flat command scalar setup.
Windows keys feed original masks; up/down/left/right priority now lives in the
native controller. Active movement finishes before new input. A blocked new
direction turns; holding an already-faced obstacle retains the previous action.
This means walking animation can persist while held against a wall, as in source.

Controller owns input gate/idle/speed ordering and post-motor trigger0x13 signaling.
Preview services remain an explicit ready/event-free/one-actor fixture. Rand(1)
returns zero and is counted; there is NO invented live RNG stream. Active-hit
requests are counted against the empty NPC/event fixture. Each move-end increments
completed steps once; no trigger is injected into the real story runtime.

3,216 ARM reference cases (1296 pass masks,868 selectors,512 dispatcher cases,
540 flat command/speed cases) and10 local/inventory assertions pass natively.
Unlike the camera oracle, these use EXPLICIT prescribed external services. They
verify controller contracts, NOT complete original motor/event/RNG execution.
Exporter and report list every accepted seam; unexpected callees fail.

All seven CTest targets pass. Other reconstruction checks661 (536 synthetic,
125 retail), camera788, BSC2,137 and presentation11. Walking now54 checks (31+23).
Initial245,760 scene pixels still match independent reference. Blocked walk/turn
snapshots inspected. Initial map camera/asset placement/launcher unchanged.

Current changes span0.1.25 and0.1.26 from preserved ec0399b. No commits made.
FFOracle/FFSmith remain untouched; all5 upstream fixture hashes unchanged.
NEXT: CheckMovePass actor occupancy/appearance state and MoveCharaActiveHit /
IsSelectedEvent / MoveCharaPassiveHit; keep live story gates and RNG explicit.
Then NPC interaction can join rendering. Opening still stops at effect0x25/frame659
until effect playback/ownership is complete. No menu/battle/warp/audio integration.

## Historical 0.1.25 camera checkpoint

Read docs/FIELD_CAMERA.md. The walking preview now uses original GetScrollPosX/Y
per layer, including numeric scroll factors, map edge-clamp flag and outside-map
chip. Map501 raw clamp=false, outside chip32; camera at spawn=(-112,144). Standard
640x384 viewport is confirmed from the original constructor. Sol stays centered.

New field_camera module also ports isolated MoveScroll: prior/current base and
presentation positions,4096-unit auto-scroll phase, shake-before-phase and signed
remainders. Auto-scroll/shake are NOT wired to scripts/preview rendering yet.
768 deterministic cases from original ARM routines pass natively, with no helper
stubs;20 local/inventory checks give788 camera checks. Original code runs only in
the test exporter via FFOracle's existing harness; native executables do not use it.
Optional exporter dependencies are inside ignored build/arm-oracle-deps.

All six CTest targets pass. Other reconstruction checks now653 (536 synthetic,
117 retail), plus2,137 BSC and11 presentation checks. 1,590 imported upstream
cases remain unimplemented. Initial245,760 camera-adjusted pixels match FFOracle
composition. Spawn, upper-wall and clock-area snapshots inspected. Raw/PNG and
clock tests pass. Live keyboard/flicker still not captured automatically.

Checked MoveCharaControl/SetCharaCommand: keyboard passes false, restoring the
normal saved speed before duration lookup; InitPlayer speed3 really gives6 ticks.
The global special speed5 belongs to another path. Do not change the fixture to5
or claim the whole original controller is integrated. Relevant addresses in camera doc.

Started from clean FFSeraph HEAD ec0399b (previous walking work committed externally).
No commits made here. FFOracle d0f752d and FFSmith189e0ce remain clean/untouched;
all five upstream fixture hashes unchanged. Real opening stop remains frame659,
effect0x25. NEXT: original player controller/occupancy/event interaction; complete
effect ownership/playback before connecting the walking renderer to story state.

## Historical 0.1.24 walking preview

User requested a field walking or menu preview, with FFOracle/FFSmith reviewed.
Delivered ffseraph_walk and Walk Preview.cmd. Read docs/FIELD_WALKING.md.
Original room501, Sol's initial appearance, two chip sheets, overhead rendering,
cardinal6-tick stepping, directional map collision and wall-clock animation.
Arrows/WASD, P pause, R reset, Esc close. Existing Android/proper_obb assets suffice.
The map/kernel are native; keyboard driver, camera and33ms timer are preview choices.
No NPC/event/warp/battle/menu/audio integration, no change to real opening stop659.

FFOracle d0f752d and FFSmith189e0ce were reviewed and remain clean/untouched.
Android direction table proves0=Up,1=Down,2=Left,3=Right (older companion code/docs
swap vertical directions). Serialized layer bytes3/4 are scroll factors16;
bytes5/6 are wrap flags. Shared MtxAnm parser keeps FFSeraph's corrected XY axes
and4-byte references. Sol uses entry1, idle1..4/walk5..8,48x48 frames,(-24,-48).
Map501's animated chip is a wall clock at(19,1), not the fireplace.

44 new checks pass:30 synthetic,14 retail. Total651 reconstruction checks plus
2,137 BSC and11 presentation checks. Five CTest targets and extended ARM audit pass.
Initial245,760 scene pixels exactly match FFOracle composition + original ANM idle.
Four facing snapshots inspected; raw mc19/mc20/fldchr13 ICP pixels equal Toolkit PNGs.
Reports and reproducible commands in FIELD_WALKING.md. Live desktop keyboard and
flicker were not captured automatically. No new calendar estimate.

Prior flicker work was independently committed as3d62fb5 during this continuation;
preserved. No commits created here. NEXT: original player/camera controller and
NPC/event interaction, plus pending opening effect lifecycle before story integration.

## Historical presentation repair

User requested investigation of flickering text/sprites before engine work
continues. Both previews drew/cleared directly into the visible window each tick.
They now share src/preview_buffer.h: compose offscreen, then BitBlt once. Snapshot
output uses that same path; three before/after images are pixel-identical. Eleven
new Windows presentation tests verify destination isolation, resize/clipping,
failure handling and GDI lifetime. Four Windows CTest targets now pass, alongside
the existing607 reconstruction/2,137 BSC checks. Narration no longer invalidates
on timer messages while paused/stopped. See docs/PREVIEW_FLICKER.md and reports.
Live monitor flicker was not captured; user should reopen the rebuilt executable.
This repair began from clean HEAD0221a93; no engine/story advancement was attempted.

## 0.1.23 engine checkpoint

Read docs/FIELD_EFFECTS.md and docs/CHECKPOINT_0_1_23.md. The typed effect0x25
request now prepares effect7/72, shared animation7/3 and texture3/38/0 (title logo,
512x362) natively. Three visual layers share one decoded animation/texture.
Original ICP and Toolkit PNG match. Animation image references are signed
(group,entry) pairs with FOUR-byte stride; the old two-byte interpretation was
incomplete. Existing battle preview tests still pass.

The preview STILL stops at frame659/event3/block3/offset922. It reports decoded
resources but no effect playback. Preparation does not allocate original live
actors/controllers, emit trigger or advance the PC. completeService rejects0x25.
Do not acknowledge it merely because assets are decoded. New CLI:
./build/Release/ffseraph.exe ../Android/proper_obb --inspect-effect 7 72 1
Append ../Android/raw_obb to verify original image decoding separately.

Native effect reader retains24 sections and decodes layers/tracks/keys/loops/
variants. Original key selection and sequential loop mapping are tested. Bank7
localization uses13 six-language rows at ELF0x319024 and RAW language (Korean5
is not normalized here). ARM GetEffectState really reports2 before duration,
1 at/after it and3 without a matching controller; preserve this unusual rule.
It is tested in isolation, not an integrated lifetime. Original duration_field2
does not justify treating the logo as a two-frame display.

NEXT: type3 property evaluator/anchor transforms; original effect actor/object/
controller and texture ownership; MoveEffect tail order, wait15/completion and
RemoveEffect; then render original layers. Detailed source addresses are in
FIELD_EFFECTS.md. Map/camera/collision/movement remain later steps.

Validation:607 reconstruction checks (505 synthetic,102 retail) plus2,137 BSC
cases pass;1,590 imported cases remain unimplemented. Three CTest targets and
binary audit pass. Final observed HEAD is b730d61: earlier work was independently
committed as7fba912, then current effect code/reports asb730d61 during this turn.
Version/documentation updates remain dirty. Prior work was preserved.
Python d0f752d and Engine189e0ce are clean and untouched. All5 upstream fixture
hashes unchanged. No commits made by this agent, no playable battle and no new calendar promise.

## Historical 0.1.22 continuation

This continuation preserves the uncommitted0.1.21 work below; HEAD remains8ef5b91.
Read docs/NARRATION.md and docs/CHECKPOINT_0_1_22.md. New Windows executable:
./build/Release/ffseraph_narration.exe ../Android/proper_obb
It runs the real opening events, shows narration53 with a Windows font and solid
inspection backdrop, accepts Enter/Space after reveal, and continues to the next
unsupported image-effect command0x25: event3/block3/offset922. No map rendered yet.
P pauses, N steps, R restarts, Esc closes. Existing battle preview is unchanged.

Native story reader selects English from six text/name language pairs per record;
msg0.msd has1069 counted records,248704 consumed bytes and185 trailing bytes which
the original count excludes. It is not an English-only flat string list.
Sentence engine has16 slots, mode2 draw colors/line placement, reveal/hold/exit
states and wait9/trigger10. Opening reveal480, six lines, input hold, exit80.
Tail cleanup emits completion one frame after disposal. With explicit test input
at zero-based frame533, the image boundary is attempted at frame659. No runtime
auto-confirm. See snapshots/reports. Tags/non-ASCII layout and draw modes0/1 stop.

Correction: bank5/index4 reads GameClass+0xc, which is language, NOT main mode.
Native API renamed accordingly. Narration preview explicitly selects English1;
Korean5 normalizes to1 for event asset branches. Keep language selection explicit.

The old --trace-field-start deliberately remains at narration53 because that
headless caller has no font/text provider. The new window attaches the provider
to the same event runtime. Do not confuse that CLI boundary with absent sentence
logic. Font pixels/metrics and33ms desktop timer are platform choices, not proof
of pixel-identical Android rendering or original wall-clock cadence.

Next port image-effect0x25/resource ownership and the remaining original opening
presentation; then native map rendering, camera/collision/movement. Complete
non-ASCII/tag parsing and other sentence draw modes as their actual paths require.
569 reconstruction checks (474 synthetic,95 retail/packet) plus2,137 BSC cases
pass;1,590 imported cases remain unimplemented. Three CTest targets and ARM audit
pass. Python/Engine were not modified. No playable battle or new calendar promise.

## Historical 0.1.21 continuation

The prior0.1.20 work was committed independently as8ef5b91 (FFOracle implementations).
This continuation builds on it. Read docs/CHECKPOINT_0_1_21.md and
docs/FIELD_RESOURCES.md. Python/Engine and their fixtures were not modified.

Production --trace-field-start now reaches map0/event1/block3/payload331,
opcode0x01 narration53, at zero-based frame52 (53 event passes). The trace really
loads field leader image13/palette0/controller44 and map-chip0/controller108,
uses the original scenario party seed only for that image, and executes palette,
fade, timer and common0x105/110/118. No warp/party mutation/encounter has run.
Original ICP decoding matches both Toolkit PNGs; raw logical/filter metadata is
preserved. InitPaletteChange uses mask7 in ARM, not decompiler bool true/mask1.

Next implement ScriptSentence/GetMessageData, original font layout and sentence
timing, then connect the field presentation. Do not acknowledge narration as a
no-op. Keep the shared events intact. Common105 calls itself at block2->57,
configures encounter effect3 (22 ticks from table, packet duration24 ignored),
starts fade12; main event replaces it with fade30 at frame1. Both waits release
at frame32, narration follows timer20 at frame52. See saved traces.

Validation:531 reconstruction checks (443 synthetic,88 retail/packet), plus2,137
unchanged FFOracle BSC cases, total2,668. Three CTest targets and ARM audit pass.
Another1,590 imported records remain unimplemented. Native image PNG backend is
Windows GDI+; it does not invoke Python or Android. The existing battle preview
is unchanged. No new playable-prototype date is justified.

From FFSeraph: ./build.ps1 -Retail, then
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start
or append ../Android/raw_obb to use original container images. Exit2 means the
expected narration boundary. No asset copying is needed in this workspace.

## Historical 0.1.20 continuation

Prior0.1.19 work was observed committed independently as225d6b5 (FFOracle imports).
Current edits build on that commit. Read docs/FIELD_PALETTE.md and
docs/CHECKPOINT_0_1_20.md for exact scope, source chain and test counts.

Implemented native PaletteControllers, field target selection and wait13 with
shared completion triggers. FieldSceneServices.palette is intentionally absent
until real field image/resource initialization supplies its state. The dispatcher
can use an explicitly supplied scene; the production startup trace still stops
at event1/block0/offset303. Three real-packet checks use named resource fixtures
and are not proof of startup or a live party. PaletteSync belongs after the field
pass; PaletteExec/intermediate rendering remains a separate effect path.

Validation:463 reconstruction checks (386 synthetic,77 retail/retail-packet),
plus2,137 native BSC cases, total2,600; three CTest targets and ARM audit pass.
Next port field image ownership/bootstrap along the concrete source chain in
FIELD_PALETTE.md, then fades/narration. Do not rediscover the palette timing or
invent a loaded startup snapshot. No original opening warp/encounter has run.

The0.1.19 record below remains historical context. Its controller work item is
now implemented in isolation; resource bootstrap is the remaining dependency.

## Historical 0.1.19 task and evidence

The current user brief supersedes the historical steering below: integrate the
new FFOracle0.10.0 knowledge into FFSeraph, preserving original quirks and explicit
unsupported boundaries. Read docs/FFORACLE_RECONCILIATION.md, CONFORMANCE.md and
FIELD_RUNTIME.md first. No upstream repository files or fixtures were changed.

Inspected intake: FFSeraph a459b10, FFOracle/Python d3d006a, FFSmith/Engine8cdd3da.
Python and Engine already had uncommitted identity/documentation edits; preserve
them. FFSeraph's preexisting untracked PROJECT_RELATIONSHIPS.md is also preserved.

Final repository refresh: FFOracle advanced independently to d0f752d (identity
rename commit, 2026-09-26) and is now clean. All five fixture hashes are unchanged;
reviewed model diffs are docstrings. FFSeraph/FFSmith HEADs remain unchanged.

Implemented now:
- Reusable stdlib JSON-to-FOV1 test import, all five fixtures preserved with SHA.
  2,137 BSC native cases pass; other1,590 cases are inventoried, not implemented.
  Action queue/end callbacks in these fixtures are explicit upstream test stubs.
  Do not call the BSC VM complete or equate these cases with battle execution.
- BSC edge corrections, IF_FLAG/IF_STATUS, original random selection, actor-slot
  selection with explicit party size and explicit runtime service requirements.
- Native field_runtime: banks/aliasing, appearance/triggers, references,
  calculations/flags, jumps/calls/returns, timer waits and bounded root dispatch.
- Original startup pass from scenario0/map0/common assets: event0 blocks0,2,3,4
  execute; music1 is reserved logically and control entity125 is hidden. Event1
  stops at block0/payload303, palette0x27. No audio backend or field rendering.

Validation: 401 reconstruction checks (327 synthetic +74 retail), plus2,137
native FFOracle BSC cases. Three CTest targets pass. Build/report commands:

```powershell
./build.ps1 -Retail
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start
```

The trace's exit2 is expected. Python3 is needed only for conformance import;
build.ps1 accepts -OraclePython if discovery needs help. This machine's working
interpreter is C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe.
The WindowsApps python/python3 aliases are unusable; do not retry them. Use -B.
Reports: build-and-tests.txt, oracle-conformance.txt, oracle-vector-manifest.json,
field-start-trace.txt and field-binary-audit.json. The last is reproducible with
tools/audit_field_binary.py and the installed NDK LLVM tools; no Unicorn required.

## Historical 0.1.19 next work (partly implemented above)

Implement the original field texture registry/ownership and palette/fade
controllers, with completion triggers, then narration and common0x105 during
waits. Current packet:27030000c800000100070100. It selects mode2 via mode-index3,
RGB0,0,200, duration0, loops1, target kind0/mask7 and wait=true. The current code
does not know the selected texture/controller state and therefore cannot release
the wait. This is an implementation dependency, not a request to rediscover
known battle mechanics. See FIELD_RUNTIME.md for exact source/ARM addresses.

ARM correction: palette byte9 is an integer mask; byte11 is the extra Boolean
argument lost by decompilation. The field wrapper ignores that Boolean and
passes true to PaletteCtrl. Preserve the retail mask7. Other differences:
original field pages=6, FFSmith headroom=8; field/BSC arithmetic tables differ;
event IDs and command counts are signed despite stale upstream overview text.

Then follow the actual opening chain/common events to prove party/side/member
and encounter state. None of those are yet proven for formation150. Derive
complete players from FFOracle progression.py and battle/derive.py; replace the
old empty-shared/zero-mastery probes only once genuine state is available.
Consume verified models and pending vectors for the BSC services, scheduler,
resolution/status/death/commands. Update 2026-09-28: full ChrAction/EneAction and
reaction/Escape orchestration are now decoded upstream; native implementation is
pending. Preview/asset readers remain useful.

UI order: palette/fades/narration with field events; movement/collision/camera
with the native map loop; battle command/target UI with real actors and supported
actions. No revised calendar estimate is justified by this checkpoint.

## Historical handoff entries — superseded next-step guidance

The entries below preserve earlier evidence. Their "current"/"next" statements
describe their dated checkpoint, not the present implementation priority.

Updated 2026-09-20.

The user explicitly prefers a proper native PC reconstruction from decompilation,
not an Android binary compatibility layer and not FF5-engine injection. They
authorized storing this work in FFSeraph. Preserve the existing Toolkit/FFSmith.

Read README.md, docs/BATTLE_SCRIPT.md and docs/ROADMAP.md first. The original
root CLAUDE.md maintenance requirements apply to changes in Python/ or Engine/;
this first milestone changed neither. FFSeraph is versioned independently.

Latest steering: user decided against external Claude participation. Continue
directly. docs/COLLABORATION.md is an inactive draft; no assignment was dispatched.
Current state: 0.1.18, 258 synthetic + 63 retail checks pass (321). Native
field_assets.cpp reads map indices/chunks, metadata through default spawn, and
complete field-event records. --inspect-field-map 0/300/10000 works against the
existing assets. Reports field-map-*.txt contain native outputs; read
docs/FIELD_EVENTS.md and reports/opening-event-trace.txt for contracts/offsets.
Map0 New Game default is layer0/tile1,1/direction0, because FieldMapStart passes
layer-1 and LoadMap substitutes the default; raw scenario0 tile0,0 is not spawn.
Static candidate route: 0->101->100->101->200->1->300->1->300. Map300/event5
blocks26/27 assign [150,0,0,2,31,18,2,1] and call common0x101, whose ScriptEncount
reads formation150/background0,0/transition2/music31,comparison18/flags2.
This route is NOT executed. Local scripts have no direct party mutations;
common0x104/0x105/0x107 call closure, conditions and ambient events remain open.
Map300/event6 adds characters6/7 behind a separate flag branch. Do not seed them
into first battle or claim the solo leader is the proven live roster.
Next: recover field initialization/reference banks, appearance/trigger selection,
ScriptIf, call/return and waits for this route, then connect real party state to
complete final member stats and battle actors. Preserve explicit stops.
ARM64 review confirmed BOTH global and GameClass GetBuffToWord are signed16
(LDRSB/LDRB/BFI), despite GameClass's misleading CONCAT11 decompilation. Command
counts and event IDs are signed; event-count and packet-length bytes unsigned.
Map-index pack count is signed8. CLI payload offsets exclude length prefix;
the independent static report records prefix offsets (one byte earlier).
Preview unchanged and no playable battle. Build completed without warnings;
CLI inspections exit0. Work remains uncommitted; Toolkit/FFSmith unchanged.

Previous state: 0.1.17, 226 synthetic + 53 retail checks pass (279). New native
scenario_start.cpp reads all16 boot scenario records and reconstructs only the
InitGameData party-array seed. --inspect-scenario-start shows group0 leader0,
group1 leader4, active0 and raw map0/tile0,0 for scenario0. It does not execute
field events or establish the first battle roster. Read docs/SCENARIO_START.md
and docs/PLAYER_STATE_PROVENANCE.md. Next trace map0 startup events and party
changes, then finish final member-stat fields for actual player actors.
The /tests ignore rule was removed so the suite can be included in Git; it was
previously excluded. Current work remains uncommitted. Preview remains as below.

Previous visual milestone: FFSeraph 0.1.16, 262 checks.
IMPORTANT correction: frame records are texture,X,Y,width,height, NOT Y,X.
Earlier Toolkit-derived assumption was wrong. ARM64 confirms both parameter
and GL texcoord flow; reports/animation-axis-audit.txt contains reproducible proof.
All17 enemy48 rectangles fit256x512. Toolkit/FFSmith were deliberately unchanged.
Presentation now reads formation150 position140,116, adds the original animated
controller half-box16,24 to obtain156,140, and renders on a640x384 logical canvas.
DrawBtlBg steady placement uses PNG650x398 -> rect(-7,-7,654,398); scene clip then
1.5x desktop enlargement. No independent 3x actor scale. Background choice remains
provisional and shake/entry zoom are omitted. See docs/BATTLE_PRESENTATION.md.
EnemyWaitAppearance recovers the enemy-only selector, facing and raw controller
flag1f from an explicit snapshot; no effect lifecycle. Neutral default sequence0.
Preview neutral state is not an executed prologue startup. R resets to rest;
arrows browse, Space pauses, N steps; --sequence13 enables cycle snapshots.
Tick cadence remains provisional. Resting/tick4/tick12 PNGs visually inspected;
interactive window controls not manually exercised. No playable battle yet.
User requested progress/timetable; docs/PROGRESS.md contains provisional active-work
estimates and critical path. Prioritize real player state + one full action round
trip (Attack, original resolution, HP update, enemy response) over broad polish.
Next: integrate player actor provenance and scheduler/action path; recover actual
startup animation changes and controller cadence. Older Next notes are historical.
Current next step: read docs/INITIAL_STATE.md. initial_state.cpp connects slots,
innate/learned knowledge, passive effects and partial stats. New CLI mode
--inspect-initial-state assembles all 21 characters under explicit zero mastery,
base capacity and empty shared masks; 20 numeric results, character 13 blocks
on passive 102's eighth stat bit. Expected CLI exit 2; reports/initial-state.txt.
Next recover that field, remaining equipment/modifier processing and final caps;
actual prologue roster remains absent. Older "Next" notes below are historical.
New: ability_slots.cpp reconstructs set/add allocation with six-cell boundary,
negative continuations and original overlapping insertion. CLI shows initial
slots under base job capacity. Read docs/ABILITY_SLOTS.md. Next compose a scoped
initial passive snapshot from innate abilities, allocated slots and resolved
magic, then finish remaining equipment effects and actual party-state provenance.
New: magic_knowledge.cpp resolves original ten linked-spell mappings and detects
reached cycles. jobDefinitions exposes flags, base slots and innate IDs;
innateJobAbilities refreshes/upgrades the job list. See MAGIC_KNOWLEDGE.md.
Next: equipped-slot allocation (AddMemberSlotAbility/SetMemberSlotAbility), real
shared-state provenance and remaining equipment effects. CLI knowledge/innate
probes explicitly assume empty shared state.
New: collectPassives traverses original candidate sources from explicit snapshots;
magicCategories loads 512 entries. IsMagicLearn also follows linked spells, so
raw learned bitsets cannot stand in for resolved spell knowledge. See PASSIVES.md.
Next trace linked-spell loading at c:132956 and job/equipped ability initialization.
New: addPassive wrapper applies selection, flags, modifiers and learned command
rank masks using explicit PassiveContext. commandCategoryMasks loads original
command definitions. Read updated docs/PASSIVES.md. Next gather real job/slot/
magic candidates and shared/member context; CLI stat probes still omit passives.
New: passives.cpp reads 113 definitions and implements isolated list selection
and numeric stat bonuses. See docs/PASSIVES.md. selectPassive's bool represents
the decision to apply incoming effects; addPassive now implements those effects
within the recovered bounds. Continue candidate gathering before claiming
integrated player stats.
New: equipment.cpp reads all 640 items and applies the direct attribute subpass
in slot order, clamping after each item. CLI labels it direct_item_probe; no
passive, weapon/defense, or final equipment integration. Read docs/EQUIPMENT.md
for SetMemberPassiveAbility dependency findings and next steps.
New: player_stats.cpp loads level/job growth and computes initial base stats
under explicit zero mastery/permanent boost assumptions. Read docs/PLAYER_STATS.md.
Inspection includes pre-equipment values; no actual player actor created yet.
Next recover SetMemberEquipStatus/passive effects and real opening party state.
New: native chara_set startingData reader and --inspect-start-data CLI. Reads
all 21 records; second 543-byte ability section decoded to learned lists and
bitsets via startingKnowledge. Slot refresh/job callbacks are not implemented.
Read docs/STARTING_PARTY.md for source references, player stat dependencies and
return-mode evidence. Next recover SetJobStatus,
SetMemberStatus and opening field party membership; no guessed player stats.
See the new stat-evidence section: seven attribute bytes are HP/MP plus five
stats, not the Toolkit's STR-first labels. Level/job table load sites documented.
The user ran 0.1.0 successfully on their machine and explicitly requested further work.
`build.ps1 -Retail` reproduces the verification in PowerShell 7 with VS2022.
`build/Release/ffseraph.exe ../Android/proper_obb 150 --enemy-only-fixture`
now executes six actual instructions and finishes the frame (exit 0).
`--enemy-hp 12` is an explicit damaged-state fixture: it takes the original
below-30% branch, sets control bit 8, requests phase 6 and stops (exit 4).
Add `--run-end-sequence` to drain the script continuation and advance the isolated
end-phase/fade/wait driver to scene 4 cleanup (exit 5). No full battle/game yet.

New: EndBattle party persistence is implemented as a separate snapshot API in
src/battle_cleanup.cpp; read docs/BATTLE_CLEANUP.md. Verified recovery arithmetic
and status writes against named ARM EndBattle symbol; saved complete disassembly.
No real-party state or resource services are fabricated; CLI behavior unchanged.
Next: recover remaining EndBattle cleanup/field return and the actual prologue
party state; then integrate frame/action scheduling. Read ACTOR_PARAMETERS.md.
Parameter 9 is HP percentage, verified from ARM jump table. Enemy 48 has original
level 2, HP43/MP5 from boot_data. No fake damage routine was added: 12 HP is an
explicit test override. Initial monster status effects remain blocked. The
enemy-only roster is not the original party. Phase 6 is BattleScaduleEnd, not
BattleScaduleLose. Keep cleanup, rewards and field return explicitly incomplete.
Party writeback is now reconstructed independently, but complete cleanup is absent.
The full action-priority scheduler is absent; the end driver assumes no other
actions and an idle fade. Timer/fade primitives follow source update ordering.

Resolved: GetBuffToWord is signed (ldrsb + bfi), verified from the supplied binary.
Backward branches now work. Hook entry modes are still not implemented.
Decompiler address = ELF VA + 0x100000, verified using four named function symbols.
The initial naive direct-offset lookup read code instead of the jump table;
corrected before implementation. Do not repeat it. Binary provenance and full
113-entry parameter dispatch map are saved in reports/binary-audit.json.

The original RNG wrapper now has a concrete lead: GetRand -> srand/rand with
lazy clock-derived seed. See ledger. Do not equate Android libc rand with MSVC
rand or claim exact RNG reproduction yet.

Build gotcha solved locally: inherited Path/PATH duplicate keys break MSBuild;
build.ps1 sanitizes only child environment key casing. No global settings changed.
MSVC exception unwinding is explicitly enabled via PUBLIC /EHsc on seraph_core,
propagating to CLI/tests; the current build has no compiler warnings.
