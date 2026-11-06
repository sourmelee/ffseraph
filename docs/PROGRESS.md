# FFSeraph progress and prototype outlook

## Current 0.1.161 — Lux reunion

The live story reaches Diana's house and completes the reunion in Lux.
Diana and Glaive rejoin Sol through the original event. The playable
checkpoint is Lux at frame 15823. A continuation reaches Castle Lux and
stops at its first FillMapRect command. See
[the milestone](../reports/lux-reunion-milestone-161.md).

## Current 0.1.160 — Job

All ten party menu entries work through the keyboard. Job supports stat and
learned-reward previews, JP cap raises, and the Ability and Equip follow-up
after changing a job. The live route is ready to resume at Lux, map 500.
See [the milestone](../reports/job-menu-milestone-160.md).

## Current 0.1.159 — Ability

Nine of ten party-menu entries work. Ability displays innate abilities and
learned choices, edits the equipped cells, and hands off to Equip when the
equipment ability mask changes. The keyboard moves among the five playable
positions and skips empty positions and continuation cells.

The scoped ARM evidence, direct keyboard regression, save/replay proof,
and current battle census are linked in
[the milestone report](../reports/ability-menu-milestone-159.md). Job is the
remaining party menu. The live route remains at Lux, map 500, generation 22.

## Current0.1.158 — five-position Row

The party menu adds Row (8/10 entries now implemented). Five playable
positions, front/back rows, swaps, preserved gaps and native leader refresh
use the original shared formation owner. The original eight-cell table is
internal; the PC cursor and display never expose positions outside five.

34 original formation cases,10 openings and1,024 internal contexts pass.
The actual world and Lux rosters exercise different paths; seven checkpoints
cover replay/tamper, renderer isolation and disk save/reload. Full battle
outcomes remain unchanged across4,580 contexts (67/144/111). All267 Release
checks pass, with3,079 evidence hashes and four real saves unchanged.

No live story advancement. Playable Lux stays15181/map500/gen22, ten maps.
Job and Ability remain; see [the Row milestone](../reports/row-menu-milestone-158.md).

## Current0.1.157 — generic battle item results

The retained Android victory stop now grants item420 once and returns field
control at14572/map1/gen21. Its full archived failure reproduces exactly with
the frozen156 core and is verified before the new loader rebuilds the successful
prefix. Four complete replay/tamper checkpoints match in two independent runs.

The shared result owner consumes16 original result cases,12 scene3 cases and16
verified drawing worlds. All639 positive item records pass76,680 boundary
contexts;487 monster definitions have positive drop candidates. These are
result-entry proofs, not whole-fight claims. The4,580-context battle outcomes
remain unchanged, with67 admitted learned records/144 bounded/111 menu entries.

All265 Release checks are covered:264 in the full run and the historical
missing-owner assertion in a focused rerun using its explicit compatibility
profile. Original assertions/fixtures stay intact; production code did not change
after the full run. All3,061 historical hashes/four real saves verify. Config/Quick Save/Save are already committed in156; party-menu coverage
remains7/10, with Job/Ability/Row outstanding. No new story map or natural battle
family: playable Lux remains15181/map500/gen22. See
[the result milestone](../reports/item-result-milestone-157.md).

## Current0.1.156 — Config and save-menu integration

Party-menu coverage increases4→7 entries with Config, Quick Save and Save.
Seven PC Config controls reach actual gameplay/audio owners. Save consumes the
real VM gate; the required map-load default for special variable5:6 is adopted
from existing ARM authority. Quick Save has a separate file and title resume.
Old journals, named-slot protections and the read-only renderer remain intact.

All512 original scalar/selection cases, independent frontend journals, four
complete replay/tamper specimens and262 Release tests pass. The full battle
outcome arrays stay identical over4,580 contexts. All3,046 historical hashes and
four real saves remain exact; tests use isolated storage/diagnostics.

Story stays at playable Lux15181/map500/gen22, with ten reached maps/four natural
formation IDs. The user requested menus first and reported an item-reward stop.
Its matching14535/map1/gen20/formation1 capture is preserved. Next is the generic
battle item-result owner; story remains on hold. See
[the milestone](../reports/menu-system-milestone-156.md).

## Current0.1.155 — actor movement frequency and playable Lux

The original shared0x20–0x24 owner now passes317 retail property subsequences
in3,170 contexts;231 prescribed literal queues complete and86 retain classified
implementation gaps. Original calls resolve the previous alpha-label error.
Two sealed exports retain1,862 recorded cases and1,871 top-level calls each.
All260 Release tests pass, and whole-battle outcome arrays/metrics are unchanged.

Lux's arrival completes309 frames/eight dialogue records later, at15181/map500,
generation22/player33,31, with player control. A separate12-frame walk out/back,
menu entry and exact upgraded replay are verified. The journal records the old
wait profile and new adoption as explicit zero-time compatibility epochs after
strict archived-failure verification. No gameplay-state injection or weakened
checksum is used. Ten reached maps/four natural formation IDs remain coverage.

Next: playable town/story, menu/progression integration and the next retail map
transition. No new menu/save owner or learned battle admission is claimed.
All3,023 baseline hashes/four current real saves and read-only siblings verify.
See [the milestone](../reports/actor-frequency-milestone-155.md).

## Current0.1.154 — generic flash owner and Lux continuation

Field0x2b setup and shared wait now reuse existing countdown/trigger/draw owners.
All207 retail sites across104 indexed maps pass1,863 coupled contexts. The new
2,463 model/vector cases include153,216 lifecycle frames. All259 Release tests
pass; whole-battle4,580-context record outcomes remain identical (67 admitted
learned/144 bounded/111 menu entries). This completes one generic family.

Lux advances249 successful frames and three dialogue records to14872/map500,
actor11/slot8/owner10/queue index2/command0x20. Town control remains pending.
Ten distinct maps and formations1,2,5,150 remain route coverage; no new natural
battle or menu/progression/save owner. Next: consume the exact actor-alpha
command contract, implement the shared0x20..0x24 family, then resume Lux.
The scan finds317 queues/617 command occurrences across73 indexed maps.

Of3,006 baseline hashes,3,005 stay exact. Live Mobile play updated Slot1; its new
snapshot independently replays at8270/map1 and is preserved without restoration.
The other three real saves are unchanged. No RE blocker is demonstrated.
See [the milestone](../reports/field-flash-milestone-154.md).

## Current0.1.153 — generic dialogue controls and Lux continuation

The shared0x30/0x31 owner now passes all481 retail sites across296 indexed map
records in2,886 isolated contexts. Speaker/money gates consume a scoped Oracle
text contract; the existing PC skin/font remain approximations. This completes
one control family, with no whole-scene admissions or battle-predicate changes.
The full4,580-context battle rerun has identical record outcomes:67 admitted
learned/144 bounded/111 menu entries.

The verified old failure resumes to14623/map500/generation22/player33,31,
event10/block95/payload15295/opcode0x2b SetBGColor. Lux advances788 successful
frames through13 dialogue records; town control is still pending. Ten maps and
natural formations1,2,5,150 remain the route metrics. No new menu/progression/save
owner or natural battle is claimed. All258 Release tests pass;2,990 historical
hashes and four saves remain exact. No new RE blocker is demonstrated.

Next: generic flash setup/wait handoff, then resume Lux immediately. It has207
static sites across104 indexed map records, mature Oracle flow/screen contracts
and existing native countdown/trigger/draw owners. Read
[the milestone](../reports/dialog-control-milestone-153.md).

## Live route — Lux arrival, 2026-11-05 (runtime0.1.152)

Ordinary inputs advance from the Castle Lux courtyard through map1 to the town
arrival at13835/map500/generation22/player33,33, adding a tenth distinct map.
Eight NPC records exercise the automatic owner naturally; three move in pixels.
The arrival scene reaches the generic0x31 ResetMessageMode implementation gap.
Source/before/complete-failure replay, tamper rejection and independent full
journals pass; inspected renders preserve the exact states. See
[the route milestone](../reports/castle-lux-route-152.md).

Oracle's mature dialog/message/text contracts support the next generic
dialogue/display-control batch0x30/0x31. There are387 reset and94 mode-store
sites across296 indexed map records, with20 original vectors replayed on the
pinned model. No new RE blocker is demonstrated. Wider presentation, wrapped
motor work and battle families remain separate from this live story priority.

Runtime/admission remain0.1.152/67 learned IDs. Five focused tests pass; the
unchanged257-test build is reused. All2,980 prior hashes/four actual saves
verify. Town scene completion and playable control there are not yet claimed.

## Current0.1.152 — generic NPC owner and gate dialogue

The shared GetPassFlags/MoveCharaAuto family now binds existing collision,
commands, controllers, RNG and passive-hit delivery. It keeps the NPC selector
separate from keyboard suppression and scopes current-parameter waits to the
new owner. No retail-ID handler or admission-predicate expansion is introduced.
See [the milestone](../reports/npc-wander-0.1.152.md).

Across1,679 retail map records, the fresh census finds372 wander NPCs:264
isolated owner passes and108 motor-wrap gaps. Four choice streams repeat across
2,328 contexts; the native conformance matrix has4,024 cases. Passing isolated
contexts do not imply whole-map admission. All257 Release CTests pass;2,963
historical hashes/four actual saves verify.

The real route reaches13579/map600/generation20/player23,39 after Biggs's gate
dialogue, with16 neutral frames of restored control and no retained runtime
boundary. One NPC moves naturally. Independent complete journals agree and
tamper/replay/render checks pass. Next is courtyard/story exploration, retaining
the108 known wrap gaps for a separately verified motor batch when relevant.
Battle admission stays67 learned IDs; wider authority pins remain intact.

## NPC contract review — 2026-11-04, runtime0.1.151

Step #1 reconciles the current Oracle wander specification with native actor,
collision, command, RNG and replay owners. Original collision evidence already
settles the0xc40 gate. New scoped ARM captures settle face duration0, ordinary
command mode and automatic dispatch ordering. NPC blocked same-facing selection
differs from keyboard suppression and requires its own generic selector.
See [the review](../reports/npc-wander-contract-review-151.md).

Two independent1,320-command/1,444-dispatch captures match; all eight focused
Release tests pass, and2,958 old hashes/four real saves verify. No runtime,
version, admission, story boundary or global authority pin changes. No genuine
RE blocker is demonstrated for the next flat cardinal batch. Step #2 implements
that family, censuses actual NPC eligibility and resumes Castle Lux; wrapped
motor adoption stays separately scoped. Commit the completed review locally.

## Current live route — 2026-11-04, runtime0.1.151

After the generic targeting commit5851e90, actual Castle Lux walking reaches
13440/map600/generation20/tile23,56 and the automatic NPC pass-flag/RNG service
for actor slot4/pattern2. This evidence milestone introduces no runtime change.
Complete source/before/failure replay, altered-state rejection, independent
byte-identical journals and two inspected read-only renders pass. All2,952
prior file hashes/four real saves verify; the unchanged runtime retains its256
passing Release tests. See [the story boundary](../reports/castle-lux-boundary-151.md).

Prioritize the generic NPC motor family next. Oracle already documents the
original wander rules; retain any actual contract seam explicitly rather than
labelling a missing native service NEEDS_RE. The story gains no new map or battle
family in these16 successful ticks. Commit every completed milestone locally.

## Current 0.1.151 — generic BSC targeting, 2026-11-04

One capability batch now owns original BSC target selectors and saved lists.
The complete retail census remains512 magic/50 commands/840 scripts and4,580
entry contexts. Raw script exceptions decrease938→676 contexts and367→248
distinct scripts. After separating24 original NULL preconditions, implementation
gaps are652 contexts in238 scripts. Earlier TARGET-mode guards are replaced; default ACTION
targeting remains separate. Admission stays67 learned IDs; no guard broadening.

The1,008-case pinned-model matrix and native saved-list/VM checks complement
the existing deep action/replay/render tests. All256 Release CTests pass; prior
evidence and four real saves remain exact. See
[the milestone](../reports/bsc-target-0.1.151.md) and its separate validation and
census reports. No new original ARM-call total or whole-action sibling pass is
inferred from entry coverage.

Story resumes immediately: Castle Lux northbound walking reaches13440/map600/
generation20/tile23,56 and identifies automatic actor4/pattern2's pass-flag/RNG
service as the next field boundary. No additional map or battle family is
claimed from these16 successful ticks. Every completed milestone is committed
locally at the user's explicit request; never push.

## Current strategy review — 2026-10-30 (runtime 0.1.150)

Coverage-driven subsystem integration now governs planning. Retail spells are
conformance specimens and regressions. The first review audits 29 Oracle
subsystems and 83 immutable model/spec/vector pins, inventories 512 magic
records / 50 commands / 840 distinct BSC records, and runs 4,580 isolated entry
contexts. No gameplay or admission changes: 67 learned IDs admitted, 144 bounded,
111 menu entries. Entry/service success is not full-action conformance.

Recommend generic BSC targeting/saved-target ownership: 266 observed script
frontiers, including 125 bank0 scripts; 72 blocked learned records depend on it.
Full admissions remain conditional on later owners and conformance. Oracle's
committed battle authority mostly predates the gameplay pin; missing Seraph
handlers are IMPLEMENTATION GAP, not NEEDS_RE. Dirty 0.33.0 work is excluded.

Existing Castle Lux route replays to13424/map600/generation20 during walking,
without a retained boundary. Nine observed map IDs / four formations / no
natural magic use in that journal. After one targeting milestone, resume story
exploration immediately; keep major presentation adoption separately pinned.

See [the first milestone report](../reports/coverage-strategy-first-milestone.md),
[census](../reports/battle-capability-census.md),
[authority audit](../reports/oracle-adoption-audit.md) and
[ranked capabilities](../reports/battle-capability-priorities.md). Historical
evidence, original saves, runtime and existing expected outputs remain intact.

## Current 0.1.150: Castle Lux entry and field map names

Started clean at `f82db3e6f4153319f7c873514792b2404aa45e61`, after the
command-47 review. The user selected field presentation/story progression.
The saved diagnostic identifies map 600/event 30/block 0/payload 27980/opcode 0x02.
ShowMapName now executes its native stores, closes on the original key/step
predicate and draws the localized first-line banner through the existing PC
skin/pixel font. Wider camera, backdrop, screen-filter and other story owners
remain separate. No whole field-frame or Android GPU parity claim.

Actual Slot 3's 0.1.128 journal verifies at 13360/map 1/generation 19, tile (68,69).
The unchanged 149 library and 114 exact committed headers reproduce the old stop
at 13407/map 600/generation 20 through real collision-safe walking into world
event 12. No setup overlay, state injection or player-slot write. Four original
files (three distinct complete journals) verify; the full failed state matches
before prefix reconstruction, and altered state rejects. Original desktop
metrics are pinned for replay; display still uses the embedded pixel font.

Both resumed and fresh walking routes show retail name 307, Castle Lux, at 13408.
The banner remains through the arrival fade at 13420, dismisses at 13422 and
normal walking resumes at 13424. All 12 output files are read/checksummed; all
five distinct complete journals replay. Forty read-only field renders/banner
plans and five visually inspected exact-frame captures pass, including expanded
map display. Complete-file byte identity alone supplies deduplication.

All 255 Release CTests pass (1140.95s, eight workers). Native evidence
compares 640 original ARM calls: 256 event stores, 256 close predicates and 128
draw plans, zero NULL hits, byte-identical fixture/metadata regeneration.
KeyTrigger/GetMapName run natively; step/reference, text/font/window services
are recorded seams. The reviewed 250-case portable dialog fixture is not counted
as 250 new executed cases. Seven committed model/spec/fixture pins are archived.

All 2,823 prior artifact entries (2,821 distinct files)/42 manifests,
early frozen control authority and all four actual saves remain exact. The
command 47 review is included in preservation. FFOracle/FFSmith stay read-only;
no dirty source or moving fixture is imported. Existing gameplay, presentation,
menu and Memorandom owners retain their pins; the map-name intake is scoped.
General Auto-battle, remembered-target cursor, command 47, wait-effect release,
0x96's 22-byte filter and other unsupported branches remain bounded.

Next choices: continue the Castle Lux story; separately adopt the 0x96 screen
filter and its full-screen drawing; or remembered-target cursor support.
The user chooses before implementation. One verified milestone per local
commit; never push.

See `docs/FIELD_MAP_NAME.md`, `reports/map-name-0.1.150.md`,
`reports/map-name-fixtures.json` and `reports/commit-0.1.150.txt`.

## Historical command 47 review — 2026-10-30 (runtime remains 0.1.149)

Started clean at `84009662d36f8d61cb097d24ae73a82e417ea93e`.
The user selected the command-47 dependency review. Command 47 remains bounded;
no runtime source, CMake, existing test or binary changes. This is a verified
review milestone, not a new implemented runtime version.

Exact committed decoding inventories all 840 distinct retail BSC records and
23,768 reachable instructions. No COMMAND 47 or command-type ACTION reference
is found; none of 113 passive abilities binds it and no magic script field
selects 847. This is evidence that a normal entry point is not established,
not proof that the original engine can never reach it dynamically.

Script 847 has ten reachable packets, separate TARGET FB, EFD 1:86, airborne
clear, byte-630 clear, zero-power/status-1 physical result, F5/F6, byte-630 set
and FF. The second trailing FF is unreachable. The unchanged adapter stops at
the first TARGET, PC 145942, before any packet completes. An isolated explicit
EFD probe borrows the base actor, renders all 30 scene frames and restores all
resource pools; no new graphics primitive was needed for that sample. Neither
probe is a real menu route, native numeric matrix or Android GPU parity claim.

Two existing native-contract targets pass and the decoder inventory regenerates
byte-identically. The 253/253 full Release result remains the implemented 0.1.149
checkpoint; the full suite is not rerun for unchanged runtime sources/binaries.
All 2,807 prior frozen files, 41 manifests, early control authority and all four
actual saves remain exact, including raw Git artifact bytes. Seven exact source
pins are recorded. FFOracle/FFSmith stay read-only; no runtime update is adopted.

Next practical targets: field presentation/story progression or remembered-target
cursor support. Command 47 first needs a genuine entry point, then separately
verified zero-power/status-1, byte-630 and F5/F6 lifecycle contracts. The user
chooses before implementation. One verified milestone per local commit; never push.

See `docs/COMMAND47_REVIEW.md`, `reports/command47-review-fixtures.json` and
`reports/commit-command47-review.txt`. Future preservation chains must use
`reports/command47-review-preservation.json` plus the new review manifest,
which extends the 0.1.149 frozen evidence without changing its runtime version.

## Historical 0.1.149: Memorandom remembered-command correction

Started clean at `7337847d829a2256edfb4d1e7e65af1edfc22d4d` (0.1.148).
The user selected Memorandom after ordinary Dragoon Jump completed. Confirming
a Memorandom pick with command memory exactly 1 now keeps the original cleared
record, including command -1. Ordinary commands still write their command/pass/
target data; cancellation and other memory settings keep their original behavior.
The native reset preserves hand bytes, padding and entry IDs. No new RNG draw.

Only this correction is adopted from exact FFOracle commit
`f2b061fcabb7b15fe212040406983e415ed1e5f7`. Four committed source/fixture blobs
are hash-pinned; the 918-case menu fixture (44 EndBattleMenu cases) is reviewed
authority, not an executed 918-case FFSeraph claim. The independent native matrix
executes 768 original EndBattleMenu calls, including real SetCommand, timer and
queue work, with whole battle/member images, ordered external services, zero
NULL hits and byte-identical fixture/metadata regeneration. Gameplay 0.13.0,
presentation 0.19.0 and menu pins retain all their other owners.

A separate recorded lab input (kind 11/profile 3) equips Sol's compatible mastered
Light-side Memorist job 13 and command memory 1. Real Equipment input removes
automatic-status gear; collision-safe walking reaches formation 1. The original
148 failure at frame 8097 preserves remembered Defend 3 and flags 0x60000000.
It uses the unchanged committed combat library plus two archived setup-only
translation units, not an unchanged whole executable. Complete failed state
verifies before prefix reconstruction; altered state rejects.

All 253 Release CTests pass (1071.91s, eight workers). All eight original
checkpoints verify. All 17 new saved files are read/checksummed and all 17 distinct
complete journals replay. Resumed and fresh real menu routes clear the record,
complete Change, reach the next menu without a stale cursor, then remember an
ordinary Defend normally. MP stays 111 during Memorandom/Change. Actual battle
results and controllable field return complete at 8769/8770. All 1,626 continuation
battle frames render; seven exact-frame captures are inspected. The broader
survey stays at 211 learned spells, 111 actual menu entries, 67 admitted IDs and
144 explicit family boundaries.

All 2,736 prior artifact entries (2,734 distinct files)/40 manifests and all
four actual saves remain exact. FFOracle/FFSmith remain read-only; no dirty module
or fixture is imported. Display controls and both Jump milestones remain intact.
General Auto-battle, remembered-target cursor selection, persistent wait-effect
release and command 47 retain their boundaries. Newer field presentation remains
review-only. The old Memorandom guard exists only for archived failure validation.

Next choices: separately pinned field presentation/story; a review of command 47
and its dependencies; or separately scoped remembered-target cursor/Auto-battle
work. The user chooses before implementation. One verified milestone per local
commit; never push.

See `docs/BATTLE_MEMORANDOM.md`, `reports/memorandom-0.1.149.md`,
`reports/memorandom-fixtures.json` and `reports/commit-0.1.149.txt`.

## Historical 0.1.148: ordinary Dragoon Jump

Started clean at `dcd8d680154c809a9f03bd9cba433b3a9511ab5b`, preserving
the display controls, world-map scaling and pixel font work committed after 0.1.147.
The user selected ordinary Jump commands 22/23. Exact retail scripts 822/823
now execute takeoff, the native airborne charge, 200% physical landing, damage
and standing return. Ordinary Jump spends no MP. Boost Jump magic 162/command
45 remains separate; command 47 and unrelated script families stay bounded.

New services bind only inside exact bank 1/mode 4 records 822/823. Transfer
flushes owned pending actions, uses original command/timer/queue owners and
writes BC's forced-charge bits. Stack depth 8 and nonzero persistent wait-effect
release reject before mutation. Existing orientation matrices are additionally
scoped to EFD 1:2/3 and the actor executing ordinary Jump. Older expected outputs
and other actor/effect guards remain unchanged.

A separate recorded lab loadout uses mastered Dragoon job 9/innate Jump 62.
Actual Equipment input removes automatic-status gear and equips Spear 115 from
stock, then ordinary collision-safe walking enters formation 1. The original
failure at frame 7840/PC 142862 uses the unchanged committed combat library with
two archived setup-only translation units. It is not an unchanged whole
executable. Full failed state verifies before prefix reconstruction; altered
state rejects. No live battle-state injection or actual player-slot write.

All 251 Release CTest targets pass (1176.89s, eight workers). All 26 new
saved files are read/checksummed; all 20 distinct complete journals replay.
All six original setup/failure checkpoints verify. Three Jump continuations,
including two fresh real menu selections, preserve 101 MP. They render all
976 continuation battle frames. Both routes complete results and controllable
field return, at frames 8161 and 8464. Seven exact-frame captures are inspected.
Native evidence compares 768 original ARM calls, zero NULL hits, with byte-
identical fixture/metadata regeneration. Both complete retail effect probes
restore their original resource counts. The spell survey stays at 67 admitted
IDs/144 family boundaries and 111 actual menu entries among 211 learned spells.

All 2,652 prior artifact entries (2,650 distinct files)/39 manifests and all four
actual saves remain exact. Gameplay 0.13.0, presentation 0.19.0 and menu pins
stay unchanged. FFOracle/FFSmith stay read-only; only immutable source blobs and
the private hash-pinned ARM harness are consumed. Newer field presentation and
Memorandom corrections remain review-only. The entire display-controls commit
is retained and included in the successful full regression run.

Next choices: a separate review of command 47 and its dependencies; separately
pinned field presentation/story; or Memorandom. The user chooses before the
next implementation. One verified milestone per local commit; never push.

See `docs/BATTLE_DRAGOON_JUMP.md`, `reports/dragoon-jump-0.1.148.md`,
`reports/dragoon-jump-fixtures.json` and `reports/commit-0.1.148.txt`.

## Historical 0.1.147: Boost Jump and its dedicated landing command

Started clean at `da44c8886f89e7da8d3b88a4ad57a293cb4964f1` (0.1.146).
The user selected Boost Jump and its Jump command. Retail magic 162 runs its
original takeoff, self palette and airborne flag, then transfers to command
45/script 845. The existing native ATB queue supplies the airborne wait.
Landing uses the original 230% physical attack, reversed self fade, impact,
background shake, flag cleanup and damage scheduling. Boost costs 10 MP once.
Normal Dragoon Jump commands 22/23 and the separate command 47 stay bounded.

Services bind only inside exact bank 1/mode 4 records 162 and 845. The command
handoff flushes real pending actions, writes the native command-result word
and retires the takeoff frame. It preflights the owned eight-record stack;
older generic action APIs and all historical expected outputs stay unchanged.
Boost effects and the borrowed caster use original orientation matrices.
The additional range is scoped to EFD 1:29/30 and the actor executing Boost.
Other effect and actor orientation boundaries remain in place.

The unchanged 146 library, 113 headers and frozen helper capture the original
stop at frame 7713 before payment (111 MP). The full failed state verifies
before prefix reconstruction; altered state rejects. No live state injection
or real save-slot write supplies a result.

All 248 Release CTest targets pass (2472.52s, eight workers). All 19
saved files are read/checksummed; all 18 distinct complete journals replay.
All 887 continuation battle frames render. Two actual casts spend
111→101→91 MP, each with seven takeoff and 13 landing packets, real airborne
charge, damage, shake cleanup and restored standing pose. Results return to
the field at 8601, controllable at 8617.
Original ARM evidence compares 4,272 calls, zero NULL hits and byte-identical
regeneration of four fixture/metadata pairs. Both complete retail effect
probes and seven canonical visually inspected captures pass. The 211-spell
survey has 67 admitted IDs, 144 family boundaries and 111 actual menu entries.

All 2,542 prior artifacts/38 manifests and all four real saves remain exact.
Gameplay 0.13.0, presentation 0.19.0 and menu pins stay unchanged. Oracle HEAD
remains the reviewed 0.32.0 commit. Newer committed field presentation and
Memorandom corrections remain review-only. Discovery reads of two unchanged
paths were verified byte-identical to immutable Git blobs before use; no
dirty module or fixture was imported. FFOracle/FFSmith remain read-only.

Next choices: (1) ordinary Dragoon Jump commands 22/23 with a separate loadout
and replay; (2) separately pinned field presentation/story; (3) Memorandom.
User chooses first. One verified milestone per local commit; never push.

See `docs/BATTLE_BOOST_JUMP.md`, `reports/boost-jump-0.1.147.md`,
`reports/boost-jump-fixtures.json` and `reports/commit-0.1.147.txt`.

## Historical 0.1.146: Smash and Piercing Blast

Started clean at `b3d5cc0f37d8770c3de5e0d9e738d0adbd63245c` (0.1.145).
Piercing Blast executes its original direct spell attack, strength-based
formula, front draw order, retail motion and color-17 target palette. The
original order is restored before damage/apply yields and script retirement.
Smash executes a real weapon-action child at 175% power, impact override
EFD 1:31, reversed target fade, effect wait and original power/override reset.
Base MP costs are 18 and 10 respectively, charged once. Nested attacks are free.

Only exact live bank 1/mode 4 records 161/164 receive the new services.
The earlier family predicates and scripts stay separate. ACTOR_ORDER 0xE6
has a native-verified object owner; other party commands, unrelated scripts,
Runic/refunds, field use and existing rendering boundaries remain guarded.
Active script-161 priorities enter checkpoint fingerprints with a scoped tag;
earlier checkpoint fingerprints retain their historical shape.

The unchanged 145 library, 113 headers and frozen helper capture both original
stops before payment. Complete failed states verify before prefix rebuilding;
altered states reject. Both real menu routes complete damage, original script
retirement, results and controllable field return. No live state injection or
actual save-slot write supplies a result.

All 243 Release CTest targets pass (2641.33s, eight workers), including
the complete older replay suite and new native/effect/live checks. All 17
saved files are read/checksummed; all 16 distinct complete journals replay.
All 602 continuation battle frames render, including motion and results.
Original ARM evidence compares 4,384 calls, zero NULL hits, with byte-identical
fixture/manifest regeneration. Two complete retail effect probes and six
canonical inspected captures pass, plus a later Piercing motion inspection.
The 211-spell survey has 66 admitted IDs and 145 explicit family boundaries,
with 111 actual menu entries.

All 2,451 prior artifacts/37 manifests and all four actual saves remain exact.
Gameplay 0.13.0, presentation 0.19.0 and menu pins stay unchanged. FFOracle has
no newer commit than reviewed 0.32.0; its dirty tree is never imported. The
committed field presentation and Memorandom correction stay review-only.
FFOracle and FFSmith remain read-only. No newer update is adopted.

Next choices: (1) Boost Jump with its original jump-command owner;
(2) separately pinned field presentation/story; (3) Memorandom.
User chooses first. One verified milestone per local commit; never push.

See `docs/BATTLE_SCRIPTED_STRIKES.md`, `reports/scripted-strikes-0.1.146.md`,
`reports/scripted-strikes-fixtures.json` and `reports/commit-0.1.146.txt`.

## Historical 0.1.145: Thunder Slash and Gale Crescent

Started clean at `bf649d9b34b7afddd34dd2f378009b1302fb5eac` (0.1.144).
Thunder Slash and Gale Crescent now execute their exact retail battle scripts.
Thunder Slash combines an 80%-power Thundara with a real weapon-action child,
the original lightning impact override and yellow target palette. Gale Crescent
uses wind physical damage, original target-count scaling with a power cap of
72, its actor spin, wind impact and green target palette. Base MP costs are
9 and 7 respectively, charged once. Nested attacks do not consume extra MP.

New script services bind only within exact live bank 1/mode 4 records 158/159.
Other physical scripts, ATTACK sub-operations, party commands, scale transforms
and per-part rotations retain explicit boundaries. Gale's actual 90°/360° actor
motion now draws through the original sine-table geometry; its final native
360° state is preserved. Flat actors retain the existing drawing path.

The unchanged 144 library, all 112 source headers and frozen helper capture
both original pre-payment stops. Whole failed states verify before successful
prefix reconstruction, and altered states reject. Actual menu routes complete
Thunder Slash, single-target Gale after Thunder, and two-target Gale, then
results and controllable field return. No live state injection or real save
slot write supplies these results.

All 238 Release CTest targets pass (2431.50s, eight workers), including
the complete old replay suite and new native/effect/live checks. All 20 saved
files are read/checksummed; all 17 distinct complete files fully replay.
All 608 live continuation battle frames render, including spin and results.
Original ARM evidence compares 5,856 calls, zero NULL hits, with byte-identical
fixture/manifest regeneration. Three complete retail effect probes and six
inspected captures pass. The 211-spell survey has 64 admitted IDs and 147
explicit family boundaries, with 111 actual menu entries.

All 2,346 older artifacts/36 manifests and all four actual saves remain exact.
Gameplay 0.13.0, presentation 0.19.0 and menu pins remain unchanged. Oracle
0.32.0's committed field presentation and Memorandom correction stay review-only.
Native evidence uses the pinned original binary and private harness. FFOracle
and FFSmith remain read-only; no moving dirty tree is consumed or update adopted.

Next choices: (1) Smash and Piercing Blast; (2) separately
pinned field presentation/story; (3) Memorandom. User chooses first.
One verified milestone per local commit; never push.

See `docs/BATTLE_SCRIPTED_ATTACKS.md`, `reports/scripted-physical-0.1.145.md`,
`reports/scripted-physical-fixtures.json` and `reports/commit-0.1.145.txt`.

## Historical 0.1.144: Mega Raise

Started clean at `1e8cbb69b58d53b00f08ef1b042a07f0a7141869` (0.1.143).
Mega Raise now runs its original bank 1/script 202, rather than treating it
as an ordinary healing spell. Target save/load, direct Raise, damage/apply
yields, attack modifiers and the half-max-HP loop connect to existing native
battle owners. Its base 99 MP cost is paid once; the nested Raise pays no MP.
The shared retail effect and revived character model use existing resources.
All other scripts and unsupported ATTACK sub-operations remain bounded.

The unchanged 143 library, all 111 headers and unchanged frozen 143 helper
capture two original stops before payment: a living party and Nacht knocked
out by real Comet input. Whole failed states verify before prefix rebuilding;
altered states reject. Live continuation leaves living Nacht at 1010 HP and
revives KO Nacht to 505/1010. Nacht attacks, then both routes complete results
and controllable field return (frames 8119 and 8694). No live state injection
or actual save-slot write supplies these results.

All 232 Release CTest targets pass (2433.25s, eight workers), including
the complete old replay suite and the new native/effect/live checks. All 18
saved files are read/checksummed; all 14 distinct complete files fully replay.
Original ARM evidence compares 2,208 calls, zero NULL hits, with byte-identical
fixture/manifest regeneration. Two complete retail effect probes and six
inspected renders pass. The 211-spell survey has 62 admitted IDs and 149
explicit family boundaries, with 111 actual menu entries.

All 2,254 earlier artifacts/35 manifests retain exact working/raw Git bytes.
All four actual saves retain their original hashes. Gameplay 0.13.0,
presentation 0.19.0 and menu pins stay exact. Oracle's reviewed 0.32.0 commit
and Smith HEAD stay unchanged; no newer update is adopted. Only immutable
Git blobs and the private hash-pinned ARM harness are consumed. No sibling
write, save-format change, new resource primitive or original GPU parity claim.

Next choices: (1) physical scripted F-Abilities, starting with Thunder Slash
and Gale Crescent; (2) separately pinned field presentation/story;
(3) Memorandom. Choose before implementation. One verified milestone per
local commit; never push.

See `docs/BATTLE_MEGA_RAISE.md`, `reports/mega-raise-0.1.144.md`,
`reports/mega-raise-fixtures.json` and `reports/commit-0.1.144.txt`.

## Historical 0.1.143: Full Cure

Started clean at `cc3c962d22382ee52932c95945483101ec30a78a` (0.1.142).
Full Cure now combines its original special-1 pending-HP initialization,
target-max-HP formula, curable status mask, shared effect and target palettes.
It costs 150 MP under the existing modifier rules. Healing and ailment cure
use the existing owners; Aura/Reflect are preserved. The new family keeps the
old support predicate and all earlier fixture expectations unchanged. Its
native signed-minimum pending-HP edge is isolated from earlier clamp contracts.
Mega Raise and other special/script families remain guarded.

The unchanged 142 library, all 111 headers and unchanged frozen 142 helper
independently capture the original stop at frame 8186 before MP payment.
A separate lab journal equips retail debug accessory 639 and uses one Elixir
through real field menus, reaching 649 MP. Ordinary walking enters formation 1.
The four actual saves and the level-30 profile definition are untouched.
Whole original failed states verify before prefix reconstruction; altered
states reject. Real Tornado/ailment inputs exercise combined healing/cure,
buff preservation, resource cleanup, results and controllable field return.

All 228 Release CTest targets pass (2466.34s, eight workers), including
the full old replay suite and the new native/effect/live checks. All 54 saved
files are read/checksummed; all 26 distinct complete files fully replay.
Native evidence compares 1,424 calls, zero NULL hits, with byte-identical fixture
and manifest regeneration. Two complete retail effect probes and six inspected
renders pass. The 211-spell survey has 61 admitted IDs and 150 explicit family
boundaries, with 111 actual menu entries.

All 2,132 earlier artifacts/34 manifests retain exact working/raw Git bytes.
Gameplay 0.13.0, presentation 0.19.0 and menu pins stay exact. Oracle's reviewed
0.32.0 commit and Smith HEAD are unchanged; no newer update is adopted. Oracle
remains dirty. Only immutable Git blobs and the private hash-pinned ARM harness
are consumed. No sibling write, live HP/status/RNG/stock injection, new save
format, new resource primitive, original GPU parity or live enemy-cast claim.

Next choices: (1) scripted F-Abilities, starting with Mega Raise; (2) separately
pinned field presentation/story; (3) Memorandom. Choose before implementation.
One verified milestone per local commit; never push.

See `docs/BATTLE_FULL_CURE.md`, `reports/full-cure-0.1.143.md`,
`reports/full-cure-fixtures.json` and `reports/commit-0.1.143.txt`.

## Historical 0.1.142: support F-Abilities

Started clean at `10da7d592d52041904348191454e83bcd2865043` (0.1.141).
Lively Lied, Aura, Hastega, Mighty Wall, Esunaga and Dispelga now enter
bounded support owners. Lively Lied uses native mode 8, healing both sides
in slot order. All-party/enemy support groups also follow native slot order,
independent of model coordinates. Aura/Mighty Wall add timed attack-up kind 6 (factor 40/32),
its native queue/refresh/expiry and cyan palette, with Haste taking priority.
Existing healing, Haste/Protect/Shell, status removal, Dispel, shared effects,
target palettes and screen tint owners are reused. Attack-down, mixed Full
Cure, scripted Mega Raise and other special/script families stay guarded.

All six original 141 failures verify completely before prefix reconstruction;
altered states reject and every cast pays MP once. Input-only routes heal
an injured party member and enemy, refresh Aura, expire all support factors,
remove real Silence/Mini, clear enemy Shell/Reflect and complete results
and controllable field return. Each real Dry Ether consumes one stock.
No live HP/status/RNG/stock injection or real-slot writes.

All 225 Release CTest targets pass in the full run (2315.14s, eight
workers). The final native group-order correction also passes focused spell
and live-story reruns (854.70s). All 95 saved files are read/checksummed;
all 60 distinct complete files fully replay under the final owner.
Native fixtures compare 6,696 calls, zero NULL hits, and regenerate exactly;
72 palette profiles include 4,176 complete controller/texture frames. The
211-spell survey has 60 admitted player IDs and 151 explicit family boundaries,
with 111 actual menu entries. Ten retail probes and eight inspected renders pass.

All 1,942 earlier artifacts/33 manifests and all four actual saves retain
their original hashes. Slot 4 remains the level 30 Sol/Nacht lab, World Map
catalog-only. Gameplay 0.13.0, presentation 0.19.0 and menu pins stay exact.
Oracle's reviewed 0.32.0 commit and Smith HEAD are unchanged. Oracle was
already dirty; only immutable Git blobs and the private hash-pinned native
harness are read. Neither sibling is modified. No save-format change,
original GPU parity or live enemy F-Ability-cast claim.

Next choices: (1) special/scripted F-Ability families; (2) separately pinned
field presentation/story; (3) Memorandom. Choose before implementing the next
batch. One verified milestone per local commit; never push.

See `docs/BATTLE_F_ABILITY_SUPPORT.md`, `reports/support-magic-0.1.142.md`,
`reports/support-magic-fixtures.json` and `reports/commit-0.1.142.txt`.

## Historical 0.1.141: offensive F-Ability families

Started clean at `1db1ee4e6b631a2ce61243b194bd82c68cd10470` (0.1.140).
Nine offensive F-Ability records now use established HP math, source attribution,
Stop and per-target/shared effect owners: Magic Missile, Magic Bomb/2/3,
Aqua Breath, Dark, Deep Freeze, Tempest and Dark Star. Aqua Breath uses its
original screen tint; Dark Star restores foreground priority and shared
effects. Deep Freeze combines direct HP damage with the original Stop timer.
No scalar formula, save layout, texture/resource owner or newer upstream
update is added. Scripted and other mixed F-Abilities retain explicit boundaries.

All nine independently captured original 140 failures verify before prefix
reconstruction; altered states reject and each continuation pays MP once.
Actual menu routes test each resumed spell through results and controllable
field return. A separate real Shell/Reflect/Deep Freeze route checks Stop on a living
party member, frozen ATB and expiry. No HP/status/stock/RNG injection
or real player-slot writes.

All 220 Release CTest targets pass: 219 in the full run, followed by the
corrected survey's successful rerun (2178.96s combined; full run eight workers).
New evidence compares 4,176 original ARM calls, zero NULL hits, and regenerates
byte-identically. All 85 saved files are read/checksummed; all 63 distinct
complete files are fully replayed. The 211-spell survey now has 54 admitted
player IDs and 157 family boundaries; actual menus expose 111. Six inspected
renders match complete fully replayed checkpoint bytes.

All 1,773 earlier artifacts/32 manifests and all four actual saves are
preserved. Slot 3 remains runtime 128/frame 13360/Map 1/generation 19;
Slot 4 remains the level 30 Sol/Nacht lab with World Map catalog-only.
Gameplay 0.13.0, presentation 0.19.0 and menu pins remain exact. Oracle's
reviewed 0.32.0 commit and Smith HEAD are unchanged; Oracle remains dirty.
Only immutable Git blobs and the copied hash-pinned ARM harness are read.
Neither sibling is modified. No live enemy-cast or original GPU parity claim.

Next choices: (1) support F-Abilities; (2) separately pinned field
presentation/story; (3) Memorandom. Choose before the next implementation.
One verified milestone per local commit; never push. Preserve all four saves.

See `docs/BATTLE_BLUE_MAGIC.md`, `reports/blue-magic-0.1.141.md`,
`reports/blue-magic-fixtures.json` and `reports/commit-0.1.141.txt`.

## Historical 0.1.140: HP-based formulas, Tornado and White Wind

Started clean at `c3565b074f7e531ef617f4a0ab4b67a961fbae4b` (0.1.139).
Original formulas 3/4/5/7 now calculate max-HP, current-HP, missing-HP and
bounded-random values, including source selection, native spread/RNG,
defense/halving, scaling and original remaining-HP markers. Existing formula
1/2/6/8 paths and frozen expectations stay unchanged. Only bounded Black/Blue
HP records are newly admitted: retail Tornado 39 and White Wind 173.
Pill/song categories, Full Cure's mixed behavior and Mega Raise's script
retain boundaries. No newer upstream update is adopted.

Both independently captured original 139 failures verify completely before
successful-prefix reconstruction; altered states reject. Both stops precede
MP payment, and each resumed cast pays once. Actual Tornado leaves Nacht at
8 HP and Sol at 5 HP. Actual White Wind heals from the caster's current HP,
including exactly 5 HP to each member in the low-HP route. Real Blink, Potion
and Ether keep this route usable; each item consumes one stock. Victory/results
handoff is 9253; controllable field return is 9269, Map 1/generation 15.
No live HP/status/RNG/stock/command injection or real-slot writes.

All 217 Release CTest targets pass (0 failures, 1765.99s, eight workers).
New fixtures compare 5,248 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 33 saved files are read/checksummed; all 20 distinct
complete files are fully replayed. The 211-spell survey now has 45 admitted
player IDs and 166 family boundaries; actual menus expose 111. Five inspected
renders match fully replayed checkpoint bytes.

All 1,687 earlier artifacts/31 manifests and all four real slots are preserved.
Slot 3 remains runtime 128/frame 13360/Map 1/gen 19/state 3246270881843632667;
Slot 4 remains the level 30 Sol/Nacht lab. Gameplay 0.13.0, presentation 0.19.0
and menu pins stay exact. Oracle was already dirty; only immutable committed
blobs and the pinned binary/copied harness are consumed. No sibling writes.

Native evidence covers scalar math, remaining-HP flags, shared effects and
isolated reversal/alias/edge cases. Live evidence covers Black/Blue menu
casts, both party targets, marker consumption, low-current-HP healing and
field return. No original GPU parity or live enemy-cast claim. Unknown
scripts, command/loadout families, Runic/refunds, field-magic activation,
general Auto-battle, Memorandom and story stops remain explicit.

Next choices: (1) offensive Blue Magic families; (2) separately pinned field
presentation/story; (3) Memorandom. Choose the next batch before implementation.
One verified milestone per local commit; never push. Preserve all four slots.

See `docs/BATTLE_HP_FORMULAS.md`, `reports/formula-magic-0.1.140.md`,
`reports/formula-magic-fixtures.json` and `reports/commit-0.1.140.txt`.

## Historical 0.1.139: Drain and Osmose

Started clean at `460d154c5ad8efc70b62a124df6471a4758def94` (0.1.138).
Drain 34 and Osmose 37 now use the original HP/MP transfer owner: available
resources include native delayed deltas, undead targets reverse donor and
recipient, and both pending-delta/result/draw flags preserve native order.
The MP helper deliberately clamps pending HP (C8), not pending MP (D0).
Retail Drain is reflectable; retail Osmose is not. Mixed and unowned records
retain their original boundaries. No new upstream code or fixture is adopted.

Independently captured original 138 failures verify their complete old states
before successful-prefix reconstruction. Altered states reject. Both stops
precede payment; each continuation pays once. Real Fire injures Sol to 906 HP,
then Drain restores him to 1010 while damaging Nacht. Actual Osmose restores
MP from 95 to 104 after paying 1, depletes a Goblin from 2 MP to 0, then gives
no recovery on the empty pool while still paying 1. Enemy Drain, victory and
results complete at 9700; controllable field return is 9716, Map 1/gen 15.
No live HP/status/RNG/stock/command injection and no real-slot writes.

All 214 Release CTest targets pass (0 failures, 1721.22s, eight workers).
New fixtures compare 4,224 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 39 saved files are read/checksummed; all 22 distinct
complete files are fully replayed. The 211-spell survey now has 43 admitted
player IDs and 168 family boundaries; actual menus expose 111. Five inspected
renders match fully replayed checkpoint bytes.

All 1,593 earlier artifacts/30 manifests and all four real slots are preserved.
Normal Slot 3 remains runtime 128/frame 13360/Map 1/gen 19/state
3246270881843632667. Slot 4 remains the level 30 Sol/Nacht lab. Runtime
gameplay 0.13.0, presentation 0.19.0 and menu pins remain exact. Oracle was
already dirty; only immutable committed blobs and the pinned binary/copied
harness are consumed. Neither Oracle nor Smith is written.

Live evidence covers ordinary party/enemy drains, actual HP/MP recovery and
empty resources. Undead reversal, self-targeting, pending-delta/clamp quirks
and reflected action phases have isolated original-native coverage; no live
undead or reflected Drain encounter is claimed. Runic/refunds, field-magic
activation, other formulas, general Auto-battle, Memorandom and known story
boundaries remain explicit. No original GPU parity claim.

Next choices: (1) remaining damage formulas, starting with Tornado;
(2) separately pinned field presentation/story; (3) Memorandom. Choose the
next batch before implementation. One verified milestone per local commit;
never push. Preserve all four real slots.

See `docs/BATTLE_DRAIN_MAGIC.md`, `reports/drain-magic-0.1.139.md`,
`reports/drain-magic-fixtures.json` and `reports/commit-0.1.139.txt`.

## Historical 0.1.138: Blink, Reflect and Dispel

Started clean at `836ad858a31e93b0354cb6b253846d386b5a9696` (0.1.137).
Blink 14 now grants the original two physical-hit charges. Reflect 21 now
bounces eligible spells once to an original random opposite-side target,
plays the shield and destination effects, shows the original green palette
and expires through the native timer. Retail Dispel 22 is unreflectable;
it removes Reflect, Blink, Berserk and the original selective factor/timer
state. Preserve native reapplication, zero/negative timer and buffer quirks.

Independently captured original 137 failures verify their complete old states
before prefix reconstruction. Altered states reject. All three stops precede
MP payment; continuation pays each original cost once. Real inputs consume
both Blink charges, bounce Cure with native caster attribution, wait for
Reflect expiry at 9931, clear Reflect directly with Dispel, then clear actual
Haste/Blink. Victory/results handoff is 9100; controllable field return is
9116, Map 1/generation 15. No live state or inventory injection.

All 211 Release CTest targets pass (0 failures, 1725.41s, eight workers).
New fixtures compare 14,128 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 40 saved files are read/checksummed; all 26 distinct
complete files are fully replayed. The 211-spell survey now has 41 admitted
player IDs and 170 family boundaries; actual menus expose 111. Five inspected
renders match fully replayed checkpoint bytes.

All 1,486 earlier artifacts/29 manifests and all four real player slots are
preserved. Slot 3 remains runtime 128/frame 13360/Map 1/generation 19/state
3246270881843632667. Slot 4 remains the level 30 Sol/Nacht lab. Gameplay
0.13.0, presentation 0.19.0 and menu pins are unchanged. Only immutable
Oracle commits, the pinned native binary and copied harness are consumed;
neither Oracle nor Smith is written. No newer upstream update is adopted.

Runic interception/refunds, field-magic activation, enemy revival action 22,
Curse addition/presentation, general Auto-battle, Memorandom's discrepancy
and remaining spell/story boundaries stay explicit. Native isolated tests
cover both bounce directions and edge cases; the live route covers party
Reflect bouncing Cure to a monster. No original GPU parity claim.

Next choices: (1) battle HP/MP transfer spells, starting with Drain/Osmose;
(2) separately pinned field presentation/story; (3) Memorandom. Choose the
next batch before implementation. One verified milestone per local commit;
never push. Preserve all four real slots.

See `docs/BATTLE_UTILITIES.md`, `reports/utility-magic-0.1.138.md`,
`reports/utility-magic-fixtures.json` and `reports/commit-0.1.138.txt`.

## Historical 0.1.137: Enemy forms and gradual petrification

Started clean at `bbd18e334addf3b45b40b96a08d04f0e490bb720` (0.1.136).
Enemy Mini/Frog changes now load the original alternate controller and run
action 21. Image 83 is Mini, 82 is Frog; clearing restores the actual monster
record image/palette. Preserve current visibility/cached color, native nested
action choice, sounds 45/95, controller blink order, old-image disposal and the
same scene object. Existing unsupported alternate-model calls without the
new explicit current-object owner retain their boundary.

Gradual Stone (0x100) now applies/progresses through AddSlowlyStone. First use
sets count 0; repeat applications add 5 and status intervals add 1. Above 19,
party members receive Stone through original cleanup; enemies use original
death ownership. Preserve signed timer arithmetic, Stop/skip rules, completion
priority and ordinary cure counter retention. Beak 359/Petrifying Gaze 365
are pure enemy-only records; no new learned player spell is fabricated.
Existing Golden Needle, Remedy and Esuna removal already own actual 0x100 removal.
The original count-dependent grayscale and overhead sequence 5 now draw.

Real inputs resume two independently captured original 136 enemy-form stops.
These stops occur after MP payment: resume spends zero additional MP. Both
controller images blink, actual Mallet/Maiden's Kiss restore the Goblin,
both forms are reapplied, and Esuna restores each again. Victory/results
handoff occurs at 9340; the visible controllable field returns at 9356,
Map 1/generation 15. No live HP/status/RNG/action/inventory injection.
Enemy-only gradual Stone has native setter/spell/interval/cure/palette/display
contract coverage; no natural Beak/Gaze encounter replay is claimed.

All 206 Release CTest targets pass (0 failures, 1637.23s, eight workers).
New fixtures compare 8,048 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 33 saved files are read/checksummed; all 20 distinct
complete files are fully replayed. The 211-spell survey retains 38 admitted
player IDs and 173 family boundaries; actual menus expose 111. Four inspected
renders match fully replayed checkpoint bytes.

All 1,372 prior artifacts/28 manifests and all four real player slots are
preserved. Normal Slot 3 stays runtime 128/frame 13360/Map 1/gen 19/
state 3246270881843632667; Slot 4 stays the level 30 Sol/Nacht lab.
Gameplay 0.13.0, presentation 0.19.0 and menu pins remain exact. Oracle was
dirty at the start; only immutable committed blobs and the pinned native
binary/copied harness are used. No newer code or fixture update is adopted;
Oracle/Smith are never written. See the source review for observed HEAD/status.

Curse addition/presentation, enemy revival action 22, general Auto-battle,
remaining spell/item/script families and known story stops remain bounded.
Next choices: (1) battle utility/status spells, starting with the visible
Blink 14, Reflect 21 and Dispel 22 boundaries; (2) separately pinned field
presentation/story progression; (3) the Memorandom menu correction.
Choose the next batch before implementing it.
One verified milestone per local commit; never push. Preserve Slots 3 and 4.

See `docs/BATTLE_PETRIFICATION.md`, `reports/petrify-magic-0.1.137.md`,
`reports/petrify-magic-fixtures.json` and `reports/commit-0.1.137.txt`.

## Historical 0.1.136: Confuse and Berserk automatic commands

Started clean at `3e51ecebbaf5753afbfcce4481b38895c90d3f79` (0.1.135).
Confuse 11, Berserk 16 and pure Entice 393 now enter native spell execution.
Status application clears guard/commands in original order, starts original
turn counters and immediately replaces queued commands when required. Ready
party members cancel their menu and queue Attack with native automatic charge;
enemies retain their optional Confuse script or request automatic action 18.
Confuse selects absolute random party/enemy sides, including self; Berserk
uses original enemy cursor order. Combined status retains all-enemy attacks
when the first applicable command requests them. Target modes 0/1/2/4/5/6/9
are owned for physical attacks; remaining modes retain explicit boundaries.

Actual cures within 0x5f7f reuse original command/timer recovery. Physical
Confuse wake uses the existing native clear request. Expiry remains per turn,
through InitATBWait; no artificial per-frame decrement or new persisted state.
Original overhead sequences 3/10 now draw. Static enemy Berserk uses original
red fade; Confuse alone adds no static tint. Palette priority is preserved.

Real inputs apply both statuses to Nacht and Goblins, execute automatic attacks
and cure each party status with one Remedy. A real Toad keeps eight automatic
Berserk attacks nonlethal; the status expires naturally. Maiden's Kiss restores
Nacht, then actual victory/results and ready field return complete. The old131
friendly-attack failure verifies in full before rebuilding its prefix; the
resumed physical hit damages and wakes sleeping Nacht. Both original135 spell
failures also verify before migration, and altered old states reject. No live
HP/status/RNG/command/inventory state is injected. No real player slot is written.

All 199 Release CTest targets pass (0 failures, 1840.49s, six workers).
New fixtures compare 7,856 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 50 saved files are read/checksummed; every one of the
38 globally unique complete files is fully replayed (40 per-session replays).
The 211-spell survey has 38 admitted player IDs/173 family boundaries; real
menus expose 111. Four inspected renders match fully replayed checkpoint bytes.

All 1259 prior artifacts/27 manifests remain byte-identical. Actual Slot 3
remains runtime128, frame13360, Map1/generation19/state3246270881843632667;
Slot 4 remains the level30 Sol/Nacht lab. Oracle0.32.0
`f2b061fcabb7b15fe212040406983e415ed1e5f7` and Smith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` remain untouched. All source/assets/
fixtures are exactly pinned. No newer source or fixture update is adopted.

Final verification observed independent uncommitted work in Oracle after
the clean pre-commit audit. Its HEAD still matches the exact reviewed commit.
Only filenames/status were inspected; dirty contents were neither read nor
adopted. Smith remains clean. See `reports/auto-command-final-upstream-136.json`.

The five battle modules are unchanged upstream. auto.py changes only the
remembered-command helper: Memorandom should retain command -1. Its Confuse/
Berserk/target routines are unchanged. Preserve the existing Memorandom
discrepancy boundary for a separately verified menu batch. Oracle's event0x96
22-byte SetScreenFilter correction and new field presentation contracts are
review-only future opportunities. Gameplay0.13.0, presentation0.19.0 and menu
pins remain exact; no moving tree is consumed.

Enemy form models, gradual petrification, Curse addition/presentation, enemy
revival action22, other spell/item families and known story stops stay bounded.
Next choices: enemy forms/gradual Stone; separately pinned field presentation
and story progression; or the now-documented Memorandom menu correction.
One verified milestone per local commit; never push. Preserve Slots3 and4.

See `docs/BATTLE_AUTO_COMMANDS.md`, `reports/auto-command-0.1.136.md`,
`reports/auto-command-fixtures.json` and `reports/commit-0.1.136.txt`.

## Historical 0.1.135: Stone, Mini and Frog recovery

Started clean at `1f5a7a272f942203dc0a7a18625a6b925860a18c` (0.1.134).
Mini 6, Toad 30 and Break 35 now have bounded native application. Golden
Needle 427, Maiden's Kiss 428 and Mallet 429 enter the original item action.
Mini/Frog use native XOR toggles when cast and bit removal when cured.
The existing sprite selector loads image 4/animation 0 for Mini and image 2/
animation 3 for Frog; recovery restores the original job appearance through
the same scene object. Native sound 45 and the model-change flag are preserved.

Stone application reuses original dead-status and command cleanup while
preserving HP on party members. Its gray palette uses native colors 0x707070ff
and 0x9a9a9aff. Stone clearing also clears gradual petrification, preserves
its counter words, and follows the original ATB/action recovery branch.
The clear owner accepts actual removed bits within 0x597f. Remedy and Esuna
reuse it; actual Confuse/Berserk and other unowned removals retain a boundary
before partial clearing. No new persisted fields or save format.

Real input routes apply Mini, Frog and Stone to Nacht and cure each with its
corresponding item. A second Mini toggles Mini off. Remedy clears both form
bits; Esuna clears a second real Stone. Healthy Golden Needle still consumes
once. Five item uses spend one each and no caster MP; nine spell casts keep
their native costs. No live HP/status/RNG/action/inventory state is injected.
Nacht then attacks, finishes victory/results at 11920 and reaches a fully
restored, controllable field at 11936, Map 1/generation 15.

The unchanged old 134 core/header/helper independently captured Mini's failure
1870985775752204679 at 7661, Map 1/generation 14, MP 111. Its whole failed image
verifies before rebuilding prefix 16093925202414551624; altered captures reject.
Old frozen inputs and expected outputs are preserved. Legacy status migration
checks only the first failing actual owned request, with mixed/unowned bits
still guarded.

All 194 Release CTest targets pass (0 failures, 2350.87s, four workers).
New fixtures compare 3,456 original ARM calls with zero NULL hits and
byte-identical regeneration. All 41 new saved files are checked, and 25
unique complete files are fully replayed. The broader 211-spell survey has
36 admitted player IDs / 175 explicit family boundaries; real menus expose 111.
New live replay verification checks every file/checksum and replays each
byte-identical complete file once. Deduplication includes its entire input
journal; distinct journals are always replayed. This changes only the private
new helper, leaving all earlier frozen helpers untouched.

All 1165 prior artifacts/26 manifests and all four actual player slots are
preserved. Slot 3 stays runtime 0.1.128, frame 13360, Map 1/generation 19,
state 3246270881843632667. Slot 4 remains the level 30 Sol/Nacht lab.
Oracle 0.32.0 `f2b061fcabb7b15fe212040406983e415ed1e5f7` and Smith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` remain unchanged and untouched.
No newer code/fixture update is adopted. Gameplay 0.13.0, presentation 0.19.0
and menu pins remain exact. Native binary/decompile/harness and new evidence
have exact hashes in the source review and manifest.

Enemy form-model changes and gradual-petrification application/progression
remain separate owners. Friendly physical mode 0, enemy resurrection action 22,
Confuse/Berserk, other spell/item families and known story stops stay bounded.
Next choices: Confuse/Berserk command behavior; enemy forms/gradual Stone; or
separately pinned field presentation and story progression. Local commit only;
never push. Preserve normal Slot 3 and the Slot 4 lab.

See `docs/BATTLE_SHAPES.md`, `reports/shape-magic-0.1.135.md`,
`reports/shape-magic-fixtures.json` and `reports/commit-0.1.135.txt`.

## Historical 0.1.134: Common battle status cures

Started clean at `c94e70970e92da351656f910127d6b6c3efc0ab9` (0.1.133).
Echo Grass 430, Eye Drops 431, Antidote 432, Sacred Candle 433 and Remedy 434 now
share the original item action. Their effects 309–313 queue native signed
clear masks, play the retail cure effect and consume exactly one item without
spending caster MP. Healthy targets still consume once, matching the original.

Curse removal 0x4000 is newly owned, in original order before basic ailments,
Poison and Sleep/Paralysis cleanup. Existing command/ready-ring and timer
owners are reused. Only actual removed bits within 0x580f are accepted. Remedy
keeps a boundary for actual Stone, transformation, Confuse/Berserk and other
unowned bits. Golden Needle, Maiden's Kiss and Mallet remain separate owners.
Curse removal also serves already admitted Basuna/Esuna; their other actual
unowned cure bits stay guarded. No new persisted state is introduced.

Real inputs start from Nacht's real Silence. Echo Grass cures it; another real
Silence is cured by Remedy, real Poison by Antidote, and real Sleep by Remedy.
The first Sleep attempt retains an actual enemy physical wake before Remedy;
its empty use still consumes once. A second real attempt cures Sleep. Real
healthy Eye Drops/Sacred Candle/Antidote uses are preserved. Nacht attacks and
victory/results hand off to the field at 11470. A separate saved-input
continuation proves a fully restored, controllable field at 11486, Map 1/
generation 15, after 16 neutral frames. No live state is injected here.

Separate, explicitly isolated adapters seed Blind/Curse/mixed preconditions
and run actual item UI, consumption, effects, reflection and removal. Existing
pending Blind/incapacitation/poison additions use runtime services; Curse is a
seeded bit. They emit no replayable-looking saves and make no real player
Curse/Blind infliction or Curse presentation claim.

The independent old 133 failure 12769923082844876065 verifies before rebuilding
prefix 6154120735561392782 at 7892, Map 1/generation 14, MP 106, Echo Grass stock 99.
Altered captures reject. Only owned item requests or first actual Curse-clear
requests migrate after complete old-state verification. Mixed unowned removals
keep their old failure. All previous expected outputs remain frozen.

All 190 Release CTest targets pass (0 failures, 2292.12s, four workers).
New evidence compares 1,600 original ARM calls and completes 50 full saved-
checkpoint replays (27 unique states), including a supplementary replay
through complete field restoration. Three isolated adapter cases are separate.
The 211-spell survey stays at 33 admitted player IDs and 178 family boundaries.
All 1063 older frozen artifacts/25 manifests and all four player slots are
preserved. Normal Slot 3 stays runtime 0.1.128, frame 13360, Map 1/generation 19,
state 3246270881843632667. Slot 4 remains the level 30 Sol/Nacht lab.
FFOracle 0.32.0 `f2b061fcabb7b15fe212040406983e415ed1e5f7` and FFSmith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` are unchanged and untouched. The
field/presentation updates remain review-only; no newer code/fixture adopted.

See `docs/BATTLE_CURE_ITEMS.md`, `reports/cure-item-0.1.134.md`,
`reports/cure-item-fixtures.json` and `reports/commit-0.1.134.txt`.
Next choices: Stone/Mini/Frog cure and model restoration, Confuse/Berserk and
command behavior, or a separately pinned 0.32.0 field-presentation batch.
Known story stops stay separate. Local commit only; never push. Preserve
ordinary Slot 3 and the Slot 4 lab.

## Historical 0.1.133: Battle recovery consumables

Started clean at `39e4868cc376f2da45895f963a95112b57b4f099` (0.1.132).
The shared native item action now owns Potion, Hi-Potion, X-Potion, Ether,
Dry Ether, Elixir, Phoenix Down, Megalixir and Dirty Magazine's 10-MP battle
use. These nine items map to eight recovery effects (297–304). Field-specific
item services and other battle item families remain separate.

Items keep their raw ID until the original mapping stage. The action checks
stock and command eligibility, consumes once through the existing inventory
owner, performs the original item pose and applies fixed HP/MP, full HP/MP or
KO recovery. Full-resource uses still consume once. Casting spends no MP.
Native stock/equipped exceptions, enemy/playback skips and missing-stock
step 500 are compared against the original engine. The original MP helper's
C8-clamp quirk is preserved. Only actual item contexts gain these owners;
unrelated spell/enemy contexts and raw weapons keep their boundaries.

Nine actual menu uses exercise every compatible item. Phoenix Down revives
Nacht's real Comet KO. Potion queues 100 HP, Hi-Potion 500, X-Potion 2000,
Ether 50 MP, Dry Ether 150 and Dirty Magazine 10. Elixir heals one target and
Megalixir heals both party members. Actual target/list cancellation consumes
nothing. The revived Nacht attacks and the party completes victory/results
and field return at 10725. Live routes inject no gameplay state or inventory.

The independent old132 failed image5930738460993599088 verifies before
rebuilding prefix5645238572335102517 at 7987, Map 1/generation 14, MP 71,
Phoenix Down stock 99. Altered saves reject. Migration checks the exact failing
actor and actual mapped family; unowned item/weapon stops keep their old image.

All 186 Release CTest targets pass (0 failures, 1529.59s, four workers).
New evidence compares 1,088 original ARM calls and completes 41 full saved-
checkpoint replays (22 unique states). The 211-spell survey stays at 33
admitted player IDs and 178 family boundaries; nine item contexts are newly owned.
All 986 prior frozen artifacts/24 manifests and all four player saves remain
unchanged. Normal Slot 3 stays runtime 0.1.128, frame 13360, Map 1/generation 19,
state 3246270881843632667. Slot 4 remains the separate level 30 Sol/Nacht lab.
FFOracle started at 3b798b8beb6b3d5b587182600a2aa6cb926a14e8 with external dirty
work. During validation it committed 0.32.0 at
`f2b061fcabb7b15fe212040406983e415ed1e5f7`. That exact commit was reviewed,
including its 0x96 SetScreenFilter 22-byte correction and field/screen contracts.
No update was adopted; no dirty source was read. FFSmith remains clean at
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc. Neither sibling was modified.

See `docs/BATTLE_CONSUMABLES.md`, `reports/consumable-magic-0.1.133.md`,
`reports/consumable-magic-fixtures.json` and `reports/commit-0.1.133.txt`.
Next choices: status-curing battle items, Confuse/Berserk and command
behavior, or a separately pinned 0.32.0 field-presentation batch. Known field/story stops remain separate. Local commit only; never
push. Preserve ordinary Slot 3 and the Slot 4 lab.

## Historical 0.1.132: Raise, Arise and party KO recovery

Started clean at `4a0293530f845dd1324123e6b91326ae5e626c65` (0.1.131).
Raise 9 and Arise 24 now complete their original spell and party restoration
paths. Raise restores maxHP/16 plus its original bounded random amount;
Arise queues full healing. Native KO removal, guard/status cleanup, both ready
rings, job model restoration, critical-HP flags and ATB restart retain their
original order. Arise still consumes the original KO-clear RNG after its
full heal. No new persisted state or checkpoint fingerprint fields are added.

Four real menu casts start from Nacht's actual Comet KO: Raise, Arise and a
second Raise against the living target. The revived Nacht attacks again;
the route completes victory/results and field return. Original MP costs are
paid once: Raise 22, Arise 54. Live routes inject no HP/MP/status/RNG/action state.
The independent old131 Raise failure verifies its complete partial image
before rebuilding its successful prefix; altered captures reject.

Native fixtures compare 2,048 original ARM calls with zero NULL hits, including
complete normalized battle images, random draws and ordered service requests.
Spell actions and KO restoration have separate fixtures; model/ATB/effect
adapters receive real-input and retail-asset coverage. Enemy revival action 22,
item consumption, mixed revival cures, scripts and interception keep explicit
boundaries. Phoenix Down is a follow-up battle-item milestone.

All 183 Release CTest targets pass (0 failures, 1360.53s, four workers).
New evidence compares 2,048 original ARM calls and completes 19 full saved-
checkpoint replays (12 unique states). The 211-spell survey admits 33 player
IDs and retains 178 family boundaries; actual default menus still expose 111.
All 929 earlier frozen artifacts/23 manifests and all four player saves are
preserved. Normal Slot 3 stays runtime 0.1.128, frame 13360, Map 1/generation 19,
state 3246270881843632667. Slot 4 remains the level 30 Sol/Nacht lab. FFOracle
`3b798b8beb6b3d5b587182600a2aa6cb926a14e8` and FFSmith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` remain untouched by this work.
Oracle acquired external uncommitted changes after the clean initial audit;
none were read or adopted. Only the exact committed source blobs were used.
No newer source update adopted; gameplay/presentation/menu pins stay exact.

See `docs/BATTLE_REVIVAL.md`, `reports/revival-magic-0.1.132.md`,
`reports/revival-magic-fixtures.json` and `reports/commit-0.1.132.txt`.
Next choices: battle consumables including Phoenix Down, or Confuse/Berserk
and command overrides. Field/story stops remain separate. Local commit only;
never push. Preserve ordinary Slot 3 and the Slot 4 lab.

## Historical 0.1.131: Sleep, Paralysis and compatible cures

Started clean at `2803e0c47924a452f4af7ff5059c8066ab2c4fc9` (0.1.130).
Sleep 29 and Basuna 10 now have bounded native spell execution. Esuna 20 also
clears Sleep/Paralysis. Enemy records 343/356/373 share the owner; their
individual encounters and a player-selected Paralysis spell are not claimed.

Native additions cancel guard/command work, initialize quarter-timers and
accumulated recovery, and remove ready-ring entries. Cures clear original timer
words and commands. Recovery uses actual speed and RNG with original signed
arithmetic and different Sleep/Paralysis thresholds. Stop pauses recovery;
existing scheduler/menu rules block incapacitated actors. Original static enemy
tints, overhead animations and neutral restoration are owned without new
runtime texture or checkpoint fingerprint state.

Real menu routes cover Sleep, Basuna, Esuna, an actual enemy Sleep miss/retry,
undamaged natural enemy recovery and waking Nacht through an actual enemy
physical hit. The cured party route completes victory/results/field return.
All costs are paid once. Real routes inject no HP/MP/RNG/status/action state.
Paralysis recovery and cure use clearly isolated pending requests through the
actual runtime reflection/status/model services. Friendly physical target mode
0 retains its captured failure and exact replay.

The independent old130 Sleep failed state verifies before rebuilding its
captured successful prefix. Altered states reject. Only newly owned family IDs
migrate; generic status/interval failures reproduce their old partial image and
only rebuild for a newly owned first failed request. Mixed unowned ailments,
revival, scripts, interception/refund and persistent effects stay guarded.

All 179 Release CTest targets pass (0 failures, 1246.87s, four workers).
New evidence compares 7,728 original ARM calls and completes 30 full saved-
checkpoint replays (16 unique states), plus the retained friendly-target
failed-state replay. The survey admits 31 player IDs and retains 180 boundaries.
All 855 earlier frozen artifacts/22 manifests and all four player saves are
preserved. Normal Slot 3 remains runtime 0.1.128, frame 13360, Map 1/generation 19,
state 3246270881843632667. Slot 4 remains the separate Sol/Nacht level 30 lab.
FFOracle `3b798b8` and FFSmith `02eb9f4` stay clean and untouched; relevant
committed Android code is unchanged. No newer update adopted.

See `docs/BATTLE_SLEEP_PARALYSIS.md`, `reports/sleep-magic-0.1.131.md`,
`reports/sleep-magic-fixtures.json` and `reports/commit-0.1.131.txt`.
Next choices: revival/KO recovery, or confusion/Berserk and command overrides.
Known friendly-target and field/story stops remain separate targets. Local
commit only; never push. Preserve ordinary Slot 3 and the Slot 4 lab.

## Historical 0.1.130: Basic battle ailments and cures

Started clean at `2f1e753ac7e321dc2008b46dc0c8cd8be85a64fe` (0.1.129).
Silence 5, Poison 28 and Esuna 20 now complete bounded native casting, effects,
status work and return. Compatible enemy records 374/429 share the owner;
archived Poisona 3 retains its existing execution and checkpoint path.

Poison/Venom, Blind and Silence have native addition/clear owners, immunity
filtering and original status priority. Silence cancels native singing/Runic/
chant words; real persistent effect payloads stay guarded. Esuna clears only
currently owned actual ailments. Basuna's retail mask targets different bits
and remains guarded. Static enemy fades use original colors/strength and restore
after cure. The GUI borrows original overhead Blind/Silence/Poison/Venom
animations without adding runtime textures or changing gameplay fingerprints.

Real input routes cover Silence and Esuna with ready-menu sealing/restoration,
Poison timer damage and Poisona cure, and actual enemy Poison miss/retry,
stacked Silence and Esuna palette restoration. Costs are paid exactly once.
The party route completes victory/results and returns to the field. No live
HP/MP/RNG/action/status state is injected. Full failed-state validation precedes
migration of the independently captured old129 Silence stop; altered states
reject. Other old status failures migrate only when their first failed actor's
actual request is newly owned.

All 173 Release CTest targets pass (0 failures, 1131.33s, four workers).
New evidence compares 5,680 original ARM calls and completes 33 full saved-
checkpoint replays (23 unique states). The survey admits 29 player IDs and
retains 182 explicit family boundaries.
All 778 earlier frozen artifacts/21 manifests and all four actual saves are
preserved. Normal Slot 3 stays at frame 13360, Map 1/generation 19, runtime 0.1.128,
state 3246270881843632667. Slot 4 remains the separate Sol/Nacht level 30 lab.
FFOracle `3b798b8` and FFSmith `02eb9f4` stay clean/untouched; twelve immutable source
blobs confirm relevant Android code unchanged. No newer update adopted.

See `docs/BATTLE_BASIC_AILMENTS.md`, `reports/ailment-magic-0.1.130.md`,
`reports/ailment-magic-fixtures.json` and `reports/commit-0.1.130.txt`.
Next choices: further battle ailments/cures, or the recorded field/story stops
(Map 500 automatic movement and Map 600 opcode 2). Preserve saves and unsupported
boundaries. Local commit only; never push.

## Historical 0.1.129: Quake, Comet and shared spell effects

Started clean at `8ea7109a8a65b637f032e738185a764da476a723` (0.1.128).
Quake 43 and Comet 45 now complete original HP execution, shared/primary effect
routing, costs and return in the Sol/Nacht lab. Sixteen compatible enemy record
IDs share the bounded owner; other categories and dependencies stay guarded.
Shared effects use the first resolved target's side, play once when appropriate
and apply palettes only to eligible targets. Native priority, mirroring and
staggering are retained. Comet executes original nested EFD268.

Quake sets horizontal actor/background shake amplitudes 4/8 and periods 2/3,
marks eligible targets and clears all shake words/markers at original action
cleanup. Existing Main-tail offsets and shared RNG are reused. Real Quake
consumes 50 shake draws, returns at 7848, completes victory/results and returns
to the field at 7895. Comet returns at 7822/7810 against an enemy/Nacht; its real
friendly cast KOs Nacht and completes actual party model/palette cleanup.
All three live casts pay 40 MP once. No gameplay state is injected.

Old128 Quake failed state8722080766473239129 verifies before rebuilding its
independently captured prefix18137065937358838758 at 7689, Map 1/generation 14,
MP111. Altered captures reject. Migration is limited to the newly owned18 IDs.
Three new native fixture families compare 4,280 ARM calls, complete battle or
palette/texture images and RNG/service order, with zero NULL hits. Original
fixtures and retail dependency inventory regenerate byte-identically. Isolated
effect probes retire both Quake variants and Comet/nested owners correctly.
They are explicitly separate from real input routes and full checkpoint replay.

All 167 unique Release CTest targets pass (0 failures, 1287.72s, four workers).
All 14 new full checkpoint replays and 4,280 new native comparisons pass.
The broader survey admits 26 player IDs and retains 185 family boundaries.
All 718 earlier frozen artifacts/20 manifests and all actual saves are preserved.
The current ordinary Slot 3 starts at 13360, Map 1/generation 19, runtime128,
state 3246270881843632667. Oracle3b798b8 and Smith02eb9f4 stay clean/untouched;
relevant committed Android sources are unchanged. No newer update adopted.

See `docs/BATTLE_SHARED_MAGIC.md`, `reports/shared-magic-0.1.129.md`,
`reports/shared-magic-fixtures.json` and `reports/commit-0.1.129.txt`.
Next reasonable batches: remaining timed/permanent battle statuses, or remaining
battle command families. Preserve normal Slot 3 and Slot 4 lab. Never push.

## Historical 0.1.128: Sap, Stop and Doom

Started clean at `e07ea28335d70fd49f2aa4d599e2f2fa4b4662c5` (0.1.127).
Bio 36 and Stop 38 now have bounded native execution owners. Compatible enemy
records 334/400/426/485/492 share those owners. Stop cancels queued commands,
blocks ATB/menu readiness and expires through its original timer. Sap directly
loses maxHP/128 on each due tick, updates critical state and calls native death
when lethal. Doom counts down with actual speed, pauses under Stop and uses
the shared death owner; the runtime now supplies party model reconstruction.
Doom's original borrowed-number draw projection is owned.

Native duration rules distinguish Doom (never halved for multiple targets)
from Stop/Sap. Bio's per-target effects and matching target palettes stagger
by three frames. Persistent gray Stop and green Sap palettes preserve original
priority and restoration. Other status, script and shared-effect boundaries
remain explicit. Last Resort 98 still requires BSC 97. The Doom runtime test has
explicit isolated setup; it does not claim a live player-selected route.

Live UI routes cover Stop and single/all-party Bio through complete expiry,
MP payment and full input replay. The controlled old127 Stop failure verifies
state17372660423928543550 before rebuilding independently captured successful
prefix13633095166594726117 at frame7667, Map 1, generation 14, MP111. Altered old
captures reject. Only newly owned spell IDs receive this migration.

All 162 distinct Release CTest targets pass across the full run and corrective
rerun (161/162 initially; corrected live target1/1). New fixtures compare 3,678
ARM calls; 20 distinct new full checkpoints replay.
All four actual saves and all 658 earlier frozen artifacts/19 manifests are
preserved. Slot 3 advanced externally to frame 13360, Map 1/generation 19,
state 3246270881843632667 (runtime 0.1.128), and its read-only copy fully
replays. Slots 1/2/4 match their starting hashes. Oracle3b798b8 and Smith02eb9f4 remain clean and untouched; twelve
immutable source blobs show relevant Android code unchanged. No update adopted.

See `docs/BATTLE_CONTROL_STATUS.md`, `reports/control-magic-0.1.128.md`,
`reports/control-magic-fixtures.json` and `reports/commit-0.1.128.txt`.
Next reasonable batches: Quake/Comet shared effects, or remaining timed status
owners. Preserve normal Slot 3 and the Slot 4 lab. Local commit only; never push.

## Historical 0.1.127: Regen and periodic battle updates

Started clean at `35342a9d2270a2c873e7105db417997e3058fe33` (0.1.126).
The separate Sol/Nacht lab now completes Regen 17 through native casting,
black-background prelude, effect 77, timed application, healing numbers and
expiration. Its retail record costs 12 MP and requests 32 healing ticks.
The survey admits 22 learned player IDs and retains 189 family boundaries;
default battle menus still expose 111 records.

The new owner preserves timed immunity, queued duration halving, first-apply
countdown initialization and reapplication without restarting that countdown.
Native interval work decrements by two, queues maxHP/64 healing, requests the
original number effect and consumes the final tick before clearing Regen.
Existing damage/reflection work caps HP. The Regen palette uses native red,
strength 96 and duration 6, with priority over the owned factor colors. The
existing bottom HUD and complete status palette fingerprint are reused.

Side HP/MP periodic arithmetic, timer reloads and ordered critical-display
updates now have native coverage. Direct HP depletion requiring death handling,
field-element expiry, Sap/Stop/Doom and other unowned statuses remain explicit
boundaries before mutation. Live song activation is a separate retained family.

The preserved old126 library captures Regen's original stop at frame 7652,
Map 1, generation 14, MP 111. Loading verifies failed state 16852470729521234429
before rebuilding independent prefix 6863364962437724560; altered captures
reject. Only the newly owned Regen family receives this migration.

Live routes resume the old stop and separately create an actual surviving Fire
injury through UI input before casting Regen. Each verifies 32 healing queues,
32 original healing-number effects, actual HP recovery, native expiration and
full replay of saved states. No HP/MP/RNG/action/formation/status is injected.
Three new original ARM fixtures compare full images or complete controller/
texture work, RNG and ordered services with zero NULL hits and exact regeneration.
All 157 unique Release CTest targets pass (0 failures, 940.85s, four workers).
The new fixtures compare 5,850 ARM calls; 17 new full checkpoints replay.

All four actual saves and all 606 earlier frozen artifacts/18 manifests remain
preserved. Oracle 3b798b8 and Smith 02eb9f4 are clean and untouched. Twelve
immutable source blobs show relevant Android code unchanged from gameplay
35d1207; no newer update is adopted. Existing source and fixture pins remain.

See `docs/BATTLE_REGEN.md`, `reports/regen-magic-0.1.127.md`,
`reports/regen-magic-fixtures.json` and `reports/commit-0.1.127.txt`.
Next reasonable batches: Sap/Stop/Doom and remaining timed status owners, or
shared group/extra/shake effects for Quake and Comet. Preserve normal Slot 3
and the Slot 4 lab. Local commit only; never push.

## Historical 0.1.126: Slow, Haste, Protect and Shell

Started clean at `ef4205ec66741060a0a583e05b9e77c1ba9d85fd` (0.1.125).
Continued the broader battle-spell batch in the separate Sol/Nacht lab. Slow 4,
Protect 8, Shell 15 and Haste 18 now own native timed queues, application and
expiration, original per-target effects and persistent status palettes. Native
speed factors are 8/16/24; Protect/Shell use damage factors 24/32. Existing
bottom-screen icons and ATB colors read these actual words. The survey now has
21 admitted player IDs and 190 explicit family boundaries among 211 learned
records; the default menus still expose 111.

The numeric setters preserve immunity, signed arithmetic, refresh/opposition
rules and duration halving for multiple targets. The scheduler checks owned
timers before poison and refreshes native waiting animation after expiration.
Unowned automatic status bits, attack factors, ailments and periodic work retain
their guards. Persistent palette event 2 uses duration 6, strength 160 and native
speed/Protect/Shell precedence; its full active work enters the fingerprint.
Old neutral and earlier spell/palette fingerprints retain their shape.

The controlled old125 Protect capture stops at frame 7657, Map 1, generation 14,
with MP 111. Loading verifies failed state 4217844766003886434 before rebuilding
the independent prefix 12668254840299753117; altered captures reject. Only IDs
4, 8, 15 and 18 receive the newly owned family migration.

Six actual UI casts cover all four spells, Shell on both party members and
Slow followed by Haste. They verify exact MP payments, effects, factor/timer
application, real HUD icons, palette restoration and native expiration. Saved
active/returned/expired states replay completely. No player HP/MP/RNG/action,
formation or live status data is injected.

New original ARM fixtures cover spell queue/action images, factor setters and
complete interval images, plus full persistent palette controller/texture work.
Expectations use the pinned original binary with explicit seams and zero NULL
hits. Exact hashes, invocation counts, replays and rendered evidence are in the
milestone report. All 153 unique Release CTest targets pass: 152 in the full run, then the
corrected obsolete Haste-boundary test in a focused rerun; production unchanged.

All four actual player saves and 543 prior frozen artifacts/17 manifests remain
preserved. Oracle 3b798b8 and Smith 02eb9f4 remain clean and untouched. Twelve
immutable source blobs show relevant Android code unchanged since gameplay
35d1207; only Mobile documentation differs. No newer update is adopted.
Existing gameplay, presentation, menu and earlier fixture pins remain.

See `docs/BATTLE_STATUS_MAGIC.md`, `reports/status-magic-0.1.126.md`,
`reports/status-magic-fixtures.json` and `reports/commit-0.1.126.txt`.
Next reasonable batches: remaining timed ailments/periodic status owners, or
shared group/extra/shake effects for Quake and Comet. Preserve normal Slot 3 and
the Slot 4 lab. Local commit only; never push.

## Historical 0.1.125: Holy and third-tier elemental spells

Started clean at `c4a83c499a7d2bc151f90457a40dff2adddff1b3` (0.1.124).
Continued the requested broader battle batch with Holy, Firaga, Blizzaga and
Thundaga. Their missing dependency is the original visualbit 0 black-background
prelude, followed by existing per-target effects. Shared group/extra IDs are
zero in these records; actual shared routing remains guarded. Blizzaga's
mirrorbit 2 rule is retained. There are 17 admitted player spell IDs and 194
explicit family boundaries among 211 learned records; menus still expose 111.

The black phase sets RGB 0, alpha 0->128 and duration 5 before any explicit tint
override, holds during effects, then fades out and clears native transient work.
Existing DrawBtlBg+50 rendering, palettes, HP/cost/target/order and action owners
are reused. Prior plain/physical behavior and original plain predicate remain.
The native family also admits enemy variants 272–274. Group/extra/shake,
status/timed/aura, MP/drain/high-cap, special/script/Fusion and dynamic
Reflect/Runic/chant-refund/item-consumption boundaries remain explicit.

A controlled old124 UI capture uses the preserved, hashed baseline library and
frozen prefix. Holy stops at frame 7680/Map 1/gen 14 with MP 111. New loading verifies
the original failed state 13246149838186742855 before rebuilding the independently
captured prefix 5555372871931897626; altered states reject. Only the seven newly
owned player/enemy IDs migrate; other boundaries keep their expected behavior.

Five live routes resume Holy, cast each elemental and cast Firaga on both actual
Goblins. They assert black half-opacity, per-target effects/palettes, actual HP
loss, exact MP costs and native return. Every saved active/returned state replays.
512 new original ARM action profiles compare complete images, RNG and ordered
services, zero NULL hits, with exact regeneration. Static asset and isolated
adapter probes label their scope separately and verify nested graph cleanup.

All four actual saves and all 488 previous frozen artifacts/16 manifests remain
preserved. Oracle3b798b8 and Smith02eb9f4 remain clean and untouched; relevant
immutable Oracle code is unchanged from gameplay35d1207. No upstream update is
adopted. Existing gameplay/presentation/menu and earlier fixture pins remain.
All 149 unique Release CTest targets pass (0 failures, 1221.29s, four workers).

See `docs/BATTLE_HIGH_TIER_MAGIC.md`, `reports/group-magic-0.1.125.md`,
`reports/group-magic-fixtures.json` and `reports/commit-0.1.125.txt`.
Next reasonable batches: status/timed spells, or actual shared-group/extra/shake
effects for Quake and Comet. Preserve normal Slot 3 and Slot 4 lab. Local commit
only; never push.

## Historical 0.1.124: plain White/Black HP spells and target palettes

Started clean at `c4a6a9b2fedb53fefeec36ac7db42f100aa6c37d` (0.1.123).
Continued the requested broader battle batch in the separate Sol/Nacht lab.
Ten spells now execute through their original casting, HP/effect and return:
Cura, Curaja, Curaga, Fire, Blizzard, Thunder, Fira, Blizzara, Thundara and Flare.
Existing Cure/Libra/Poisona and the physical-backed family retain their contracts.
The 211-spell survey now has 13 admitted player IDs and 198 explicit family
boundaries; the default loadout still exposes 111 entries and needs other
loadouts for 100 learned records. Learning and execution remain distinct.

New all-target casts use original model-aware target ordering. Signed HP and
source attribution, native costs/seals, ordinary target effects, target palette
mode 2 and restoration are owned. Global tint phases/background layering also
have native fixture coverage; admitted retail records do not request tint.
New palette work alone adds complete controller/texture float bits to the
fingerprint. Older tag-false checkpoints keep their fingerprint shape.

The archived Fire stop at frame 7642/Map 1/gen 14 verifies its original partial
state before rebuilding the independently captured successful prefix. Altered
old states reject; still-unsupported spell stops are not migrated. The live
routes resume Fire, cast Blizzard on both Goblins, then create real party
injuries through UI-selected Fire and heal both through UI-selected Cura.
There is no live HP/MP/RNG/action/formation injection. Cura has no target palette
and correctly creates none. Actual costs, effects, HP and return are asserted.

The two new fixtures have 512 spell and 1,944 palette top-level ARM invocations,
zero NULL hits, exact regeneration, complete images/state, RNG and service order.
Palette evidence includes 3,132 frame states and 108 reset states. Dynamic
Reflect/Runic/chant-refund, high-cap/drain, status/timed, group/extra/shake,
script/Fusion and item-consumption owners remain explicit boundaries.

All four actual player saves and all 417 previous frozen artifacts/15 manifests
are preserved. Relevant Oracle code remains unchanged from gameplay35d1207;
Oracle3b798b8 and Smith02eb9f4 remain clean and untouched. No new upstream update
is adopted. Existing gameplay/presentation/menu commits and fixture pins remain.
All 147 unique Release CTest targets pass (0 failures, 1065.04s, four workers).

See `docs/BATTLE_HP_MAGIC.md`, `reports/hp-magic-0.1.124.md`,
`reports/hp-magic-fixtures.json` and `reports/commit-0.1.124.txt`.
Next reasonable batch: group visuals for Holy and third-tier elemental spells,
or status/timed spells with their complete effect/removal ownership.
Preserve normal Slot 3 and the Slot 4 lab. Local commit only; never push.

## Historical 0.1.123: battle execution survey and enemy physical magic

Started clean at `c7d54cb7aedc2f5ae6888796e6ce6933f603c476` (0.1.122).
Continued the requested broader battle batch using the separate Sol/Nacht lab.
Normal story and all four actual player slots are preserved; no slot is written.
The survey records 211 learned player spells, discovers 111 entries through four actual
menus and keeps isolated leaf probes separate from complete live input routes.
Three positive routes (Cure, Libra, Poisona) complete; Fire, Chocobo and F-Ability 155
reach their own explicit family boundary without paying MP. The 208 other player
records remain gated. 100 learned spells need additional loadouts. Learned, listed
and executable are distinct. Full-health/no-Poison lab casts do not claim a new
injured-target healing or Poison-cure scenario; earlier native/story tests remain.

The latest actual 0.1.122 capture stopped at frame 12092/Map 1/gen 15, formation 2,
opcode 0x65 PC 4167, enemy 6 requesting Goblin Punch 336. Explicit-target enemy magic
and item requests now preserve native stores/queue behavior. Requests perform no
member-knowledge, MP or data lookup; later owners retain their own boundaries.
The original weighted packet's 91/9 split and single RNG draw are preserved.
Type 2 request support does not claim item-borne execution/consumption is owned.

The strict plain physical-backed HP family now uses original formula 8 weapon/
physical math, hit/element/target ownership, pending HP, casting 2/use 11/effect 12
and return. Scripts, status, palette/tint/group, Reflect, Runic, MP/drain and other
families remain guarded. The actual Goblin Punch plays bank 4/entry 0, damages Sol
71->57 and returns at frame 12148. Three full desktop checkpoints replay. The old
failed state verifies before its successful prefix is rebuilt; tampering rejects.
Historical Cure/Libra/Poisona fingerprints retain their existing behavior.

New native evidence has 249 enemy-request/use/weighted profiles and 312 physical
damage/HP/action profiles: 561 original ARM calls, zero NULL hits, full normalized
battle images, RNG counts and ordered service comparisons. Both fixtures regenerate
exactly. All 364 previous frozen artifacts and 14 manifests remain intact. The three
relevant Oracle battle code blobs are unchanged between gameplay35d1207 and clean
Oracle3b798b8; only Mobile documentation differs. No newer update is adopted.
FFOracle/FFSmith stay untouched; gameplay/presentation/menu pins remain in place.

All 144 unique Release CTest targets pass (0 failures, 1250.10s, two workers).
The complete survey and captured-stop recovery are Release CTest targets.
Next recommended batch: plain White/Black HP spells with original target palette
mode 2/global tint ownership, before status/MP/script-bound families or more story.
Job/Ability screens remain separate. Preserve normal Slot 3 and the Slot 4 lab.

See `docs/BATTLE_EXECUTION.md`, `reports/battle-execution-0.1.123.md`,
`reports/battle-execution-fixtures.json` and `reports/commit-0.1.123.txt`.
Local commit only; never push.

## Historical 0.1.122: separate debug party and automatic Equipment

Started clean at `c566341efceec484046cc838c39183c440a05f8b` (0.1.121).
The user requested a separate broad-testing save before further story progress.
Slot 4 is reserved for the debug lab; this work never writes Slots 1–3.
During verification the actual normal Slot3 advanced to frame11664/Map1/gen15.
Its newer file is preserved and a copied snapshot fully replays with no debug
marker or boundary. Resume that latest player save for normal story work.
The debug party is Sol0 and Nacht4, both level30, with full vitals,112 learned
ability records,211 player spells/F-Abilities and13 compatible mastered jobs each.
Light/Dark job sides remain native. The six original ability cells hold White8,
Black8 and Summon8; learned does not mean simultaneously equipped or executable.

The lab stocks496 named item records, with gear return headroom. Formation book417,
World Map418 and key419 are catalog-only. The user explicitly chose the World Map
exception after owning418 enabled unfinished AddScriptButton0xa0 at common event280/
block9/payload18765. No packet is silently skipped or acknowledged as implemented.
All499 named records remain inspectable; debug-only labels identify untranslated
boot entries. Story flags, NPC registry, roots, wallets and normal saves are retained.
The actual desktop lab derives from a verified copy of the user's older GUI Slot3;
the latest committed Castle Lux generation14 story route remains preserved.

Optimize (O) and Remove All (R) now operate from Equipment slots using original
inventory, hand, lock, alias, strongest-list and HP/MP behavior. Journal kind8 is
explicit debug preparation; kind9 enables automatic Equipment. Kinds4–7 preserve
historical capabilities and compatible97–121 checkpoints. Debug-only fingerprint
metadata never enters ordinary saves. The load/save UI isolates Slot4, verifies
its profile and restores a fresh ordinary runtime when a normal slot is loaded.

The native automatic-equipment fixture matches1536 original ARM calls, including
full-stack refusal, weaker/stronger dual-wield choices, dominant-hand lock quirks,
alias refreshes and restoration after interim HP/MP clamping. Its fixture hash is
ac88088a8c283f6109a2c0901a1fd78cde0fc21d6f09c4f55fcd189a412d3b8a.
Six immutable source paths are unchanged between existing menu pinb17a6a6 and
Oracle3b798b8. Gameplay35d1207/presentationc0cc668 and Smith02eb9f4 stay pinned.

The broad lab scan checks26 member/jobs,299 command lists,390 equipment lists,
all stocked data and original unlock ownership. Both heroes perform real Remove
All/Optimize with conserved bag-plus-equipped totals. Five fixed-layout saves
replay through field return/walking, and the actual GUI save loads, saves and
reloads in Slot4 while protecting normal slots. Unsupported execution is not
claimed complete by catalog/list checks. Integer nearest-neighbor scaling remains.

All 140 unique Release CTest targets pass: 8 focused (192.22s) and
132 remaining (465.60s). The original ARM fixture regenerates exactly,
all 334 previous frozen artifacts remain intact, and the rendered lab/UI is
visually inspected. The verified GUI checkpoint is installed in real Slot4;
normal save files are not overwritten. The newer normal Slot3 is replay-verified.
Catalog/list checks do not claim every action/spell execution is implemented.

See `docs/DEBUG_PARTY.md`, `docs/FIELD_EQUIPMENT_AUTO.md`,
`reports/debug-equipment-0.1.122.md` and `reports/commit-0.1.122.txt`.
Next: use the lab for a broader battle-command/spell execution batch before
resuming the preserved normal story route. Local commit only; never push.

## Historical 0.1.121: field Equipment selection, comparison and exchange

Started clean at `be55c3268ce10cb951ef9d2853e08da655d16d72` (0.1.120).
Equipment now supports all five slots, actual candidate lists and quantities,
three original sort modes, thirteen comparison statistics, equip/unequip,
Q/E member switching, cancel, active saves and return to the field. Manual
exchanges use the real party and shared bag. Optimize and Remove All remain
future work, alongside Ability, Job and Formation screens and special field spells.

New menu openings record journal kind7. Kinds4/5/6 and compatible97-120 saves
retain their historical capabilities and fingerprints; close/reopen an older
restored menu to enable Equipment. Equipment list IDs, signed keys, cursor and
pending/capability metadata have separate fingerprint ownership. S is scoped to
Equipment; Q/E remains scoped to supported member-selection phases. Existing
integer nearest-neighbor scaling and unsupported story boundaries are preserved.

Twelve immutable equipment-source records compare existing menu pin
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` with committed Oracle HEAD
`3b798b8beb6b3d5b587182600a2aa6cb926a14e8`; all six paths are unchanged.
No newer update is adopted. Gameplay/presentation pins remain35d1207/c0cc668.
FFOracle and FFSmith are untouched. The new native fixture executes 1536 original
ARM calls: 512 candidate sorts, 512 removals and 512 comparisons, with zero NULL hits.
It preserves native duplicate-key partition behavior, signed ranks, complete
member/bag images and temporary/restored slot order. Comparison's prescribed
refresh responses are explicit seams; full EquipFunc/widget/GPU parity is not claimed.

The live route uses actual Castle Lux return Map 1/generation 14 and existing gear:
Sol's Short Sword and Leather Shirt, plus Aigis's helmet. It tests hand transfer,
all five slots, empty choices, all sort modes, member changes, comparisons and
exact inventory conservation, with no live item/member/flag/RNG injections.
Six full checkpoints verify active menus, field return and resumed walking.
Separate copied-member checks cover locked slots and a full returned stack.

All 138 unique Release CTest targets pass: 10 focused checks (147.96s)
and 128 remaining regressions (476.74s). Native fixture regeneration
is byte-identical, all 309 prior frozen artifacts match, and three rendered
Equipment screens are visually inspected. Field control returns at frame 7401, with ordinary
walking at frame 7402 on Map 1/generation 14. Six complete checkpoints replay.

Next reasonable targets: original Optimize/Remove All equipment operations
(recommended), or renewed story exploration and its next verified boundary.

See `docs/FIELD_EQUIPMENT.md`, `reports/field-equipment-0.1.121.md`, and
`reports/commit-0.1.121.txt` for scope, evidence and the GitHub Desktop description.
Local commit only; never push. Preserve player slots and earlier evidence.

## Historical 0.1.120: field Magic selection, casting and return

Started clean at `56749a410c804edfa72609c1848c11682207f34c` (0.1.119).
Continued with the recommended field Magic milestone. Magic/Skills now discovers
the actual member's commands and spell lists, preserves original ordering,
placeholders, columns and availability, and supports Q/E caster switching,
party targeting, single/all selection, real spell effects, MP costs, repeated
casting, cancel/no-effect and automatic list return when MP runs out.
Event-driven spells, Teleport and other special field services stay unavailable.
The field Equipment, Ability, Job and Formation screens remain future work.

New desktop openings record journal kind6. Kinds4/5 retain historical capability
semantics, so older complete menu/Items checkpoints still validate. New lists,
selection and pending/capability metadata enter the fingerprint without using
native fields. Q/E masks0x80/0x200 are scoped to Magic command/spell lists.
Compatible97-119 saves remain accepted; close/reopen an older restored menu to
enable Magic. The final castable-spell refresh is scoped to new Magic menus;
legacy equipment/Items refresh behavior and frozen outputs stay unchanged.

All1536 original ARM invocations match:512 command,512 visible spell-list and
512 complete eight-member cast profiles, including ordered services, RNG and
MP costs. Native missing-caster hazards retain a PC guard. Resolved knowledge,
teleport answers, refresh, allocation/clock and sound/RNG are explicit seams;
whole GameClass scratch/MenuFunc/GPU image parity is not claimed.

Real Diana from the archived116 Poison route starts at23 HP/25 MP with Poison.
Her learned Poisona (ID3/cost3) cures it; Cure (ID1/cost4) restores38 HP/18 MP.
A full-target repeat leaves MP unchanged. All seven command/list/target,
post-cast, returned-field and walking saves replay. Walking resumes at9245/
Map1/gen13, state13254710689180683281. There are no live party, inventory,
HP/status or RNG injections. Separate copied retail members verify whole-party
Cure, a single charge, last-MP depletion and disabled-list refusal.
The existing castle-return story branch at7209/Map1/gen14 is preserved; this
menu milestone does not replace player slots or claim a later story advance.

All136 unique Release CTest target names pass:6 focused checks (138.74s)
and130 remaining checks (481.68s). The final package builds. Native fixture
regeneration is byte-identical. All283 prior frozen artifacts in eleven109-119
manifests match unchanged. Source/blob, fixture, binary, harness, asset, replay
and screenshot hashes are in `reports/field-magic-fixtures.json`; see
`docs/FIELD_MAGIC.md` and `reports/field-magic-0.1.120.md`.

Fourteen exact source blobs are unchanged between menu pinb17a6a6 and clean
Oracle head3b798b8. Gameplay35d1207/presentationc0cc668 pins stay unchanged;
FFOracle and FFSmith are untouched. GitHub Desktop description:
`reports/commit-0.1.120.txt`. Local commit only; never push.

Suggested next choices: functional field Equipment using existing verified
equipment rules, or ordinary story exploration from the preserved castle/world
map branch. Let the user choose before the next implementation milestone.

## Historical 0.1.119: functional field Items consumables

Started clean at `eb8e210f4c93a39e9567b5db1d458bb15edd82bc` (0.1.118).
The user selected functional field Items. The actual active bag now supports
localized names/descriptions/quantities, two-column navigation, occupied-party
targeting, category4 whole-party use, HP/MP recovery, status cures, revival and
full restore. Successful flagged use consumes one; no-effect and cancel preserve
stock. Last-item use retains the original six-frame delay. Equipment opens a
read-only details view. Events, Memory, save-point items/restriction providers,
Sort and Discard remain explicit future work; unavailable choices stay usable.

New desktop menu openings use journal kind5 and separate capability/fingerprint
metadata. Old kind4 menu inputs retain historical behavior; complete archived
fingerprints still validate. Old saves restored inside a menu gain Items after
closing and reopening. Compatible97-118 saves remain accepted. Integer-only
scaling, original gameplay boundaries and the real persistent owners are retained.

Native verification covers512 eligibility,512 full member/bag effect and128 list
profiles (1152 original calls), with zero NULL accesses. Complete images, ordered
sounds/refresh/model services and RNG draws match, including holes/aliases and
fixed effects with no slot0 caster. Refresh/model/sound/input boundaries remain
named seams; full MenuFunc/GPU parity is not claimed. All15 retail field-usable
consumables finish the menu Use flow in explicitly prepared independent test bags.

The genuine118 Castle Lux return at7209/Map1/gen14 has an empty bag. New evidence
checks opening Items, empty-slot refusal, active-menu disk replay, field return,
normal walking and mid-step replay. The live story is not granted test items or
modified HP/status/party/RNG. Consumable fixture setup stays outside its journal.

All134 Release CTest target names pass across focused and regression checks.
All261 prior frozen artifacts in ten109-118 manifests match unchanged. Exact
source/blob, binary, harness, fixture and evidence hashes are recorded in
`reports/field-items-fixtures.json`; see `docs/FIELD_ITEMS.md` and
`reports/field-items-0.1.119.md`. Field-use sources match between existing menu
pinb17a6a6 and inspected clean Oracle head3b798b8. Gameplay35d1207 and
presentationc0cc668 pins remain unchanged; FFOracle/FFSmith are untouched.
Local commit only; never push. GitHub Desktop text: `reports/commit-0.1.119.txt`.

Suggested choices after this milestone: field Magic (shared field-use engine),
field Equipment, or continued story exploration from the genuine returned world
map. Let the user choose before the next implementation milestone.

## Historical 0.1.118: stationary actor queues and Castle Lux completion

Started clean at `cc81950aed3795fe8718877fa85441e931acf8dd` (0.1.117).
The user selected the recommended queued-jump batch. Stationary jump lookahead
now accepts bare, repeated and unterminated commands, fixed-facing/property/pose
rows and exhausted cursors. Original markers, action-row skipping, owner release,
triggers, scalar clocks and RNG are preserved. Moving/vertical/turning/random or
relative lookahead, collidable jumps and other unowned providers retain guards.

Newly adopted unmarked queues use the original current-speed/frequency wait rule.
Previously frozen paired/nonjump producer restoration remains unchanged for
replay compatibility. Wider automatic-NPC wait correction is still a separate
contract/migration task; no whole-scene native parity is claimed.

The exact117 library/headers reproduce failed state5693095737714462394 at6202/
Map400/gen13 and prefix5601633260736400377. Full failed-state validation precedes
prefix rebuilding; altered partials reject. Real actor4/slot2 starts at6203 with
owner8, duration14, height16 and Z4. It lands once and releases at6218; the second
0x30 is skipped according to the original rules. Active/released saves replay.

The remaining actual castle scene now finishes. Map1/gen14 becomes controllable
at7209, state4141791257533034847. Ordinary down input starts a step at7213,
state13116816027377626764; that mid-step save also replays full queue, registry
and controller ownership. Original confirmations are used with no flags,
party/status/inventory, encounter or RNG-state injection. Midair and returned-field
PNGs were inspected; rendering is read-only.118 accepts compatible97–117 saves.

All 132 Release CTest targets pass: 3 affected checks (66.33s) and
129 remaining checks (536.39s), with no duplicated target names.
All 512 new ARM profiles match: 5420 native calls, zero NULL accesses, 192
completed queues and 100 recorded random draws. All 256 unchanged old jump
records and their grouped guard checks pass.

All235 prior frozen artifacts (nine109–117 manifests) match unchanged. Native
regeneration reproduces exact hashes. Committed source review found no jump
update/model to adopt. All authority pins and clean Oracle/Smith heads remain
unchanged. Exact source, binary, harness, fixture and evidence hashes are in
`reports/queued-jumps-fixtures.json`; see `docs/QUEUED_ACTOR_JUMPS.md` and
`reports/queued-jumps-0.1.118.md`. Player files are untouched. Local commit only.

There is no retained stop at this verified world-map checkpoint. Suggested next
choices: continue normal story exploration from Map1, extend moving/collidable
actor commands, or implement the first functional field-menu screen. Keep damage
floors, type4 queries, other enemy targeting and the wider wait-restoration seam
explicit. Let the user choose the next milestone; never push.

## Historical 0.1.117: actor appearance and animation selection

Started clean at `984737a7bbf9702512df775cb55b845124f5c7db` (0.1.116),
after committing the user's first priority, walking Poison. The second priority
now uses the full0x5A appearance contract: direct parameters, persistent member,
current party slot or other actor; every replacement/indirection mask, alias order,
old-metadata0x90 reset, signed animation base/look, actual image/controller binding
and native override flag. Missing or unsafe owners retain explicit guards.

512 original ARM dispatcher profiles compare complete200-byte actors,40-byte
scratch and ordered calls with zero NULL hits. Named image/reset/bind seams are
explicit; actual resource reuse/share/release/cold loads and live controllers are
tested separately. The three existing authority pins and clean Oracle/Smith
heads are unchanged; committed source review found no0x5A update to adopt.

The exact116 baseline reproduces old partial13836778143356707684 at5634/Map400/
gen13. Migration verifies it before rebuilding prefix8352684290243191836; altered
partials reject. The real guard10/11 commands both select animation2 at5634,
retaining image111/palette0, shared texture50 and native held phase. Active state,
name input at5929 and the next stop all replay complete registry/binding/clock
ownership. Drawing is read-only.117 accepts compatible97–116 saves.

The actual scene now reaches Aigis's naming prompt and its following dialogue.
Next retained boundary:6202/Map400/gen13, event8/block19/payload9742, opcode0x68,
bytes68040400023030. Actor4 receives two0x30 jumps. The existing destination guard
mentions moving/turning, but this observed queue contains no movement commands.
No story flags, status/party/inventory, encounters or RNG state are injected.
Queued jumps remain unfinished; no guard is silently acknowledged.

All130 Release CTest targets pass:15 initial passes and115 remaining checks in
parallel (464.49s for the remaining batch). No completed pass was repeated.
The canceled unfinished serial test16 is recorded and passed in the final batch.
All512 original ARM profiles match with zero NULL accesses.

All206 frozen artifacts from the eight109–116 manifests match unchanged.
The old query stop remains archived; its live regression now anchors the actual
gate conversation, while117 independently validates/replays the old0x5A partial.
Player files and sibling repositories are untouched. Exact commits, source,
fixture and capture hashes are in `reports/actor-appearance-fixtures.json`.
See `docs/FIELD_ACTOR_APPEARANCE.md` and `reports/actor-appearance-0.1.117.md`.

Recommended next batch for user selection: queued actor jumps and their command
completion/destination rules, then later field actor movement states. Damage
floors, type4 queries, other enemy targeting and functional menu screens remain
separate. This milestone is a local commit only; never push.

## Historical 0.1.116: walking Poison and persistent HP

Started clean at `f3f29c4e18f949755c91e0a4954c10fe329e2b59` (0.1.115).
The original completed-step Poison predicate and damage now use the live eight
party slots and persistent member images, behind the existing disease common.
Retail cadence4/divisor16, sound12, original HP clamp, signed arithmetic and
slot alias order are preserved. Poison leaves MP/status intact and cannot KO a
valid member. Idle/menu frames do not repeat a completed-step damage pass.
Damage floors retain their prior guard and order. PC paints satisfy the native
draw request; no extra flash is invented. A lifecycle witness records damage.

512 new original ARM predicate/damage profiles (1024 invocations, zero NULL hits)
match complete member images and sound counts, including64 retail cadence cases.
All60 unchanged Poison vectors from the pinned180-case hazard fixture also pass.
The model, fixture and oracle are unchanged at the clean current Oracle head;
only unrelated chip-animation/minimap documentation corrections intervene.
No upstream update adopted; Oracle/Smith and authority pins are unchanged.

The exact115 executable captured the old9147/Map1/gen13 stop. Failed state
14337237468567845894 validates before prefix3717699080344846890 is rebuilt.
A tampered partial rejects. The real next step completes at9148, Diana/member6
HP25→23 of38; MP/status/RNG stay intact. Thirty idle frames cause no damage.
Four normal back-and-forth steps produce the next pass at9202, leaving21 HP.
Both current saves replay; menu rendering shows23/38 HP and Poison. No status,
party, inventory, encounter or RNG injection is used.116 accepts97-115 saves.
Automatic capture now stores the completed damage tick; the old failed output
is frozen in115 artifacts rather than retained as an obsolete live expectation.

All128 Release CTest targets pass (552.05s), including automatic capture,
old checkpoints, repeated real Poison intervals and complete battle/field return.
All1024 new native calls and60 unchanged pinned Poison cases match.

All185 artifacts from the seven recent manifests remain unchanged:115 queries22,
114 spells38,113 equipment28,112 commands28,111 HUD30,110 capture23,109 menu16.
Exact commits/source/fixture hashes are in `reports/walking-poison-fixtures.json`
and `reports/upstream-review-0.1.116.json`. Player files and older expected bytes
are untouched. See `docs/WALKING_POISON.md` and `reports/walking-poison-0.1.116.md`.

Next already authorized: actor appearance/image/animation commands at Castle Lux,
starting0x5A, event3/block55/payload9053. Finish that separate verified milestone
right after this local commit. Damage floors, type4 queries, other enemy targeting
and functional field screens remain explicit future work. Never push.

## Historical 0.1.115: field event/actor/record query batch

Started clean at `ba53c704866606b3dd89e15f6b9d44b92f716cb9` (0.1.114).
The Castle Lux stop now reads event3's actual actor Y=22 and continues its
conversation. Target6 types0/1/2/3 now cover loaded event headers, live coordinates,
movement/wrap math, current/caller/root records and character image metadata.
Original activity/self-caller contracts remain. Root queries preserve the native
ten-record lookback, running-common aliases and dormant/completed slot0 records.
Copied banks query their own transaction; reads and rendering do not mutate owners.

1200 independent original ARM64 executions (300 per type, zero NULL hits or heap
mutations) match;89 cover actual native stack reads, including4 nonzero deep-root
lookbacks. Real scheduler tests cover running/caller/suspended/dormant/completed
roots, common aliases, waits/returns/release and bank copies. Existing512 activity
profiles remain unchanged. Only invalid-parameter logging is intercepted natively.
Collision type4 and missing unsafe pointer/resource owners keep explicit guards.

An exact114 library/probe independently captured the screenshot's packet at
5423/Map400/gen13, event3/block11/payload8700. This is a real separate New Game
with seed1397051970 (0x53455242), not the screenshot user's unavailable journal.
Default seed1397051969 reaches unrelated formation5/BSC4275 target mode6 on this
approach; that unsupported behavior was preserved. No state, inventory, status,
encounter flags or RNG are injected; the route uses ordinary walking/interaction.

The old failed tick validates state8284556021904492326, then reconstructs successful
prefix9607971858667836683. Altered partials reject. The gate conversation save at
5480 replays; the next retained stop at5634 is event3/block55/payload9053,
opcode0x5A, bytes5a0008000a096f0002. This asks actor10 for animation2 through the
appearance-parameter command. Retrying and saving/loading that stop retain it.
115 accepts compatible97-114 saves; old fixtures and player files are untouched.

All126 Release CTest targets pass (516.52s). All three final affected checks
pass (52.56s) after the diagnostic-count and still-unsupported collision-save
audit fixes. Full target relinking succeeds. The1200 native comparisons include
original diagnostic counts as well as return values.

All163 artifacts from the six recent manifests remain byte-identical:114 spells38,
113 equipment28,112 commands28,111 HUD30,110 capture23 and109 field-menu16.
FFOracle `3b798b8beb6b3d5b587182600a2aa6cb926a14e8` and FFSmith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` stay clean/unchanged/read-only.
No new upstream update was adopted. Frozen query models/fixtures match between
existing gameplay pin35d1207 and the current Oracle head; exact commits/blobs/SHA256
are in `reports/field-queries-source-pins.json` and the115 upstream review.
Gameplay, presentation and menu pins remain unchanged.

Next reasonable story batch: actor appearance/image/animation commands, starting
with the reached0x5A mask8 request and their real resource/animation lifecycle.
Walking Poison, collision queries, additional enemy targeting and functional
field-menu screens remain separate dependencies. One verified local milestone;
never push. See `docs/FIELD_EVENT_REFERENCES.md`, `reports/field-queries-0.1.115.md`
and `reports/commit-0.1.115.txt`.

## Historical 0.1.114: spell selection and complete early White Magic

Started clean at `ec4f0b351d55544e70b677a7a40ff78fef9d7580` (0.1.113).
The agreed early battle-command batch now includes Equipment, Change, Focus and
Diana's Cure, Libra and Poisona through real selection/targeting/casting/effects,
normal HP/status application, messages and complete parent-command return.
The spell menu shows original category glyphs, descriptions, MP cost/current MP
and native castability/seal rules. Integer-only nearest-neighbor scaling remains.

1280 independent original ARM executions (zero NULL hits) cover costs, category
lists, availability, hit/heal math and poison clearing. The unchanged pinned
menu fixture passes17 spell-start and20 spell-enable complete-BC comparisons.
Five real journals cover injured-Diana Cure (return8517), enemy Libra (8687),
Poisona (8519), all-party Cure (8522) and enemy-poisoned Poisona (8840).
MP25 becomes21/24/22; no status, spell knowledge, inventory or MP is injected.
Nested effects have actual shared controller/animation/image owners and release
with their parents. Libra outline drawing and spell-message atlas glyphs are
connected; desktop font/raster differences remain explicit presentation seams.

All124 CTest targets pass (507.45s), including existing battle results/EXP/field
return. All three final targeted native/menu/save checks pass (45.14s) after the
message-reload audit fix. Menu and active spell-effect saves replay, rendering is read-only, and the
old113 spell stop validates its exact failed partial before prefix rebuilding.
Partial9866144438831722742/prefix14458346686501124476 at8306/Map1/gen12 remain
archived. A tampered partial rejects; real cancellation returns at8310 with MP25.
114 accepts compatible97-113 saves; player files and earlier evidence are untouched.

All28 prior113,28 prior112,30 prior111,23 prior110 and16 prior109 artifact hashes
verify unchanged. FFOracle `3b798b8beb6b3d5b587182600a2aa6cb926a14e8` and FFSmith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` remain clean/unchanged. No newer
committed updates were available or adopted. Existing gameplay/presentation/menu
pins remain exact; all new source/fixture hashes and seams are recorded in
`reports/battle-spells-fixtures.json` and `reports/upstream-review-0.1.114.json`.

Later spell IDs/families, Reflect, Runic, scripted enemy spell/item actions and
additional field/status owners retain explicit boundaries. The Defend-heavy
legacy continuation can reach unrelated enemy ACTION at BSC4188; the successful
spell journals use normal party attacks. This is early White Magic support,
not a claim of all-magic or whole-game completion. See `docs/BATTLE_SPELLS.md`
and `reports/battle-spells-0.1.114.md` for the exact covered paths and evidence.

Next agreed batch: field event/actor/root queries, including the reported castle
gate stop. Walking Poison is a separate field-status dependency. Functional
field-menu screens follow in their own slices. Prefer one verified milestone
per local commit, preserve unsupported outputs, and never push.

## Historical 0.1.113: battle equipment swaps and return

Started clean at `d0ed7a3d040bc1fe3f1f1bec88faaf7e2c387e1a` (0.1.112).
Item -> Equipment now opens the two-hand screen, preserves native candidate
order/Remove placement and eligibility, applies ordered inventory exchanges,
refreshes member stats/actor hand parameters/abilities, and returns through Items
to battle. Back keeps completed swaps. Job-specific masks use the original job
class byte (boot16/runtime1c). The battle handler updates numeric/hand owners;
the existing attack/effect path consumes them without a sprite/palette reload.
Original partial failure behavior is preserved rather than replaced by rollback.

3560 independent original ARM64 invocations (zero NULL accesses) cover1000
predicate profiles,360 complete member/inventory swap images and100 battle list
prefixes plus independent availability passes. Widget construction is intercepted
after candidate construction; allocation, lookup/debug and desktop font/raster/
keyboard seams are recorded. Original reference fixture bytes remain unchanged.

The actual New Game test removes/re-equips Sol's sword20, moves it from right to
left, checks three active equipment save replays and completes the real left-hand
Attack at4600 (hand1/weapon20/mask2). No inventory is injected. Drawing is read-only.
The112 executable independently captured the old header stop at4497/Map300/gen9.
The failed checkpoint validates its full old failed tick before prefix rebuilding;
both failed/prefix saves open identical113 equipment screenshots at4505. A
checksum-valid altered partial fingerprint is rejected.113 accepts verified97-112
saves with compatible assets/layout; player files and archived evidence are untouched.

All120 CTest targets pass (404.78s); all six final affected checks pass (43.91s)
after the stricter command-specific completion witness and preserved isolated
submenu guard. The extra hand test distinguishes incoming hit reactions from
the actual submitted command. Full results/EXP/field-return regressions pass.
All28 prior112,30 prior111,23 prior110 and16 prior109 artifact hashes verify.
FFOracle `3b798b8beb6b3d5b587182600a2aa6cb926a14e8` and FFSmith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` remain clean/unchanged. No newer
committed updates since112 and no model update adopted. Gameplay
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`, presentation
`c0cc6681b255aace4c8695688b418df374d21897` and scoped Item/equipment
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` remain exact pins.

Next: spell/category selection through the actual party's magic action/return.
Other guards remain, including enemy scriptPC4188/opcode101/owner6, throw-item
resources, walking Poison and castle queries. One verified local milestone;
never push.

[Equipment scope](BATTLE_EQUIPMENT.md), [validation](../reports/battle-equipment-0.1.113.md),
[GitHub Desktop description](../reports/commit-0.1.113.txt).

## Historical 0.1.112: complete Change and Focus actions

Started clean at `548fca36cbd12a69b22d478649946be1f8480538` (0.1.111).
This is the first coherent slice of the agreed broader battle command batch.
Change now toggles rows, runs the original three-frame home movement and finishes
its parent command. Focus now runs its complete reached script, original red
palette/additive effect, effect wait, palette restoration and command cleanup.
Original scalar/flag families and effect dispatch are shared with the upcoming
command work. A consecutive flag/status-condition check also keeps the VM's local
snapshot coherent with the native actor word.

2551 independent original ARM64 executions (zero NULL accesses) cover 192 whole
Change images, 312 flags, 132 raw parameters, 32 animation packets, 42 effect
packets, 36 palette groups, six flag/status sequences, eight complete original
Focus programs, two GL blends and 800 bit-exact palette frame states. Full-program
profiles verify first use, stale-count reset, 150/175/200% strength and cap3.
Visual/ATB recording and wait-driver seams are explicit. Existing physical damage
amplification and Focus consumption are reused; the cap is not claimed as a
four-use live formation4 route.

Real New Game Change completes front/back/front at4534/4662. Actual formation4
Focus sets count1/power150 at8236, plays effect4/82 at8240, returns from its script
at8274 and finishes its parent at8279 with ATB0. Saves during movement and an
effect wait reconstruct the whole runtime. Rendering leaves gameplay unchanged.
The genuine desktop Focus failure and preceding checkpoint both continue to7368
with identical screenshots; Glaive is inactive and retains count1/power150/flag1.
An altered but checksum-valid old partial fingerprint is rejected. Original
captures, saves and preferences remain unchanged.112 accepts verified97–111 saves
with compatible assets/layout; old action4/opcode21 stops validate their complete
failed ticks before rebuilding the successful prefix.

All118 CTest targets have passing final results:117 distinct checks in the final
sweep and the interrupted random-battle replay rerun separately (330.43s).
Seven affected checks also pass (90.00s), including both repaired compatibility checks.
All30 prior111,23 prior110 and16 prior109 artifact hashes verify unchanged.
FFOracle `3b798b8beb6b3d5b587182600a2aa6cb926a14e8` and FFSmith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` stay clean/unchanged. No model updates
adopted; gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`, presentation
`c0cc6681b255aace4c8695688b418df374d21897` and scoped Item
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` remain pinned.

Next: battle equipment transaction/model ownership, then actual spell/category
selection through the corresponding magic action and return. Existing guards
remain, including the longer Focus/Defend route's separate enemy scriptPC4188/
opcode101/owner6 branch, throw-item effects, walking Poison and the castle query.
One verified local milestone; never push.

[Command dependency inventory](BATTLE_COMMAND_ACTIONS.md), [validation](../reports/command-actions-0.1.112.md), [GitHub Desktop description](../reports/commit-0.1.112.txt).

## Historical 0.1.111: live bottom battle panels

Started clean at05ce909f2b1012546cf023d167691641c8556e57 (0.1.110).
The user requested the bottom battle UI before continuing the broader command
batch. The battle view now draws actual party names, HP/maximum HP, MP,
turn/casting gauges and buff/status icons, plus living enemy groups/counts.
Selected-member styling and full-width target mode follow the original drawing
rules. Target mode adds ailments/status text and omits the ATB bar. Empty native
party slots stay empty. Item/skill information replaces the party panel. Battle
entry's final white layer now covers the panel as well as the arena; results
and existing final fades retain their ordering. The desktop font/window skin
remains a seam; integer nearest scaling stays unchanged.

480 native ARM64 panel profiles compare12161 ordered drawing commands,
including gauge widths/heights/colours, one-to-five party slots, selected names,
status expiry/language variants and living/special enemy grouping.32 additional
single-flag probes identify original ailment icons. Numeric formatting, resource
text, desktop raster/widgets and CalcEnemyGroup's unrelated CheckEnemyPosition
row writes are recorded seams. Drawing never advances timing, RNG or actors.
The real command/target/cancel/submit test checks four HUD projections and the
whole runtime fingerprint. All116 CTest targets pass, zero failures,465.62s;
four final HUD/live-control/fade/Windows-frontend checks also pass (5.84s).

The original Focus screenshot and matching automatic bundle are archived in
reports/user-stops-0.1.110. The whole failed save verifies at7168/Map1/gen13/
formation3/scriptPC144777/opcode21/owner3/selected3, state8610340018858618575,
assets12678790212838797241/layout3088041598417776957. The preceding checkpoint
plus its recorded neutral input reproduces the same stop and identical screenshot.
The opcode is an actor-animation selection dependency, still unsupported.
Focus is not fixed by this presentation milestone. No other boundary is bypassed.

Developer snapshots now accept the exact current desktop glyph fingerprint as
well as the fixed-width10 test layout; whole-save validation remains mandatory.
0.1.110 saves are accepted with unchanged runtime fingerprints. Original player
saves/preferences and capture files were not edited. Native icon resources are
cached only by the Windows display, separate from gameplay owners.

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc remain clean/unchanged. No updates
adopted; exact gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentationc0cc6681b255aace4c8695688b418df374d21897 and scoped Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b stay pinned. All23 previous110
and16 previous109 artifact hashes verify unchanged. No original fixture changed.
Next gameplay priority remains equipment, Change and spell selection as one
broader subsystem batch; include the preserved Focus dependency in its inventory.
One verified local milestone; never push.

[HUD scope](BATTLE_HUD.md), [validation](../reports/battle-hud-0.1.111.md),
[GitHub Desktop description](../reports/commit-0.1.111.txt).

## Historical 0.1.110: bounded automatic stop evidence and subsystem plan

Started clean ate6e939828e82ee4f073baf92407c39298b8ebc0c (0.1.109).
The user chose broader subsystem batches and bounded automatic capture first;
the next gameplay batch is battle equipment, Change and spell selection together.
Then cover field event/actor/root queries, including the reported castle gate.
This replaces the earlier narrow priority order. See [the batch plan](DEVELOPMENT_BATCHES.md).

Opening Preview now keeps three rolling checkpoints every900 game ticks and
five recent stop bundles beside the executable in reports/automatic-stops.
The last successful journal prefix and attempted input are separate from the
partial failed state. Retained runtime failures keep their exact boundary;
display/host errors and pending services do not become fake loadable failures.
The background writer uses immutable evidence, bounded queues/diagnostics,
atomic bundle markers, exclusive ownership and retention across restart.
Capture failures leave gameplay and player save slots unchanged. Actual loaded
RNG seeds now accompany manual saves as well as automatic evidence.

Both supplied0.1.109 PNGs and the separate existing equipment diagnostic are
archived with SHA-256 hashes. The castle screenshot is6501/Map400/event3/block11/
payload8700, requiring event-reference parameter3/type1/index2 in outer family6.
White Magic is8186/Map1 at the spell/category-list guard. The separate log is
7480/Map1/gen13 at equipment ownership. Their exact input journals are unavailable;
none is falsely labelled reproduced or fixed. Existing unsupported guards remain.

All115 CTest targets pass (zero failures,536.22s). A final focused capture rerun
also passes after diagnostic logging/frontend snapshot refinements. Tests replay
the genuine109 active-menu save unchanged, verify3/5 retention and restart,
refuse another writer/unmarked folders/assets, preserve custom seed42, and
reproduce the walking-Poison boundary from the preceding state plus failed Right
input, including RLE-prefix trimming and the same partial-state fingerprint.
Windows capture and both failed/prefix replay snapshots independently reach
9147/Map1/gen13 with the original Poison stop; both views were visually checked.

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc are clean/unchanged. No updates adopted;
gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentationc0cc6681b255aace4c8695688b418df374d21897 and scoped Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain pinned. All16 prior109 and19
prior108 artifact hashes verify unchanged. No sibling/user-save/preference writes.
PC capture makes no new ARM parity claim. Integer nearest scaling stays unchanged.
One verified local milestone; never push.

[Capture contract](AUTOMATIC_CAPTURE.md), [validation](../reports/automatic-capture-0.1.110.md),
[GitHub Desktop description](../reports/commit-0.1.110.txt).

## Historical 0.1.109: original field menu and Status

Started clean at7c35c0f026a79649b40df9420c83c1353feb3d3b (0.1.108).
Esc in an idle controllable field now follows the original seven-frame pause,
MenuInit0, MenuFunc opening/closing phases and field return. F10 keeps desktop
pause available; F5 local saves and F3 audio options remain available. The main
menu shows original labels, actual party records/sprites and wallet. Status
selects a real party slot, skips absent slots, cycles members and switches
between Stats and Abilities. Equipment, commands, innate/equipped ability spans,
EXP/TNL, vitals, attributes and equipment-mask icons read their actual owners.
Other functional game screens are visibly unavailable with an error notice/SE;
no equipment/job/formation changes are fabricated.

Separate menu image/animation owners do not replace field resources. Menu frames
suspend field actors/events. Native SetMemberEquipStatus refreshes derived state
on Status selection/member changes, including its original scratch-cache clears.
An explicit new journal kind preserves older ignored Backspace meaning. Saves
inside Status replay the complete menu state, cursor/page and paused field.
The complete archived108/9147 checkpoint verifies unchanged before independently
reconstructing its9115 input-ready prefix for the live menu test. Menu exit
resumes walking without changing RNG, money, inventory, EXP or ailments. The
existing walking-poison stop remains explicit.

New evidence:256 native MenuSelectFunc images for the Status flow,256 native
StatusFunc images and ordered refresh/sound calls,256 party scans,467 packed
layout projections,7168 member strings and256 equipment-icon profiles. Whole
menu/status images normalize only outer MenuFunc lifecycle fields; Android
widgets, final numeric formatting, equipment callback and desktop font/raster
services are recorded seams. Original system and party sprites are used;
integer-only nearest scaling stays unchanged.

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc are clean/unchanged. No model updates
adopted; gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentationc0cc6681b255aace4c8695688b418df374d21897 and scoped Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain pinned. All19 previous milestone
artifact hashes verify unchanged. No sibling, user saves or preferences modified.

Release build and all114 CTest targets pass, zero failures,1131.56s. The three
Windows menu/status views were visually inspected. One verified local milestone;
never push. The user chose main menu/Status first, with functional screens as
separate milestones. Their order remains1 -> 4 -> 3 -> 2. Battle equipment and
Change are the next previously requested battle-menu work; field Items/Magic/etc.
can be chosen as separate follow-ups. Walking poison is the next known field
stop; positive AP, learned messages, item drops, defeat/escape and other existing
battle/story boundaries remain explicit.

[Menu scope](FIELD_MENU.md), [validation](../reports/field-menu-0.1.109.md),
[GitHub Desktop description](../reports/commit-0.1.109.txt).

## Historical 0.1.108: EXP, results and ordinary field return

Started clean at6529df504d27715771f98007060cdef8643e235e (0.1.107).
The reported Diana stop worked on the user's retry, so its exact cause remains
unconfirmed. Continuous drawing independently reproduced107's effect variant
colour stop at8407. The renderer now reads the original36-byte variant records,
applies the original texture colour formulas and resets the environment per
layer. The actual weapon70 animation passes;1034 battle frames/22 variant frames
are drawn, with read-only checks on variants and Diana's motion.

Original AddExp/LevelUp and Win continuation now award12 EXP to Sol/Diana/Glaive,
produce the original result windows and key wait, fade, clean up battle owners,
write back actual HP/status and reload Map1. Player input returns at9115/Map1/
gen13/cell71,77/RNG930;32 more right-held ticks move to76,77 at9147. Member EXP is
109/12/109 (from97/0/97), levels unchanged. Wallet300→308; bag unchanged; AP0
because the real jobs are ineligible. HP53/25/61 and Diana's Poison1 persist.
A hidden retained actor's out-of-range sequence is stored/drawn as nothing,
matching SetAnimeID/Draw, instead of aborting the field rebuild.

New evidence:512 native EXP/LevelUp profiles,320 native Win continuations,
256 exact texture float projections and84 native result layouts. Refresh,
text/font and GPU service seams are explicitly recorded; no RNG or combat
outcome is prescribed. Old expected fixture bytes remain unchanged. Archived107's
whole9064 failed tick verifies before successful-prefix reconstruction; earlier
upgrades and returned-field checkpoint replay remain covered without duplicate
EXP/gil. Integer-only nearest-neighbor scaling stays unchanged.

Release build and all112 CTest targets pass, zero failures,1029.96s. The Windows
Diana/results/returned-field snapshots were visually inspected.

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc remain clean/unchanged. No updates
adopted. Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentationc0cc6681b255aace4c8695688b418df374d21897 and scoped Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b stay pinned; tests import only
build/map-transition-oracle-source. No sibling or user save/preferences modified.

This proves one ordinary random-battle cycle. Eligible positive AP, learned
ability messages, item-drop results, defeat/escape and other unsupported commands
keep explicit boundaries. Next in the user's1→4→3→2 order: original field main
menu, real party/status and navigation first; functional screens separately,
then battle equipment and Change. One verified local milestone; never push.

[Validation](../reports/battle-finish-0.1.108.md),
[GitHub Desktop description](../reports/commit-0.1.108.txt).

## Historical 0.1.107: original victory poses and reward preparation

Started clean at c638531ba22ba6987d6d656ce3a3f421aea10d00 (0.1.106).
Original BattleScaduleWin71585 case1 now starts animation14 with zero facing for
present, living, on-field party slots. It sums all five member reward modifiers
from living side0 records, grants actual gil through the existing wallet owner,
splits EXP among every surviving party slot with the native minimum1 rule, and
keeps AP only if a survivor passes IsMemberAddApEnable. Signed32 wrapping, signed
level/cap bytes and no-reward fade guards/stores match the original. The native
job eligibility helper reuses loaded job flags and learn thresholds; negative
job-image aliases retain ownership. EXP/AP member distribution and result/return
owners remain explicit; no premature member EXP, level-up or AP is granted.

512 native case1 profiles compare complete normalized BC images, both wallets,
6656 object projections,181 ordered animation writes and126 no-reward fades.
Another512 native AP eligibility cases verify return/purity. Original AddMoney,
IsMemberAddApEnable, SetAnimeID and MATH helpers all execute natively:zero stubs,
RNG prescriptions or NULL hits. Earlier fixtures/inventories remain unchanged.
An independent original call on the real job1/level0/cap3 record returns false:
job flags2 do not enable AP; its next threshold is0. No AP is invented for this party.

The actual Counter/Right/Up route stops at9064/Map1/gen12/cell71,77/RNG930:
`BattleScene retained BattleScaduleWin phase 2 requires EXP/AP distribution and result ownership: formation 4 from Map 1`.
All four enemies are KO/hidden and all three survivors run victory animation14.
Wallets300,0→308,0 exactly once. The36EXP pool becomes12 per survivor; the4AP
pool becomes0 because all three actual jobs are ineligible. Persistent member
records and bag remain unchanged before EXP/AP distribution. Sol53, Diana25 with
Poison1/timer1272 and Glaive61 keep their real HP/status.52 strips/1040 steps
retire;49 flash and76 active-strip rasters remain verified.

The unchanged106 core/driver archived its9063 failed tick before production edits.
Its complete old fingerprint verifies before independent successful-prefix
reconstruction; continuation grants8 gil and starts victory poses once. Earlier
99..105 upgrades, active strips, queued Poison, victory-wait and new post-gil saves
are covered. Current9064 replay includes the wallet transaction exactly once and
unsupported retries freeze. Tests/snapshots do not touch user saves/preferences.

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith02eb9f4 have no
new commits since the previous review. No model update adopted. Exact gameplay
35d120/presentationc0cc6681/Itemb17a6a6a pins stay fixed; siblings untouched.
Existing frozen tests still use build/map-transition-oracle-source.

Release build and all111 CTest targets pass, zero failures,303.97s. The exact-input
Windows9064 victory-pose snapshot was inspected; integer nearest-neighbor scaling
remains unchanged.

Next: original Win phase2 routing and AddExp/LevelUp/AP member distribution,
then actual result windows and ordinary field return. Carry real HP and Diana's
Poison through return. User order remains1→4→3→2:random combat; original field
main menu/party/status/navigation first; battle equipment; Change. Milestone1
remains unfinished. Never push.

[Validation](../reports/victory-rewards-0.1.107.md),
[commit description](../reports/commit-0.1.107.txt).

## Historical 0.1.106: original victory entry

Started clean at b0240fe95bb2d646d1a168c7a7cae01154350932 (0.1.105).
Original CheckBattleEnd66117 now counts the living sides, gives defeat precedence,
cancels the actual command menu and selects phase3/4 with the original result bits.
Victory hides all five party status displays, including absent slots, without
curing ailments. Both the ordinary Main and busy-script scheduler paths use it;
Main returns before poison/countdown/ATB work when the battle ends.

BattleScaduleWin71585 case0 reserves original BGM37 under its original guards,
returns surviving on-field actors to their real home coordinates and waits for
movement plus at least10 frames. Existing native movement and sound owners are
reused. Case1 stops before victory poses, reward modifiers, AddMoney, EXP/AP and
results. Defeat execution, escape, teleport and nonnull status-effect release
remain explicit. No rewards or field return are fabricated.

512 original end checks plus512 original victory entries compare1024 normalized
complete BC images, native end-check returns, object homes and609 ordered service
calls (408 list releases,53 BGM,148 MovePos). Original end/menu/status routines run
natively; service traces compose with the existing verified movement, sound and
list owners. Zero NULL hits or prescribed gameplay/RNG outcomes. Earlier fixture
bytes and conformance inventories remain unchanged.

The actual Counter/Right/Up route now stops at9063/Map1/gen12/cell71,77/RNG930:
`BattleScene retained BattleScaduleWin phase 1 requires victory-pose and reward ownership: formation 4 from Map 1`.
End-check runs once at9051 (next frame9052), victory entry at9052 (next9053),
then the real wait finishes. All four enemies remain KO/hidden. Sol53, Diana25
with Poison/timer1272 and Glaive61 keep their actual battle HP/status. Totals
36EXP/8gil/4AP/zero drops stay battle-local; persistent members/money/bag unchanged.
The fanfare reservation uses the existing Original/Chiptune background loader;
read-only probes keep playback unknown.52 strips/1040 steps retire,49 flash and
76 active-strip rasters remain verified.

The unchanged105 core/driver archived its complete9051 failed tick before edits.
Loading verifies that exact old fingerprint, then independently rebuilds the
successful prefix and executes the win transition once. Earlier99..104 upgrades,
active strips, queued Poison, victory-wait saves and the current9063 stop replay;
unsupported retries freeze. Tests and snapshots leave user saves/preferences alone.

Reviewed FFOracle7c0f4c88a2f693fffcf9d90099102663724820bb:independent event/
entrance evidence and optional original-JVM checks for Chapter5 map2001. A later
committed3b798b8 map2000 evidence-only review was also inspected. No battle
correction or model update adopted. Future opportunity is cross-platform map/
asset identity review. Gameplay35d120/presentationc0cc6681/Itemb17a6a6a pins stay
fixed; FFSmith02eb9f4 unchanged and siblings untouched.

Release build and all110 CTest targets pass, zero failures,308.19s. The exact-input
Windows9063 preview was inspected; integer-only nearest-neighbor scaling remains.

Next: original Win case1 victory pose and reward preparation, then real EXP/AP/
level-up/result windows and ordinary field return. Preserve Diana's Poison and
actual HP. User order remains1→4→3→2:random combat; original main field menu,
party/status/navigation first; battle equipment; Change. Milestone1 is unfinished.
Never push.

[Validation](../reports/victory-entry-0.1.106.md),
[commit description](../reports/commit-0.1.106.txt).

## Historical 0.1.105: original poison/venom application and interval

Started clean at1d7ce204263588a87d077294dee04bb2ee9f5a48 (0.1.104).
AddStatus86259 masks0..3 now preserve native Poison/Venom replacement and
CalcMyTimer restart. Other additions stop before mutation. The existing inert/
Float interval now includes original poison countdown, wrapped boosted-VIT damage,
cover-aware target rebuilding and script-aware native damage request. The scheduler
returns before its tick/queues/ATB on expiry; HP is applied by existing damage and
reflection owners. Other magic/ailment/periodic/palette boundaries remain explicit.

512 original applications plus256 twelve-frame intervals compare3584 complete BC
images/returns,1320 queued damage frames,zero services/RNG prescribed,zero NULL
hits. Existing original fixture bytes/inventories stay unchanged. The old missing-
ailment regression now uses still-unimplemented petrification rather than Poison.

The real Counter/Right/Up route defeats and removes all four enemies and stops
at9051/Map1/gen12/cell71,77/RNG930:
`BattleScene retained CheckBattleEnd retained before EndBattleMenu victory/defeat ownership: formation 4 from Map 1`.
One live poison tick occurs at8863 (preview damage2 at8871). Diana is HP25 with
Poison at the stop; Sol53 and Glaive61 survive.52 strips/1040 steps all retire;
49 flash and76 active-strip rasters verify. Totals36EXP/8gil/4AP/zero drops remain
battle-local; persistent members, money and bag stay unchanged before victory.

Next: original CheckBattleEnd66117, EndBattleMenu and ordinary BattleScaduleWin
71585, then rewards and field return. Do not fake victory, award early, skip
resource owners or cure Diana. Carry actual HP/status through the original return.
Archive the unchanged105 core/9051 stop before edits and verify its whole failed
tick before rebuilding the successful prefix. Milestone1 is still unfinished.

Archived104/8523 verifies its old full partial-HP tick, rebuilds HP31 prefix and
applies HP31→27 plus Poison once. Earlier99..103 upgrades, active-strip and queued-
poison saves, current stop replay and frozen retry all verify. No user files touched.

Reviewed FFOracle0.31.0/29a752bedeaeecaeb7db335ff358e43dd1dbd1a5:Help/menu-touch
contracts749 vectors, genealogy GUI, all battle backgrounds. Future Help/UI audit:
17-line terminator page count, invisible Android page index and signed16 layout x.
Its Map301 FFSeraph stop is historical, not the current route. No battle/field
source correction or newer model adopted. Gameplay35d120/presentationc0cc6681/Item
b17a6a6a pins stay fixed. FFSmith02eb9f4 unchanged; siblings untouched.

Release build and all109 CTest targets pass, zero failures,285.70s. Canonical
Windows poison-damage and9051 stop images inspected; integer nearest-neighbor
scaling remains. User order stays1→4→3→2:random combat; original field main
menu/status/navigation first; battle equipment; Change. Never push.

[Validation](../reports/poison-0.1.105.md),
[commit description](../reports/commit-0.1.105.txt).

## Historical 0.1.104: original enemy target fallback

Started clean at a441b59a39522e7a0685d86f0a898461e97631ca (0.1.103).
Original mode4 SetAtkTargetBuf now replaces an invalid/null/defeated selected enemy
for a party attacker using CreateTargetIDList's screen ordering. Real model boxes
and actor base positions produce signed packed keys; native ascending sort keys
and reversed IDs match512 original ARM cases.1024 original calls,zero NULL hits,
no game-service results or RNG prescribed. Libc memcpy copies exact source bytes.
Whole normalized BC images also match; prior expected fixtures/inventories stay.

The actual Counter route now reaches8523/Map1/gen12/cell71,77/RNG593:
`BattleScene retained ReflectionDamage requires AddStatus: formation 4 from Map 1`.
Next is original AddStatus86259 and its actual status/model/action owners. Do not
skip status application. Damage reflection may already have committed HP before
this retained stop: archive the unchanged104 core/checkpoint before edits, verify
the old whole failed tick, then rebuild its successful prefix before continuation.
Two enemies are KO/hidden and two remain:26 strips created/released,520 particle
steps,38 active-particle and28 flash rasters. Battle-local18EXP/4gil/2AP/zero drops;
persistent members/money/bag unchanged. Preview shows Poisoned! and Diana damage4.
Ordinary victory/rewards/field return remain pending. Milestone1 is unfinished.

The old103/8287 stop is archived with its unchanged core; exact failed-tick
verification and prefix reconstruction resume real fallback once. Earlier99..102
upgrades, active-strip save state/pixels and current-stop retry/replay remain
checked. No tests/snapshots touch user saves/preferences. Non-party-attacker or
empty-order random fallback, missing model owners and other target modes remain
explicit. The helper returns sort projections, not an entire GameClass image.

FFOracle committed HEADb4c5adf946997bf32a7e90d35c25533a8e75ae31 adds FFM7
chip blocks/capk and chara draw projections; battle/field/fixtures unchanged.
Untracked GUI file names were seen but no dirty contents read. FFSmith committed
HEAD02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc adds chip/cell rules, draw order,
chara drawing and model look/animation improvements. Future rendering/model audit
opportunities only; no update adopted. Gameplay35d120/presentationc0cc6681/Item
b17a6a6a pins stay fixed, siblings untouched. Exact review is in the new report.

Release build and all108 CTest targets pass, zero failures,324.08s. The inspected exact-input Windows preview reproduces8523/AddStatus; the continuous-confirm variant reaches the same packet at8521. Integer-only nearest-neighbor scaling is unchanged.
Continue user order1→4→3→2: random combat; field main menu/status/navigation
first; battle equipment; Change. Never push or ask to choose this order again.

[Validation](../reports/target-fallback-0.1.104.md),
[commit description](../reports/commit-0.1.104.txt).

## Historical 0.1.103: original enemy disappearance

Original action24 now fades static enemies over20 ticks through moving image
strips. Real logical image sizes, model home positions, fractional UVs, ordered
pool exhaustion/retirement, palette clocks, death/flee sound13/11, secondary sound
stop and action reset are preserved. The animated branch sets sequence9. Unknown
particle/palette/death owners retain boundaries. Integer-only nearest-neighbor
scaling remains. No persistent victory rewards are granted.

40 original ARM profiles verify920 palette/manager states,2852 complete particle
hashes/native draw calls and124 initial images;4928 original calls,zero NULL hits.
The fixture SHA256 is581b0f469564196c711ccfb42904d99757ab97c16aa837f91861eb1ea8de8f47.
Existing expected fixtures and registered inventories are unchanged.

The full Counter route now reaches8287/Map1/gen12/cell71,77/RNG522:
`BattleScene retained SetAtkTargetBuf requires original enemy fallback selection: formation 4 from Map 1`.
One KO model is hidden, its strips have retired and its action clears; three
enemies remain. Totals are battle-local9EXP/2gil/1AP/zero drops. Next is original
SetAtkTargetBuf81740 fallback selection after a target dies, then ordinary end
checks/victory/rewards/field return. Random combat is unfinished. Screenshot5800/
formation2 identifies the same action24 boundary; the exact live route here is4.

The unchanged0.1.102 core archived its failed8259 tick before production edits.
Whole failed-tick verification precedes successful-prefix rebuild and continuation
once; the exact action24/step0 guard covers formation numbers, including2.
Archived99/100/101 upgrades still pass. An active-particle checkpoint replays raw
images, allocation order and pixels; current fallback-stop/retry also verify.
Tests/snapshots do not touch user saves or audio preferences.

FFOracle was clean at41d53be43a621727387c2b59d94ee2127ae21ee7. Six new
commits add tileset genealogy/context review useful for future map reconstruction;
no battle/field/fixture runtime changes since34bdd251, no disappearance fix and
no update adopted. Only exact committed documentation blobs were read. Gameplay
35d120/presentationc0cc6681/Itemb17a6a6a pins stay fixed. FFSmith remains clean at
859a2b0d7e998a31f59af43c4f84b8cd122a1be4; both siblings are untouched.

Release build and all107 CTest targets pass, zero failures,297.90s. Three actual preview frames were inspected; the final-release mid-disappearance PNG is byte-identical after the storage correction.
User order remains1→4→3→2: random encounters; original field main menu, real
party/status/navigation first; battle equipment; Change. Never push. Continue1
before moving on; no new target selection is needed.

[Validation](../reports/disappearance-0.1.103.md),
[commit description](../reports/commit-0.1.103.txt).

## Historical 0.1.102: original enemy death/drop cleanup

The first random enemy now passes through its original death-script gate, drop
collection, death-action selection, KO/status cleanup, command queues and ATB
reset. The real enemy count falls4→3. Battle-local EXP/gil/AP/drop totals use
actual records and the shared RNG; persistent money, inventory and member
rewards wait for victory. At8259/Map1/gen12/RNG473 the next boundary is
`ChrActionExec action 24 step 0 requires its native handler` (formation4).
This is the original disappearance palette/particle action, still required.

58 unchanged original death/guard/queue/drop fixture projections pass. Two
other vectors reach unimplemented automatic status types and retain explicit
boundaries; neither expected output is edited. Exact committed35d120 source and
full unchanged fixture transport are frozen independently. The archived0.1.101
failed death tick verifies before its successful prefix resumes. Release/all106
CTest targets pass, zero failures,237.83s. The first milestone remains active; field main menu/status, battle
equipment and Change follow in the user's order1→4→3→2.

[Scope](RANDOM_ENCOUNTERS.md), [validation](../reports/random-death-0.1.102.md),
[commit description](../reports/commit-0.1.102.txt).

## Historical 0.1.101: random-enemy attack continuation

Static enemies now run the exact original six-tick attack flash and restore
status colours through their live texture owners. A narrow PC raster path draws
the verified flash, preserving alpha/command tint and integer-only scaling.
Float's existing native routine is connected to damage completion. The real
three-party/four-enemy encounter reaches command selection and then8258/Map1/
gen12/RNG472, retaining DeadBtlCharacter before death/drop ownership. Normal
victory, rewards and field return remain unfinished; milestone1 is still active.

32 original ARM palette profiles/256 exact timing/color projections verify the
fixed event. The original0.1.100 failed-tick save is archived and verified before
its successful prefix resumes the flash. The0.1.99 upgrade and current death-stop
checkpoint replay also pass. Prior expected fixtures and registered inventories
stay unchanged; no new upstream model intake. Release/all105 CTest targets pass, zero failures,203.41s.

[Scope](RANDOM_ENCOUNTERS.md), [validation](../reports/random-attacks-0.1.101.md),
[commit description](../reports/commit-0.1.101.txt).

## Historical 0.1.100: random encounters enter their actual battle

The reported target18 stop now reads the map's real encounter records. The
original common262/263 script selects formation4 through actual walking and RNG,
re-enters a fresh battle lifecycle, and initializes the three party members in
slots0,1,3 plus four monsters. Exact original ICP header metadata recovers607
converted static-monster sprite sizes without changing assets. Float and BSC
random draws use their real owners. At8149/Map1/gen12/RNG410 the first enemy attack
retains its missing static attack-palette service; normal victory/rewards are
still pending. The user's first milestone is still in progress.

512 original encounter queries,512 original loaded-chip/position/packing groups,
512 original Float calls and200 unchanged map-info projections verify the scoped
leaves. An archived0.1.99 query-stop checkpoint verifies and resumes its complete
old state. Existing expected fixtures and registered native/field inventories
remain unchanged. Release/all104 CTest targets pass, zero failures,210.61s.

[Scope](RANDOM_ENCOUNTERS.md),
[validation](../reports/random-encounter-handoff-0.1.100.md),
[commit description](../reports/commit-0.1.100.txt).

## Historical 0.1.99: Item, field RNG and framed windows

The real Item entry now opens its bag list and original target/cancel protocol.
Names, descriptions, quantities and play-kind records use their actual owners.
Common262/block34/payload3920 now runs the original random-reference arithmetic
through the live RNG. Counter walking continues to8034/Map1/gen12/cell65,84 with
four query executions and no unsupported stop. Earlier battle state stays fixed.

A shared opaque blue frame, selection cursor and scroll indication replaces
placeholder battle/message panels. The complete640x384 image including windows
and text scales at integer multiples; actual1x/2x Item pixels have zero differences
across2,949,120 RGB channels. This is a PC skin, not original Android widget parity.

All102 CTest targets pass, zero failures,192.76s. Verified0.1.97 and0.1.98 saves
load. Separate source evidence covers512 random leaf/wrapper pairs and35 scoped
Item vectors from pinned FFOracle0.22.1/b17a6a6. Original expected outputs and all
registered inventories stay unchanged; no whole-family promotion. Item effects,
equipment and Change's action4 remain explicit unfinished paths.

[Scope](BATTLE_ITEM_MENU.md), [validation](../reports/item-ui-0.1.99.md),
[pins](../reports/item-ui-fixtures.json), [commit description](../reports/commit-0.1.99.txt).

## Historical 0.1.98: player walking

The actual Map1 player now walks through the original keyboard, common-event,
collision, motor and camera contracts. Both7866/8226 handoffs are preserved;
four Right steps complete at7892/8252, cell70,84, consuming four real field RNG
draws. Existing battle/members/party ownership stays fixed. Counter reverse
walking reaches common262/block34/payload3920, reference target15, retained
exactly. Real hazard damage and other unsupported services remain explicit.

512 separate original ARM world-collision executions have zero stubs, NULL
accesses or heap mutations. Native ownership and both live routes pass. Twelve
checkpoint round trips include mid-step saves; exact 0.1.97 legacy fixtures cover
both full routes and the real Windows opening load. Original fixture outputs,
authority pins and registered conformance inventories remain unchanged. This
is live integration evidence, not a whole-family promotion.

[Scope](PLAYER_WALKING.md), [validation](../reports/player-walking-0.1.98.md),
[pins](../reports/player-walking-fixtures.json).

Updated 2026-10-20. Implementation0.1.99, starting from
`5dc47c82d9c951bad07e7efc7536b61fb6d7e4de`.
Release/all101 CTest targets pass, zero failures,201.02 seconds.552 immutable
input/frozen-source references verify; the walking capture was inspected.


## Historical title and local saves (0.1.97)

Interactive launch now presents New Game, Load Game, Options and Quit, with
keyboard/mouse controls. Esc opens pause/Resume/Save/Load/Options/Title/Quit;
F5 opens three save slots. Explicit overwrite, progress/cancellation and failed
load protection are implemented. Audio preferences remain saved separately.
Title/menu idle never advances gameplay. Return to title retains Resume.

PC checkpoints reconstruct the real runtime from its seed and input journal,
then verify state and exact boundaries before publication. They require the same
version 0.1.97, assets and glyph widths. Android save import/migration remain
future work. Loading restarts the current music track, without old effects.

All 100 CTest targets pass (168.86 seconds); final frontend rerun passes4.08s.
Ten actual story disk round trips preserve both7866/8226 Map1 boundaries, battle,
RNG, members, names, Help and continued loaded play. Win32 keyboard/mouse checks
pass. Real native Map1 raster equals0.1.96 (737,280 RGB channels, zero differences).
529 prior immutable input/frozen-source checks remain unchanged. No expected
output edits, authority updates or conformance promotions. Recommend walking,
world-map HUD/minimap or save migration next; wait for the user's choice.

[Title/save scope](TITLE_SCREEN.md), [validation](../reports/title-screen-0.1.97.md),
[pins](../reports/title-screen-fixtures.json),
[GitHub Desktop description](../reports/commit-0.1.97.txt).

## Historical 0.1.96 desktop presentation

Opening, walking/NPC and battle previews center the native640×384 game image
at whole-number 1×/2×/3× scales with nearest-neighbor filtering and borders.
Game overlays share that integer transform; desktop controls retain their layout.
Minimum sizing fits1×. Per-Monitor V2 awareness prevents Windows bitmap scaling,
and DPI changes recompute the viewport. Explicit snapshot dimensions allow the
same resize path to be verified without changing gameplay.

All98 CTest targets pass (**159.64 seconds**).35 Windows checks verify buffering, DPI awareness and
every GDI+ output pixel at eight sizes. Real1×/2× Map1 captures match every exact
pixel block (2,949,120 channel comparisons, zero differences) and stop reports.
Both soundtrack regressions and all previous fixture/audio/source pins survive.
No original zoom/raster changes, authority changes or conformance promotions.

[Scaling policy](INTEGER_SCALING.md), [validation](../reports/integer-scaling-0.1.96.md),
[pins](../reports/integer-scaling-fixtures.json),
[GitHub Desktop description](../reports/commit-0.1.96.txt).

## Retained story checkpoint (0.1.95)

Actual event-state queries now preserve the original appearance/stack/motion/
trigger ordering and results0..4. Queries exclude the executing popped record
while retaining callers/other roots. Bank transactions read their own flags.
512 new original ARM leaf/wrapper pairs and native ownership/scheduler tests
pass; no mixed evref family is promoted.

Both routes execute the exact old actor-query packet at7865/8225 and finish the
five-event scan. At **7866 Counter / 8226 established**, Map1/generation12 is
ready for player input, with zero event roots, mode0x20000, fade0 and view1.
A normal Right press reaches **`Live player input movement is not integrated`**.
This is the existing field-input gap; no unsupported script packet remains at
that handoff. Player125/cell66,84, party [0,6,-1,7,-1,-1,-1,-1], Sol HP71/MP21,
battle result/RNG 0x100/230 or 0x200/144 and previous checkpoints remain intact.

Release/all **98 CTest targets pass**, zero failures, **167.38 seconds**. Both routes with both
soundtracks match silent gameplay every tick. Audio contracts and all261 audio
hashes remain unchanged. Gameplay0.13.0/presentation0.19.0 pins, original fixture
outputs and registered totals stay fixed: native2635/0/1402, field1033/0/3172
across18 transports, 350 separate effects, presentation200/0/400 and all150
whole actions pending. No newer FFOracle intake; FFOracle/FFSmith untouched.

Recommend player walking next through existing control/collision/motor/camera
contracts. World-map presentation/minimap or menus/configuration are alternatives.
Let the user choose first; one verified local commit per milestone, never push.

[Query scope](FIELD_EVENT_STATE.md), [validation](../reports/event-active-0.1.95.md),
[pins](../reports/event-active-fixtures.json),
[GitHub Desktop description](../reports/commit-0.1.95.txt).

## Historical 0.1.94: scene-effect continuation

The live scene-effect query now reads actual message, sentence, fade, shake and
camera owners. Original GetSceneEffectActive/IsSentenceActive/Etc wrapper behavior
matches 512 separate original ARM cases and one unchanged prescribed subref
record; the mixed family remains pending. Other Etc queries retain boundaries.

Both routes preserve the previous scene-query checkpoint at7852/8212, including
the equipment loop and black fade. Thirteen real frames later the fade clears,
the existing view tail commits view1 and minimap110 loads. The Map1 raster is now
visible. The next retained event1 actor-state query is **7865 Counter / 8225
established**, Map1/generation12/common267/block49/payload8117/opcode0x3d:
`3d01020600010000000000040609000000020000000000010034`.
Exact reason: `Field event reference requires owned actor/root state: target=1 type=0 index=4 at event 267 block 49 offset 8117`.
Party [0,6,-1,7,-1,-1,-1,-1], Sol HP71/MP21, battle result/RNG 0x100/230 or
0x200/144, player125/cell66,84 and all earlier lifecycle evidence remain.
Retry preserves the exact stop and all persistent owners.

Release/all **97 CTest targets pass**, zero failures, **150.37 seconds**. Four audio comparisons
(two routes × two soundtracks) match silent gameplay every tick. Background
loading, saved preferences, decoder/fade expectations and all261 audio hashes
are unchanged. Authority pins, original expected outputs and registered totals
remain unchanged: native2635/0/1402, field1033/0/3172 across18 transports,
350 separate effects, presentation200/0/400 and all150 whole actions pending.
No newer FFOracle intake; FFOracle/FFSmith untouched.

Recommend the reached event1/type0/index4 actor-state owner next. Presentation/
input or streaming/configuration are alternatives. Let the user choose before
implementation; one verified local milestone commit, never push.

[Query scope](FIELD_SCENE_EFFECT.md), [validation](../reports/scene-effect-0.1.94.md),
[pins](../reports/scene-effect-fixtures.json),
[GitHub Desktop description](../reports/commit-0.1.94.txt).

## Historical 0.1.93: corridor and audio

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

## Historical assembled milestone ledger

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
