# Stationary actor jump queues — 0.1.118

The Castle Lux packet at event8/block19/payload9742 is `68040400023030`:
actor4 receives a queue containing two0x30 commands. The original executes one
jump here. While finishing action4, the scheduler skips subsequent nonzero-action
rows, including another jump start. A0x31/0x33 end marker is needed to allow a
following start to become another jump; reaching the queue end is also valid.

## Scope and original rules

`GetAfterPositionOfJump` scans from the current command cursor to the first
0x31/0x33 or the end of the original32-word storage. No immediate terminator is
required. Repeated starts, fixed facing, poses and nonmoving property rows leave
zero displacement and turn count. Stationary setup uses the original duration,
height, animation, signed32 parabola and motor already implemented in0.1.50.

The new scanner accepts exhausted cursors and stationary intervening rows. It
retains guards for walking, vertical displacement, turn counts, random or relative
lookahead that require additional providers. The existing collidable-jump check,
wrap, attribute/layer transitions and moving/turning motor remain separate.
Encountering an unknown queued action still stops when that action would execute;
a harmless lookahead read does not acknowledge it.

The original queue owner, index, count, command storage, animation controller,
completion trigger and final state transition are retained. Speed/frequency
restoration in waits exposed a pre-existing difference: the original0xb/0x45
command preserves current parameters, while previously frozen PC producers restore
baseline parameters. Newly adopted unmarked jump queues use the measured native
current-parameter rule, including release and its original RNG call. Existing
paired/nonjump producer contracts keep their recorded restoration seam for replay
compatibility. This milestone does not claim to correct all automatic-NPC wait
paths. That broader correction requires its own replay/contract migration.

## Native verification

The new512-profile fixture executes5420 original ARM64 calls with zero NULL
accesses.256 direct setup/motor profiles and256 queue profiles compare all50 actor
words,32 stored commands, controller sequence/float phase/rate/enable state and
ordered completion triggers.192 queue profiles reach ownership release;100 actual
random draws are recorded. Bare, repeated, paired, interrupted and unterminated
queues, both markers, cursor positions, empty/full storage, active replacement,
speed/frequency/height/flags and disabled controllers are included.

Only `GetRand` supplies a deterministic input stream. Native `GameClass::Rand`,
lookahead, setup, motor, queue progression, ownership release and controller scalar
helpers execute unchanged. There are no prescribed jump results. Already adopted
paired/empty forms use aligned current/base parameters in this new matrix; distinct
current/base values are exercised for the newly adopted forms. The unchanged
256 old jump records remain separate and continue to pass. This is isolated actor
evidence, not a claim of whole-scene parity with the original Android scheduler.

The exporter uses a frozen harness from gameplay commit
35d1207868f7ef3b072d0d529b5b08a56b4bdb96 and refuses mismatched harness/binary
hashes. Exact binary, decompile, exporter and fixture hashes and the RNG seam are
in [the native metadata](../reports/queued-jumps-arm.json).

## Actual story and old saves

The exact117 library and headers independently replay the prior milestone's real
New Game input journal, seed1397051970. At6202/Map400/generation13 the old failed
state is5693095737714462394; the successful prefix is5601633260736400377. Migration
reproduces the entire old failure before rebuilding its prefix. Changed partials
reject. Old artifacts and player slots are preserved.

Actor4/slot2 starts the real jump at6203: owner8, cursor1/count2, duration14,
height16 and first-tail Z4. It lands once, skips the repeated start, and releases
its event owner at6218. Active and released saves reconstruct actual queue,
registry and animation-clock ownership. Original dialogue confirmations then
complete the castle scene and return to controllable Map1/generation14 at7209.
Ordinary player input and a save during the resulting step are also checked.
No story flags, party/status, inventory, encounters or RNG state are injected.

The previous appearance regression now ends at its successful naming screen.
Its historical117 jump stop remains frozen; new118 replay tests independently
validate that entire partial. Compatible97–117 save formats are accepted, subject
to their normal asset/layout and complete replay checks. Rendering remains
read-only, and unfinished services are not silently completed.

## Authority and remaining work

Oracle and Smith remain clean at3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc. Gameplay, presentation and menu pins
remain35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
c0cc6681b255aace4c8695688b418df374d21897 and
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b. Committed source comparison supplies
no jump correction or reference model to adopt. Smith's own movement model
explicitly lacks jumps; unrelated Oracle documentation corrections do not alter
this contract. No moving sibling working source is consumed or modified.

See [upstream review](../reports/upstream-review-0.1.118.json),
[old baseline](../reports/queued-jumps-baseline-117.json),
[validation report](../reports/queued-jumps-0.1.118.md) and
[fixture manifest](../reports/queued-jumps-fixtures.json).

Moving/vertical/turning and collidable jumps, random/relative lookahead, wider NPC
wait restoration, damage floors, collision-query type4 and functional menu screens
remain future batches. The user's next choice should determine that work.
