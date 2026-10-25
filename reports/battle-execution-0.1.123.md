# FFSeraph 0.1.123 — battle execution survey and enemy physical magic

Started clean at `c7d54cb7aedc2f5ae6888796e6ce6933f603c476` (0.1.122).
The authorized broader battle batch uses the separate level 30 Sol/Nacht lab.
No real player save is written. Normal story remains at its preserved checkpoint.

## Outcome

- 211 learned player spells are cataloged; 111 appear through four actual battle
 menus. 100 need other loadouts. 211 isolated copied-leaf probes are explicitly
 separated from complete live execution; 208 other player spells stop without
 changing copied battle/member images, MP or RNG.
- Six independent input routes select Cure 1, Libra 2, Poisona 3, Fire 25,
 Chocobo 49 and F-Ability 155. The first three complete their native child,
 expected target effect, single MP payment and stack return. The latter three
 reach their own actor 0 native-family boundary before MP payment.
- The survey records 21 checkpoints and reconstructs
 15 distinct full states, deduplicating
 identical sources. No injected formation, HP, MP, RNG or live action is used.
- The actual 0.1.122 stop at frame 12092/Map 1/gen 15, formation 2, selected enemy 6,
 PC 4167/opcode 0x65 now completes Goblin Punch 336. Its bank 4/entry 0 effect plays,
 Sol loses 14 HP (71->57), and the action returns at frame 12148 after 56 frames.
 Three new desktop checkpoints replay. A changed old partial state is rejected.

The lab starts at full HP without Poison: its Cure/Poisona routes prove casting,
MP payment, effects and return, not a new damaged/Poisoned-target scenario.
Earlier independent native and real Diana story cases retain those checks.
The new plain physical family admits 33 enemy records by data predicate; that
count does not claim 33 independent complete live routes. No new player spell
is enabled beyond the existing three.

## Native ownership and retained boundaries

Enemy explicit-target type 1/type 2 requests store raw ID/source and install the
original action 18 queue. They do not consult member knowledge, MP or data at
request time. Type0 behavior, early returns, full/existing/free queues and
weighted packet boundaries are retained. The 90/10 packet uses the original
91/9 effective split and one Rand(100), with no reroll.

The plain HP1/mode 1/formula 8 family owns weapon setup, physical math, hit/element,
weighted party targets, signed pending HP, casting 2/use 11/effect 12 and return.
Native IsMagicUse supplies the late enemy seal gate. Strict guards retain
scripts, statuses, timed/persistent effects, palettes/global tint/group, Reflect,
Runic, MP/drain, item consumption, default requests and party-script branches.
Historical Cure/Libra/Poisona images are preserved. Type 2 request integration
does not imply item-borne execution is complete.

## Verification

- Complete Release build succeeds. All 144 unique Release CTest targets pass,
 0 failures, in1250.10s with two workers. Full summary and detailed output are
 frozen alongside the evidence; each test runs once in the final suite.
- 249 original ARM request/use/weighted invocations plus312 physical damage/HP/
 action invocations: 561 total, zero NULL hits.23 retained request contracts.
 Full normalized battle images, native RNG consumption and ordered platform
 service calls match. Both exporters regenerate their fixtures byte-for-byte.
- All 364 earlier frozen artifacts and 14 manifests match. Player slots 1–4 have
 unchanged hashes. FFOracle and FFSmith remain clean at their exact commits.
- Goblin Punch effect/return screenshots are visually inspected. Rendering
 retains integer nearest-neighbor scaling. Every new checkpoint uses its
 source's actual seed and text-layout fingerprint.

## Pinned authority

Gameplay0.13.0:`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
Presentation0.19.0:`c0cc6681b255aace4c8695688b418df374d21897`.
Menu:`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Oracle HEAD:`3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith HEAD:`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Eight immutable source records show the three relevant Android battle code
paths unchanged since gameplay0.13.0. The document adds only a Mobile note.
No newer update is adopted and neither sibling tree is consumed or modified.

Original binary SHA-256:
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Enemy request fixture:
`6227d5bd90d2576f704292a64f61945efcf980015aa4aa521bd855d5fedb45c7`.
Physical magic fixture:
`73e6d8cca70ea56084cb4aa977ed6b1eaacb21dcd85cb86b312ef1a7e6c8bd24`.
The artifact manifest pins all evidence and exporter/helper/source hashes.
Recorded animation/effect callbacks and normalized identities are explicit seams;
whole GPU/widget parity is not claimed.

Next recommended batch: plain White/Black HP spells together with original
target palette mode 2/global tint ownership, using Fire as the first live case.
Then group status/timed, MP/drain and script-bound Summon/F-Abilities by their
complete dependencies. Preserve normal Slot 3 and the separate Slot 4 lab.

See `docs/BATTLE_EXECUTION.md`, `battle-execution-validation-123.json`,
`battle-execution-survey-123.json`, `battle-execution-fixtures.json` and
`commit-0.1.123.txt`. Local commit only; never push.
