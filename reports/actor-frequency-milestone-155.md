# Actor movement frequency and playable Lux — 0.1.155

Date:2026-11-05. Baseline Seraph HEAD:
`579a011407f40850a1a778442d29f40b02146d1d` (0.1.154).
Scoped Oracle authority:`10d02645de06db1880a7a95488c8aeeff42ece88`.
Smith remains `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.

The generic actor frequency family is implemented, and Lux's arrival scene now
finishes with player control. The milestone consumes one shared command owner,
automatically reruns every discovered sibling queue and resumes the live route.
It adds no spell, map, event or actor-specific behavior.

## Authority adoption and corrected classification

The next batch described as actor alpha in154 was mislabeled by Oracle's
`docs/formats/events.md:48`. The event-VM contract delegates ordinary actor
commands to the decoded source; the portable numeric seam needed verification.
The decoded implementation and named original calls agree on frequency
`0x20..0x24` and alpha `0x2a..0x2d`. Nine synthetic cross-checks make the
contradiction explicit. No uncertainty remains about this mapping. Oracle's
source files, reports and repository are untouched; historical Seraph154
evidence retains its original bytes and label.

Oracle's newer HEAD adds map/tileset matching, seam reconstruction and conversion
tooling. The consumed actor
contract, harness, constants and drawing references are independently pinned.
Only the source-delegated frequency family is adopted now; global gameplay,
presentation and menu pins do not move. Other actor commands, broad rendering
adoption and map/tileset tooling remain separate review work. Existing imported
assets remain hash-pinned. No genuine RE blocker
is demonstrated.

## Generic implementation and replay

`fieldActorQueueFrequency` implements increment, decrement, maximum, minimum and
base restoration with the original signed wrapping/clamping order. The common
action0 owner applies the full actor transition while preserving alpha and the
animation controller. Queued zero-action chains and airborne property dispatch
reuse the existing actor owner. Frequency-bearing queues use original current
parameters for waits. Their unrelated historical siblings keep existing scope.

The archived Lux source requires its old wait profile over its successful
history. Its complete failure is verified before removing the failed tick and
replaying the prefix. An upgraded journal explicitly records zero-time profile
epochs, kind12/amount1 then kind12/amount0, so future replay preserves that
history and adopts original behavior at the continuation. This metadata never
injects gameplay state. All50 actor words remain in the checksum, and tampered
old/current fingerprints reject. Existing input-kind numbers and old artifacts
are unchanged. See [the owner/reproduction notes](../docs/ACTOR_FREQUENCY.md).
The journal checksum includes the epochs. Upgraded continuations preserve
historical timing before adoption; fresh sessions use original waits from queue
start. This does not assert original-game timing for the retained old prefix.

## Whole-family census and automatic results

| Scope | Before154 | After155 |
|---|---:|---:|
| Passing isolated frequency-bearing subsequences | 0 | 317 |
| Passing isolated property contexts | 0 | 3,170 |
| Completed prescribed literal queues | 0 | 231 |
| Remaining prescribed queue boundaries | 317 | 86 |
| Admitted learned battle records | 67 | 67 |

The scan covers all1,679 indexed map records and166,863 field command sites. It finds
617 frequency occurrences on73 indexed map records. Every sibling subsequence
passes without additional content-specific code. Full queues retain literal
commands, frequency argument and flags while remapping the target to a synthetic
actor on a prescribed flat noncollidable64×64 map. Their231 completions are
scoped execution results, not whole-scene, whole-map or learned-ability admission.
Two independent current census outputs match exactly. The frozen154 library
and headers produce the before measurement.

The86 earliest remaining boundaries are:

| Capability | Sites | Classification |
|---|---:|---|
| Moving/turning queued-jump destination evaluation | 40 | IMPLEMENTATION GAP |
| Actor fade actions0x0c/0x0d | 30 | IMPLEMENTATION GAP |
| Direction command0x1a | 15 | IMPLEMENTATION GAP |
| Diagonal movement command0x06 | 1 | IMPLEMENTATION GAP |

These counts apply to frequency-bearing queues. They do not describe all
unsupported field content. The [census](actor-frequency-census-155.md) and
machine-readable census/delta retain all IDs and exact earliest errors.
The broader battle rerun covers512 magic,50 commands,840 distinct BSC records
and4,580 contexts. Every magic/command/script outcome and metric equals the
retained152 baseline. Admission remains67 learned/144 bounded/111 menu entries.
Raw unsupported contexts remain676:24 original NULL preconditions and652
implementation gaps. No predicate is broadened and no test is weakened.

## Representative conformance

| Original proof | Cases |
|---|---:|
| Complete50-word direct command states | 1,600 |
| Coupled queue passes, including airborne and pause gates | 128 |
| Entire retail frequency/base/command scalar domain | 125 |
| Frequency/alpha label cross-checks | 9 |

Each export makes1,871 top-level original calls. The two sealed exports match
byte-for-byte, accounting for3,742 calls, separately from30 earlier audit calls.
All nested helpers execute original code. There are no NULL hits or prescribed
services. Fixtures include signed extremes, nonretail constant profiles, common
tail state, unchanged controllers/other actors, queue storage and no unexpected
RNG work. Historical-profile boundaries and zero-time journal marker validation
are explicit. Numeric vectors contain synthetic state, not retail packet data.

All260 Release CTests pass. Validation pins tested sources, library, executable
hashes and the complete four-worker test log. Existing historical evidence is
untouched. Presentation proof uses the current scoped PC renderer, with active
frequency, completed arrival and menu captures inspected separately; no complete
Android GPU parity is claimed.

## Natural story and integration outlook

The exact source is `field-flash-stop-154.ffs`, at14872/map500/generation22,
player33,31, actor11/slot8/owner10/queue index2/command0x20. Its full archived
failure and checksum verify before successful-prefix reconstruction. The new
first-tick specimen is at14873. Ordinary neutral/confirm inputs then advance309
successful frames through dialogue IDs156–163. The synchronous arrival scene
ends and player control returns at15181/map500/generation22/player33,31.
Independent complete journals and metadata match byte-for-byte, including the
two explicit compatibility markers.

A separate normal walk to33,32 and back to33,31 finishes at15193 after12 inputs,
with field control intact and deterministic save/replay. Seven NPCs update
naturally during arrival:2,163 actor-changing and390 pixel-changing actor/tick
observations. These are observations, not unique steps or whole-NPC admissions.
The existing field menu is also opened through its normal menu request after
arrival. No new menu/progression/save implementation is claimed.

Story coverage remains10 distinct maps `[0,1,100,101,200,300,301,400,500,600]`
and natural battle formations1,2,5,150. No new natural battle occurs in this
continuation. The immediate next milestone should continue playable Lux,
exercise its existing menus/progression and follow the next retail story/map
transition. Arrival is unblocked, so another battle or actor capability should
not displace this integration work merely because it has a larger record count.
If that route exposes a new implementation gap, rank it against the broader
census and adopt its original abstraction. The residual40-site jump family has
the strongest generic leverage among this batch's remaining queues, followed
by actor fades and direction handling; none is a prerequisite inferred for the
currently idle town checkpoint.

## Preservation and local milestone

All3,023 pre-edit baseline hashes and all four current real saves remain exact.
The prior live Mobile Slot1 observation remains historical and is explicitly
passed to the battle census; no save is restored or written by this milestone.
Its retained current snapshot independently replays under155 at8270/map1/
generation15 with zero additional ticks, using its distinct Mobile asset root.
The baseline154 core and118 exact headers remain available. Oracle and Smith
stay clean and unchanged, and the unrelated Mobile launcher is untouched.
The new fixture manifest extends the154 chain. This milestone is committed
locally; no push is performed.
