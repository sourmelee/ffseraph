# Blink, Reflect and Dispel — 0.1.138

Started clean at `836ad858a31e93b0354cb6b253846d386b5a9696` (0.1.137).
No newer upstream code or fixture is adopted. Exact source, native binary,
decompile, harness, archive, record and fixture hashes are frozen in the
native reports, source review, original capture metadata and manifest.

## Result and original behavior

Blink 14 (7 MP) supplies two physical-hit charges through timed kind 12.
The existing physical owner consumes each charge without HP damage and
clears the bit after the second. It has no invented countdown. Reflect 21
(22 MP) uses kind 13, native signed duration multiplication, reapplication
and positive-only interval decrement. Zero/negative timer quirks remain.
The original bright green palette and existing battle HUD marker show Reflect.

Original CheckRefrec/SetRandomTarget/SetMagicHit select an eligible weighted
opposite-side destination, preserve action and alternate buffers, apply the
second hit check and bounce once. Shield effect 45 precedes destination FX.
Preserve the native second-effect list's comparison quirk, including duplicate
destinations. The native isolated cases cover both directions, reflection
misses, zero candidates, automatic/equipment targets and mixed status flags.

Retail Dispel 22 (16 MP) has flags 0x0200: it is unreflectable. Special 4,
removal mode 2 and mask 0x0200 request the native selective reset and Berserk
removal. Restore neutral speed/physical/magical factors, clear native Blink/
Reflect and associated words, retain Sap/Doom/Stop word/timer quirks and stamp
native result flags. Do not invent general command cleanup. Retail effects
255/45/24 run 40/40/35 frames and restore resource owners; nested retail
effect 279 reuses the existing interpreter.

Only pure bounded category 1/2/17 utility records are admitted. Ordinary
early spell 1/2/3 attribution retains the archived image contract; newly
reachable reflected Cure 1 uses native caster attribution, independently
compared through 256 full native damage cases. Runic interception/refunds
and active field-magic activation remain explicit dependencies. The latter
reuses the existing runtime guard after the original activation request.

## Original capture, real inputs and replay

Before implementation the unchanged 137 library, all 109 headers and the
unchanged frozen 137 helper were copied. Real casts 14/21/22 to Nacht stop
at the original family gate, each before payment with MP 111. Capture states:

| Spell | Frame | Successful prefix state | Original failed state |
| --- | ---: | ---: | ---: |
| Blink 14 | 7671 | 5032047760954581925 | 14072175135750186578 |
| Reflect 21 | 7680 | 15480459469013472247 | 4873829921390128442 |
| Dispel 22 | 7689 | 5712035308331910110 | 446443764379519241 |

All are Map 1/generation 14. Complete old failures verify before prefix
reconstruction; altered states reject. Archived before/failed files are
copied byte-for-byte. Captured header hashes match original working bytes;
baseline Git source comparison permits only recorded CRLF/LF normalization.
Library, driver, command and helper hashes are also checked independently.
Every resumed cast pays its exact original cost once. No live HP/status/RNG/
stock/command injection and no real-slot writes are used.

Two actual enemy physical attacks consume Blink charges at 8402 and 9532,
keeping Nacht HP 1004. Actual Cure bounces from Nacht to a Goblin with native
caster attribution and shield/destination effects. Reflect expires naturally
at 9931. Reapply it, then retail Dispel directly clears it without bouncing.
The separate Dispel route casts actual Haste 18 and Blink, clears both, then
finishes victory/results at 9100 and controllable field at 9116, Map 1/gen 15.
All 40 complete saved files match the earlier successful smoke route exactly.
Every distinct entire file is fully replayed; no partial-file deduplication.

## Verification

All 211 Release CTest targets pass (0 failures, 1725.41s, eight workers).
New fixtures compare 14,128 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 40 saved files are read/checksummed; all 26 distinct
complete files are fully replayed. The 211-spell survey now has 41 admitted
player IDs and 170 family boundaries; actual menus expose 111. Five inspected
renders match fully replayed checkpoint bytes.

Native breakdown: 7,168 queue/set/interval/random/reflect/hit/buffer/damage
calls, 3,696 palette calls and 3,264 cast/use/effect calls. Palette evidence
includes 6,496 complete controller/texture frames, 224 actor images and 224
restorations. Original helpers run unchanged; external wait/effect/activation
requests are recorded. Complete normalized images, RNG and service order
are compared. Actual retail effects produce pixels and release their owners.
Five desktop renders are visually inspected and matched to fully replayed
checkpoint bytes. No original GPU/full-scene pixel parity is claimed.

The first full regression found two older mutable tests still invoking the
newly owned Reflect path while expecting the old stop. Explicit compatibility
callbacks now select the retained old cast/effect boundary, including shared
preflight and per-target allocation ordering. Their existing expected states
and all old frozen fixtures are unchanged. Focused regression and the final
full suite pass; initial and final logs are both retained.

All 1,486 earlier artifacts and 29 manifest blobs remain byte-identical in
working files and raw Git objects. All four real player-slot hashes remain
unchanged. Normal Slot 3 remains runtime 128/frame 13360/Map 1/gen 19/state
3246270881843632667 and loads read-only in the updated desktop build. Slot 4
remains the level 30 Sol/Nacht lab. No save-format change and no push.

## Upstream and remaining scope

Runtime gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` (0.13.0),
presentation `c0cc6681b255aace4c8695688b418df374d21897` (0.19.0) and
menu `b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` remain exact. Reviewed
Oracle 0.32.0 `f2b061fcabb7b15fe212040406983e415ed1e5f7` has no new
battle action/magic/physical/status/scheduler blobs relative to gameplay.
Its separate Memorandom remembered-command correction remains review-only.
Smith's reviewed commit is `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Oracle was already dirty; only immutable Git blobs were inspected. No moving
worktree or dirty harness import and no writes to either sibling repository.

Future field work can separately pin the corrected 22-byte event 0x96
SetScreenFilter packet and camera/fog/backdrop/screen effects, with independent
old-packet validation. Curse addition/presentation, enemy revival action 22,
general Auto-battle, Memorandom, remaining spell families and story stops
retain explicit boundaries. Live reflection demonstrates party-to-monster
Cure; the reverse direction and edge cases have isolated native coverage.

Next choices: Drain/Osmose HP/MP transfer spells; separately pinned field
presentation/story; or Memorandom. The player chooses before implementation.
