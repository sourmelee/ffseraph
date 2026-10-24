# Field event, actor and call-record references

0.1.115 connects event-reference target6 to the loaded local/common event table,
live actor slots, map dimensions/wrap flags, character-image registry and actual
event-loop call records. This is the agreed field-query batch, including the
Castle Lux gate stop reported in0.1.109.

| Type | Covered reads |
| --- | --- |
| 0 | ID, header width/height, current/caller/root line and ID, existing activity state, actor/option flags, boot condition and header47 |
| 1 | Current packed position, X/Y/layer/look direction, cardinal neighbor positions/coordinates, layer-zero test and look XOR1 |
| 2 | Original event type; index ignored; player returns0 |
| 3 | Actor header40, image ID/palette from its registry slot, current animation |

The player uses the constant-defined ID125. Coordinate and flag queries scan
the64 actor slots in original order, including literal-1 and duplicate IDs;
they do not use a stale spawn header for a character event. Noncharacter
positions come from their headers. Direction reads word24 (`look`), independently
of physical facing. Movement wraps with signed32-bit arithmetic and native
truncating division, including zero dimensions and negative remainders.

Current/caller queries follow the native already-popped running-record rule.
Queries for an executing common redirect to its owning root. Querying the
caller's ID while its callee runs follows the other-event rule instead. The
original "root" helper looks back ten records; deep stacks must preserve this
quirk. Dormant slots start with event-table index0/line0, and completed/discarded
roots retain their last slot0, including the final explicit-return line.
The event loop keeps that record after releasing its active machine.

The old isolated self-caller and activity contracts remain valid. A bound bank
provider receives the transaction's own banks, so copying/resetting banks does
not capture stale appearance flags. Queries and drawing are read-only.

## Independent evidence and actual story continuation

The1200 original ARM64 executions in `tests/fixtures/field_queries_arm.txt` cover
types0/1/2/3, invalid parameters, negative/overflowing values, wrapping, registry
aliases and deep/dormant call records. Type0/index4 retains its existing512
leaf/wrapper profiles. The new scheduler tests additionally exercise real calls,
waits, returns, retained roots, common aliases, release and copied bank owners.
Return values and original diagnostic counts match. Only native invalid-parameter
logging is intercepted in the new exporter; no
query result, event lookup, movement math or image metadata service is prescribed.

The baseline captures were made with the exact0.1.114 commit and library before
the new build. They replay a separate actual New Game with seed1397051970
(0x53455242), fixed-width10 text and normal input only. The reported screenshot's
original journal is unavailable; this is an independent reproduction of its
exact packet, not a claim to reproduce its frame6501 input sequence.
The usual seed1397051969 can reach unrelated formation5/BSC4275 targeting mode6
on this walking approach; that existing boundary remains untouched.

| Checkpoint | Result |
| --- | --- |
| Old failure | Frame5423, Map400/gen13, event3/block11/payload8700, target3/type1/index2 |
| Old failed state | 8284556021904492326 |
| Old successful prefix | 9607971858667836683 |
| New gate query | Actual actor Y=22; conversation continues |
| Active conversation save | Frame5480, state10760834142260789078 |
| Next retained stop | Frame5634, Map400/gen13, event3/block55/payload9053, opcode0x5A |

Old97-114 saves remain accepted with compatible assets/layout. Recovery validates
the complete old failed tick before rebuilding its successful prefix. Altered
partial fingerprints reject. An active conversation and the new retained stop
also reconstruct by input replay; retry cannot change the retained state.

## Remaining ownership boundaries

Type4 `GetPassFlags` retains its explicit boundary for present actors. It needs
the full actor-pattern rectangle, appearance/collision and wrapping contracts;
it is not answered by a permissive constant. Its native absent-actor diagnostic
zero is preserved. Missing event IDs, unsafe actor dereferences and out-of-range
image registry reads stay explicit. Invalid safe type/index cases return the
original diagnostic zero; a missing owner is not treated as an invalid index.

The next real packet,0x5A, changes actor appearance/image parameters and requires
its complete mutation/resource/animation lifecycle. Walking Poison, additional
enemy script targeting and functional field-menu screens also remain separate
dependencies. Existing audio, integer scaling, battle commands and expected
outputs remain in force. Exact pins, source/fixture hashes and evidence are in
`reports/field-queries-fixtures.json` and `reports/upstream-review-0.1.115.json`.
