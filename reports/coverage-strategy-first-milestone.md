# Coverage-driven development: first review milestone — 2026-10-30

## 1. Current Seraph state

FFSeraph HEAD: `136285d6b87239b1cb78cb08eed0616bee9773d7`, version **0.1.150**.
The tree was clean at intake. No runtime, build configuration, expected output,
admission predicate or version is changed by this review. The work stops at the
requested census, authority audit and one implementation recommendation.

The latest checkpoint already includes ordinary Dragoon Jump commands 22/23,
the Memorandom memory correction and Castle Lux's native map-name banner.
The historical 0.1.147 / Boost Jump description is no longer the live baseline.

Existing Castle Lux journal replays to **frame 13424, map 600, generation 20**,
with no retained boundary, in a walking action. Its exact frame cannot open the
field menu because movement is in progress; this is not a new unsupported stop.
Nine map IDs are observed: 0, 1, 100, 101, 200, 300, 301, 400, 600 (0 includes
initialization). Four formations occur: 1, 2, 5, 150. Observed active command
fields contain 0/1; only ordinary Attack can be attributed from this metric.
No magic action is observed in this journal. It contains tick and equipment-auto
menu inputs, not the separate mastered-job/all-spells laboratory setup.

Historical admitted learned corpus remains **67 / 211**, with **144 bounded
IDs** and **111 actual menu entries** for the established survey loadout.
Do not equate admitted IDs, menu presence, individual probe calls and full
subsystem completion. Fully completed capability-family count is **not certified
by this entry census**; historical deep family proofs remain the evidence for
their named slices. Field Items/Magic/Equipment, equipment auto, progression,
rewards, help and PC replay saves have existing native integration; this story
journal does not exercise all their branches. Job/Ability/Formation menus and
original Android save interchange remain distinct integration work.

## 2. Oracle authority audit

FFOracle committed HEAD: `f2b061fcabb7b15fe212040406983e415ed1e5f7`, **0.32.0**.
Its dirty working tree advertises 0.33.0 and includes newer text/graphics work;
none is imported. FFSmith also remains read-only.

Current pins remain gameplay `35d1207` / 0.13.0, presentation `c0cc668` / 0.19.0,
menu `b17a6a6` / 0.22.1, plus the scoped HEAD Memorandom correction and map-name
source intake. No global pin update is justified or performed.

The [29-subsystem audit](oracle-adoption-audit.md) and its
[83 exact model/spec/vector pins](oracle-adoption-audit.json) distinguish:

- **ADOPT NOW:** generic action/BSC/ATTACK/status/Fusion/song/dance/automatic
  action gaps, remaining end/reaction paths, remembered-target/menu owners,
  Job/Ability/Formation menus, and separately scoped field chip/order/filter work.
- **ALREADY EQUIVALENT:** the named implemented ordinary scheduler/start,
  equipment/field-use/help/handoff/progression slices, not entire subsystems.
- **REVIEW ONLY:** broad map/chara/view/backdrop/object rendering, newer party
  models and original save interchange; these require separate integration.
- **BLOCKED:** no confirmed original-behavior blocker for the proposed target batch.

Most core battle models are unchanged since the frozen gameplay commit.
The main adoption task is consuming already-confirmed contracts, not finding a
newer battle implementation. Newer committed presentation includes 0.23 chip
semantics, 0.25 playback/models, 0.26 order, 0.27 GL, 0.28 map draw, 0.29 chara
draw and 0.32 view/backdrop/screen/object draw. The 0x96 correction is a **22-byte
SetScreenFilter**, not the historical 11-byte AnimConfig approximation.

AI vectors record presentation hooks and idle returns; they do not certify
live-resource effects or GPU output. The BSC model's unmodelled running BG-effect
stop is a review seam, not automatically an unknown original rule.

## 3. Corpus census

Extended the existing sweep/command47 approach, using the same immutable
container/opcode/disassembly authority and unchanged native Release library.
No duplicate retail decoder or game-data dump was introduced.

| Surface | Coverage / result |
|---|---|
| All magic-table records | 512: 378 explicit unsupported entries, 133 entered family services, 1 leaf returned |
| Learned subset | 211: historical admission remains 67; all 144 guards reproduce before payment/RNG |
| Commands | All 50 receive isolated dispatch probes; 21 also map to bank-1 script-entry probes |
| BSC | Both banks: 645 bank0 + 195 bank1 = 840 distinct records; 2,050 slots retain alias identity |
| Static reachable instructions | All 23,768 decoded; unsupported opcode and dependency sets retained per record |
| Native contexts | 4,580 isolated magic/item/command/script contexts, including available hooks and formation monitors |
| Observed script unsupported entries | 938 contexts in 367 distinct scripts |
| Other script outcomes | 837 context returns, 1,079 scene dependencies, 24 scheduler continuations, 839 absent effective hooks |

The last row is **not a pass total**. Confuse can remap a main entry to an absent
hook. Scene calls deliberately stop rather than pretending a renderer completed;
scheduler yields deliberately stop rather than clearing waits artificially.
Three deterministic HP/status profiles do not exhaust the branch space.
Command probes isolate dispatch, not menu selection/Fusion/payment/return.
Unlearned magic includes enemy/item/command/reserved records, so the 134 entries
that reach a service/return do not become 134 admitted player spells.

Every record and earliest observed boundary is in
[battle-capability-census.json](battle-capability-census.json), with a
[human-readable census](battle-capability-census.md). Static downstream
dependencies and actual observed first boundaries are separate fields.
The existing 211-spell sweep remains intact and passes independently.

## 4. Failure taxonomy

| Learned-record dependency behind the common family guard | IDs |
|---|---:|
| Scripted action ownership | 90 |
| Sustained songs/dances, direct records | 15 |
| Direct resolution integration | 12 |
| Status application integration | 11 |
| Elemental resistance | 8 |
| Weapon elemental enchantment | 8 |

Scripted records are further tagged by target selection, saved lists, nested
commands, ATTACK suboperations, unimplemented VM services, palette/fade/order,
and roster/model transforms. These overlapping dependencies must not be summed.

Actual first unsupported BSC boundaries: target selection **521**, missing
opcode/service **258**, actor/external parameter **123**, status/battle condition
**28**, actor flags **6**, ATTACK suboperation **2**. ATTACK's small observed
first-boundary count is masking by earlier target/presentation stops, not proof
that ATTACK is nearly complete. Static ATTACK use spans **214 scripts**.

All demonstrated native gaps are `IMPLEMENTATION GAP`. Unmeasured continuations
and synthetic-context limitations are explicitly labelled, not `NEEDS_RE`.

## 5. Highest-value next capability

Recommend **one generic BSC target-selection and saved-target owner batch**.
The [ranked review](battle-capability-priorities.md) compares seven capability
families; its [machine-readable companion](battle-capability-priorities.json)
contains record IDs, components, authority and regression specimens.

Target selection is the first failure in **266 distinct scripts**: **125 bank0
enemy/formation scripts and 141 bank1 scripts**. It affects **136 linked magic
records**, including **72 currently unsupported learned IDs**. This outranks
smaller easy category admissions because ordinary AI, counters and death hooks
reuse the same owner. No particular boss unlock count is established.

Consume `bsc_exec.py` target dispatch, `auto.py` / `physical.py` target rules,
pure VM and AI/target vectors directly. Implement the original abstraction:
preset/self/last-attacker/previous/copied targets, ordering/filtering, original
RNG and selected-versus-owner state, with the existing nine saved target lists.

Expected components: `battle_action_request`, `battle_script_runtime`,
`battle_script_revival` target helpers and the `field_story` service binding;
`battle_script` only where the target-list callback contract needs it.
Existing script-specific damage/command/presentation boundaries stay explicit.

Required proof: target-mode and invalid/empty/KO/Stone/off-field matrices;
both sides and self exclusion; weighted/decoy RNG; saved-list limits; nested
action target preservation; exact payment; deterministic save/replay; result
and field return. Use Precise Shot / Burning Slash as new composition specimens,
and retain Mega Raise, ordinary Jump, Boost Jump and opening enemy48 as regressions.
One deep family proof plus the full corpus rerun replaces bespoke sibling packages.

## 6. Expected unlock

The evidenced near-term gain is removal of **266 observed target frontiers**.
The 72 dependent learned records are candidates, not promised admissions.
The magic entry guard and later ATTACK/child/action/presentation gaps still
exist. **Guaranteed full new admissions from TARGET alone: zero.** This is a
foundational runtime milestone, not permission to broaden family predicates.

After implementation, rerun every surface, compare first boundaries, complete
downstream conformance for any newly passing siblings, and admit all those
siblings together. Do not manufacture a 67-to-N admission forecast before that
evidence. Current review admits **zero** new records.

## 7. Genuine RE blockers

**None demonstrated for the recommended batch.** Existing unresolved upstream
names/system-save header residue and command47's unestablished normal entry
point are nonblocking. No Opus request is needed to implement known target rules.
Any later contradiction should carry exact original/Oracle/Seraph state evidence;
a missing native handler by itself is not an RE request.

## 8. Integration outlook and validation

Do one bounded targeting milestone, then **return immediately to Castle Lux
story exploration**. The present journal ends during controllable walking, not
at a newly diagnosed story blocker. Record the next actual field/menu/save seam
before choosing another battle batch. Broad renderer adoption stays separate.

Validation: native census rebuild, independent identical census rerun,
five existing focused CTests including the full original battle sweep, exact
live-journal replay, source immutability checks and preservation verification.
The earlier **255/255 Release** result belongs to 0.1.150; this review does not
claim a new full-suite run or any new original ARM executions.

All **2,936 preserved file hashes**, **43 manifests** and **four real player
saves** verify. FFOracle/FFSmith HEADs, dirty diffs and untracked-file hashes
match before/after; original native library remains unchanged. Only metadata,
new tooling and review/handoff documents are added. No retail bytecode/data is
committed, and nothing is pushed.
