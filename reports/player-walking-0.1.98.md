# FFSeraph 0.1.98 — player walking and verified legacy saves

Validated 2026-10-20. Starting HEAD adbd3b794bb902df9853e18743116c847c19c02e
(0.1.97). The user chose walking and independently confirmed it works. This
checkpoint connects the existing original keyboard, collision, motor, camera
and event contracts in the real story. No destination, encounter or item outcome
is fabricated. FFOracle/FFSmith were not modified.

## Authority and scope

Gameplay0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96 and presentation0.19.0 /
c0cc6681b255aace4c8695688b418df374d21897 remain the authority. No newer model,
original fixture expectation or conformance-family update is adopted here.
The original source/binary and frozen ARM helper hashes are pinned in
[world-pass-arm.json](world-pass-arm.json). New512 original ARM CheckMovePass
runs use zero stubs, NULL accesses or heap mutations. Terrain metadata other
than the original collision bits does not reject a cardinal crossing. Existing
wrapping/attribute-plane/motor layer-transition limits remain explicit.

MoveCharaControl uses the real fbd0 age and event/mode locks. Pass masks run
common270 immediately through the owned event loop. Unrelated roots do not run;
waits remain active for the normal pass. Missing, active/automatic root stacking
and unsupported services stop explicitly. Direction selection consumes the real
PC field RNG, including Rand(1); motor runs once and completion queues one0x13.
MovePlayer runs the original floor/disease predicates and common275. Real hazard
damage remains unsupported. Enter/Space uses the original event selection/look.

## Real route evidence

| Checkpoint | Counter | Established |
| --- | --- | --- |
| Map1/gen12 ready, unchanged |7866|8226|
| Four Right steps complete, cell70,84 |7892|8252|
| Four Right steps plus idle, field RNG |7914 /292|8274 /206|
| Battle RNG used, unchanged |230|144|

Right is held24 ticks then released. The initial two ticks retain the original
input delay; each step lasts six ticks. Camera position matches the live actor
on every layer, exactly four completion triggers occur, and persistent battle
words/members/party/lifecycle remain unchanged. A separate labelled in-memory
fixture verifies that a real damage-floor predicate retains its explicit stop.

Counter reverse walking reaches **frame7926, Map1/gen12, cell68,84, field RNG294**:
`Field reference target 15 requires an unimplemented service at event 262 block 34 offset 3920`.
The exact trace and entire retained fingerprint survive retry. The user's first
screenshot reaches the same packet at tick5378 using a different input journal.
This checkpoint preserves that next query; target15 implementation is next work.

## Saves

Twelve actual disk round trips cover opening, naming, battle, world handoff,
mid-step and completed walking on both routes. Custom names, default restoration,
Help scrolling, battle/RNG/member/actor state and continued play reproduce exactly.

Three unmodified0.1.97 checkpoints are pinned to the verified runtime commit and
SHA-256 in [checkpoint-0.1.97-intake.json](checkpoint-0.1.97-intake.json). The two
late route saves first replay the exact old failed tick and match the complete
old fingerprint. Only after verification is that final failed input removed;
a second replay rebuilds its successful prefix at the same frame. That candidate
can then walk. No partially executed failed tick is published and no disk file
is rewritten by loading. The real Windows opening save also loads through the
actual menu. Assets, glyph widths, checksum and all other compatibility checks
remain required. This is a narrow PC compatibility path, not Android save import.

## Validation

- Release build passed: build/player-walking-final-compile-0.1.98.log.
- **101/101 CTest targets passed**, zero failures, **201.02 seconds**:
  build/player-walking-final-ctest-0.1.98.log and final-detail log.
- Original and Chiptune on both live routes match silent gameplay every tick.
-512 separate world-collision ARM records replay natively; native common ownership,
  control timing, completion, camera and retained-state tests pass.
-552 immutable input/frozen-source references verify across393 paths, including
  all261 retail audio and55 frozen gameplay files; three legacy saves match pins.
- build/player-walking-0.1.98.png inspected at7892, showing the actual Map1 player.
  Integer-only scaling and existing Windows/DPI pixel tests pass.
- git diff --check passed. Original expected-output files remain unchanged.

Registered totals stay native2635/0/1402, field1033/0/3172 across18 transports,
350 separate effects,presentation200/0/400;150 whole actions remain pending.
Local512-case evidence is separate and is not added to those inventories.

The user's next authorized work is Item submenu ownership/cancel, reusable framed
menu/message UI, the observed random reference and checking Change. The newer
menu research is available at exact committed checkpoint b17a6a6; adoption must
have its own pinned intake. One verified milestone per local commit; never push.

[Input/artifact manifest](player-walking-fixtures.json),
[GitHub Desktop description](commit-0.1.98.txt), [scope](../docs/PLAYER_WALKING.md).
