# Battle utilities — 0.1.138

Blink 14, Reflect 21 and Dispel 22 now complete through their original battle
owners. Their exact retail records and source/binary/harness/archive hashes
are frozen with the milestone evidence. No moving upstream tree is consumed.

## Native behavior

Blink costs 7 MP and queues timed status kind 12 with duration 2. Application
sets the physical-evasion bit and stores min(2, duration) charges. Reapplication
returns the previous-present bit; there is no invented duration clamp or
interval countdown. The existing original physical owner consumes charges.
Both real blocked attacks leave HP unchanged; the second clears the status.

Reflect costs 22 MP and queues kind 13 with duration 15. Native target-count
division and immunity are preserved. Application multiplies the signed time
unit by duration. Reapplication overwrites an existing timer, even with a
shorter or negative value. A fresh application updates only a smaller timer.
Intervals decrement positive timers; zero or negative timers persist.

Eligible spells bounce once using native opposite-side random selection,
KO/Stone eligibility, weighted targeting and action/alternate buffers. A
reflected destination does not reflect recursively. Preserve destination-hit
checks, miss flags, attribution and the original second-effect target-list
quirk: its comparison can leave duplicate destinations. Original Reflect
record 21 supplies the shield (effect 45); the spell then plays at its
destination. The existing Reflect HUD marker and original bright green
0x00ff00ff palette (strength 96, period 6) show the state. Stone/Stop/static
and other status priorities retain native ordering.

Dispel costs 16 MP. Its retail flags are 0x0200, so it is unreflectable.
Special 4, removal mode 2 and mask 0x0200 also request Berserk removal.
The native selective reset clears Blink/Reflect and supported factor/timer
words, restores neutral factors, masks the paired status words and stamps
the removal flags. Retain the original Sap/Doom/Stop word and timer quirks;
do not add cleanup or broader cure semantics. Its retail effect is 24 with
35 frames, and its target palette is 19. Blink/Reflect effects run 40 frames.

Only pure supported category 1/2/17 utility records pass the family gate.
Mixed damage, scripts, unsupported statuses and resource owners stay bounded.
Runic interception/refund and field-magic activation remain explicit stops.

## Independent capture and live route

The unchanged 137 library, all 109 headers and the frozen 137 live helper
were copied before implementation. Original input-only casts 14/21/22 stop
at the old family gate before MP payment. The original before/failed files,
library/header/helper/driver hashes and raw records are archived unchanged.
Complete old failures verify before rebuilding their successful prefixes;
altered states reject. Each continuation pays its original MP cost once.

Real menu input applies Blink to Nacht and waits for two enemy physical
attacks. Another route applies Reflect, casts Cure onto Nacht and observes
the opposite-side monster destination, shield and native caster attribution.
It waits until Reflect expires at frame 9931, reapplies Reflect, then removes
it directly with retail Dispel. A third route casts actual Haste 18 and Blink,
clears both with Dispel, completes victory/results at 9100 and reaches the
fully controllable field at 9116 (Map 1/generation 15).

All saved files are read and checksummed. Replay deduplication only skips
byte-identical entire files within a session; every distinct input journal
is fully replayed. Actual player saves are never written by these routes.

## Evidence and limits

New independent fixtures compare 14,128 original ARM calls: 7,168 status,
interval, random, reflection, hit, damage and buffer calls; 3,696 palette
calls; and 3,264 cast/use/effect calls. Complete normalized images, RNG and
ordered service requests are compared, with zero NULL hits. Palette evidence
includes 6,496 complete controller/texture frames and 224 restored states.
Actual retail effect probes produce pixels and restore resource ownership.

The ordinary archived early spell 1/2/3 attribution contract is preserved.
Newly reachable reflected Cure 1 uses the native caster; 256 independent
native cases cover that path. Both bounce directions, reflected misses,
no eligible destination and duplicate-buffer behavior have isolated native
coverage. The live route demonstrates party Reflect bouncing Cure to a
monster; it does not claim every reflected spell or the reverse live route.

The full learned-spell survey now admits 41 of 211 player spell IDs and keeps
170 explicit family boundaries; actual menus expose 111 entries. These are
survey-specific counts, not overall game completion. There is no original
GPU or full-scene pixel parity claim. Existing PC model/resource adapters
remain in use. Legacy reflection effect/cast boundaries are opt-in during
old failed-state validation; their historical expected images are unchanged.

See `reports/utility-magic-0.1.138.md` for final regression/replay counts and
`reports/utility-magic-fixtures.json` for immutable evidence hashes.
