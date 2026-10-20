# Field event active-state reference

Field target6/type0/index4 calls GetReferenceEvent(_,0,4) → GetEventActiveState.
The runtime reads the current map/common event table, appearance banks, live
call stacks, actual actor table and current MoveEvent trigger queue.

The original order matters:

1. For the control event ID, read the player actor's signed elapsed/duration.
   Return2 if elapsed < duration; otherwise return3 for trigger(0x13,0), else1.
   This path does not check appearance or event stacks.
2. For another ID, find its loaded event. Failed appearance returns0 before any
   stack or actor lookup. A live stack record running that event returns4.
3. A noncharacter header (byte7 nonzero) then returns1 without an actor lookup.
4. A character event scans the original actor table for the first literal ID.
   Signed elapsed < duration returns2. Otherwise a trigger(0x14,actor.slot)
   returns3; without that trigger return1. The trigger parameter is the +0x50
   slot word, not the event ID or a substituted table index.

There is no implicit -1 alias. A loaded signed ID -1 follows literal table/actor
lookup. Missing event IDs or an exhausted NPC scan remain explicit Unsupported
boundaries, preserving the original invalid-table/unbounded-scan limitations.
Missing required owners are not guessed as inactive. Other event-reference
types/indices remain pending, apart from previously supported player/caller leaves.

During MoveEventScript the original current record is popped. The native query
excludes that top record in the executing root, while retaining its callers and
all other roots. Waiting records are visible after the pass. Existing external
eventActive calls keep their prior motor/scheduler meaning. Exception paths clear
the executing-root marker, and map release clears the pass trigger owner.

The host callback borrows the current loop rather than capturing an old map.
It receives the actual FieldBanks transaction being queried, so a copied bank's
appearance flags cannot accidentally come from the host's original banks.

512 separate original ARM cases execute both leaf and wrapper (1,024 calls),
with native event lookup, appearance flags and stack activity. All five results,
local/common/player/signed IDs, signed timer edges, exact trigger identities and
zero/near-capacity queues are covered. No helper services are stubbed. Whole
synthetic heap images stay unchanged, with zero NULL accesses. Native tests also
verify self/caller/other-root activity, bank copies, first-match actor aliases,
missing-owner boundaries, current-pass triggers and release.

The live common267/block49 packet at8117 now scans events1..5 and returns0 for
their actual failed appearance conditions. Both routes complete the script and
reach free Map1 at7866/8226. An ordinary Right press then reaches the existing
`Live player input movement is not integrated` boundary. No new script packet
is pending there. Walking and later field interaction are the next scope.

[Milestone validation](../reports/event-active-0.1.95.md),
[source/fixture/artifact hashes](../reports/event-active-fixtures.json).
