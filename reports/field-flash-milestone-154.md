# Generic flash setup and wait — 0.1.154

Date:2026-11-05. Baseline Seraph HEAD:
`1fa807ff10a4a4305e257d6ddfe1eafecbc0391b`.
Scoped Oracle authority:`a966923aae670491b05fa6e6eec4a02ac998b168`.
This milestone implements one generic capability and resumes the live story.

## Implemented owner

Field VM `0x2b SetBGColor` now decodes its three color bytes and signed frame
byte, writes RGBA with alpha255 and twice the signed duration, and starts the
original unconditional flash wait. Existing controller advancement, trigger
capacity/order and blink/color drawing are reused. No map/event/actor-specific
handler or battle admission predicate is introduced.

Flash participates in the shared wait predicate. Same-frame tail advancement
produces flash_end13 on reaching zero; the following dispatch releases waiters
without consuming the shared trigger or matching its parameter. Nested calls,
parallel roots and discarded roots follow the existing owners. Zero/negative
durations and lost completion triggers retain the original pending wait.
There is no substitute timeout or completion based only on a zero counter.

An archived complete0x2b failure verifies before its successful input prefix is
reconstructed. New fingerprints include controller state, pending triggers and
flash-wait root indices after the first owned flash. Pre-adoption historical
fingerprints retain their exact shape. Altered old/new failure states reject.
The existing PC renderer remains scoped; no whole-field Android GPU claim.

## Coverage and conformance

The scanner visits all1,679 indexed chapter/map records and166,863 command
sites. Every207 retail flash site across104 indexed map records passes nine
coupled native contexts, for1,863 contexts in total. Each exact RGB store is
checked; subsequent lifecycle/wait/overflow traces match the independent
signed-duration model family after normalizing only that prescribed RGB.
All discovered retail durations are positive. Independent census outputs match
byte-for-byte. These are owner passes, not207 ability or104 whole-map admissions.

The new fixture contains:

| Proof | Cases |
|---|---:|
| Existing upstream ARM-derived setup vectors | 15 |
| All256 signed duration bytes ×3 fade states ×3 queue capacities | 2,304 |
| Trigger type/parameter mapping | 72 |
| Named drawing layer/blink projections | 72 |
| Total model/vector cases | 2,463 |

Coupled projections cover153,216 frames. Native integration assertions cover
actual event-loop timing, mode handoff, nested/parallel roots, root discard,
malformed requests, absent ownership and read-only opaque rasterization.
Independent model exports match exactly. No new original-binary execution is
claimed; the original binary SHA and every model/dependency hash are pinned.
Existing300-case screen and historical rendering evidence stay untouched.

The full battle rerun covers512 magic,50 commands,840 distinct BSC records and
4,580 contexts. All per-record outcomes and aggregate metrics equal the
retained152 baseline. Admission stays67 learned/144 bounded/111 menu entries.
Raw unsupported script contexts remain676:24 original NULL preconditions and
652 real implementation gaps. The compact154 report pins the full rerun output
and baseline hashes instead of duplicating3.7MB of unchanged record outcomes.

## Natural Lux continuation

The exact source is `dialog-control-stop-153.ffs`, at14623/map500/generation22/
player33,31. Its complete old failure verifies and tampering rejects before
prefix reconstruction. Ordinary neutral/confirm inputs advance249 successful
frames in250 attempted inputs, through dialogue IDs153,154,155.

The flash runs naturally: one setup, one positive post-tail frame and one
completion trigger. An active checkpoint at14624 records it. Seven current-map
NPC records update and move naturally, with1,743 actor-changing observations
and356 pixel-changing observations. These count actor/tick observations, not
unique movement steps or whole-NPC proofs.

The next exact complete failure is:

```text
frame14872 / map500 / generation22 / player33,31
Actor queue command 32 is not implemented for actor 11 slot 8 owner 10 index 2
```

This is actor queue command0x20, a separate execution surface from field VM
opcode0x20. The actor queue has partially advanced within the failed tick;
before/failure share a frame number but differ as complete states. Both are
retained and replayed. Two independent whole journals/metadata match byte-for-byte.
Active/before/stop images are read-only, visually inspected captures at zero
additional ticks. Images and retail transcript exploration stay in build storage.

The arrival scene remains synchronous; playable town control and scene completion
are not claimed. Global route coverage remains10 maps
`[0,1,100,101,200,300,301,400,500,600]` and natural formations1,2,5,150.
No new natural battle, menu/progression/save owner or learned ability is claimed.

## Preservation and validation

All259 Release CTests pass with eight workers. The validation report pins the
tested sources, library, executables and complete test log. The prior153 library
and headers remain available, and all historical report/fixture bytes remain
intact. Wider global authority pins do not move. Both sibling repositories are
read only; their external working-tree observations are recorded separately.

The baseline had3,006 file hashes. **3,005 remain unchanged.** Real Slot1 was
updated during development through the separate Mobile route: runtime0.1.154,
frame8270/map1/generation15. Its different asset-set fingerprint belongs to
`proper_obb_mobile`; the Android proof assets remain unchanged. A read-only
native replay of a separately retained snapshot verifies the new save with
zero extra ticks. The other three real slots remain exact. The milestone never
restores or overwrites any player slot.

The strict census preflight initially rejects the changed historical Slot1
hash. A new explicit observation option verifies the exact old/new hashes and
the retained snapshot, and checks the new live bytes before and after the census.
Historical default checks stay strict; neither gameplay predicates nor test
expectations are weakened. The report explicitly does not claim all four saves
or all3,006 old hashes stayed unchanged. The unrelated Mobile launcher is intact.

## One next batch

Recommend **generic actor alpha commands0x20–0x24**, starting with consumption
of the exact original per-command contract and numeric conformance. Oracle's
committed command table identifies this family; the observed queue is a Seraph
implementation gap. Do not infer exact alpha steps, clamps or restoration
semantics from the opcode labels alone. No genuine new RE blocker is demonstrated;
contract completeness is the next adoption review, rather than an automatic
request for new original-binary captures.

The retail scan finds317 action queues across73 indexed map records containing
617 alpha-command occurrences:114 of0x20,193 of0x21,51 of0x22 and259 of0x24.
No0x23 occurrence is found in these indexed queues. Counts include chapter copies
and do not imply whole-scene unlocks. The family directly blocks the live scene
and reuses existing queue/state and character-drawing ownership. Keep paired
actor fade commands separate until their contract scope is reviewed.

Proof should cover normal/boundary alpha values, queue progression, nested and
parallel ownership, per-actor rendering, save/replay and unchanged resource
state. Use this Lux queue as the deep specimen and the retail family for broad
coverage. Resume Lux immediately afterward. Returning to unrelated battle work
before resolving this live story boundary would have less integration value.

See [owner/reproduction notes](../docs/FIELD_FLASH.md), the new authority/census/
validation reports and fixture manifest. No push is performed.
