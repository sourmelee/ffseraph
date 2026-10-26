# Timed factor battle spells — 0.1.126

This batch completes Slow (4), Protect (8), Shell (15) and Haste (18) in the
separate Sol/Nacht lab. It preserves normal story saves and the existing spell
contracts. Learning a spell does not imply its execution family is implemented.

## Native records and execution

| Spell | Timed index | Factor field | Active / neutral | Duration | MP |
| --- | ---: | --- | --- | ---: | ---: |
| Slow | 2 | `BTLACT+138` | 8 / 16 | 6 | 7 |
| Protect | 8 | `BTLACT+144` | 24 / 32 | 15 | 8 |
| Shell | 10 | `BTLACT+14c` | 24 / 32 | 15 | 10 |
| Haste | 1 | `BTLACT+138` | 24 / 16 | 15 | 16 |

Durations are native units multiplied by the battle time unit at application.
The queued duration is halved toward zero when the original eligible target
count is at least two. Protect and Shell allow all-party targeting; Slow and
Haste retain their single-target menu rules. Friend-side hit checks succeed
without an enemy accuracy roll. Enemy targets use the existing native hit gate.
Timed immunity suppresses the corresponding pending status.

The strict data predicate accepts only the owned timed mask `0x506`, HP mode 0,
damage mode 0, existing White/Black hit formulas and owned per-target visuals.
Retail data admits exactly these four player records and no enemy variants.
Action 2 handles casting and one MP payment; actions 11 and 12 own targeting,
queued status work and original EFD effects. Reflection applies the factors.
Other spells retain the family guard before payment or RNG.

Native setters preserve their signed word arithmetic, immunity, refresh rules
and return values. Haste and Slow share a factor/timer. The original asymmetric
opposition and duration refresh behavior is retained. The scheduler decrements
the three owned timers in native order, restores their neutral factors and
refreshes the original waiting animation on expiration. Existing poison work
uses the resulting speed factor. Automatic status bits for the four owned
indices are reapplied through the same numeric setters; other bits remain gated.

## Appearance and HUD

Slow and Haste reuse their temporary target palettes. Persistent factor colors
use a distinct native event-2 profile: duration 6, strength `0xa0`, non-reversed.
Haste is red, Slow white, Protect green and Shell yellow. Speed has priority,
then Protect, then Shell. Expiration or native action return restores the
appropriate current status palette. The existing bottom-screen icons and ATB
colors read the actual factor/timer words; they need no synthetic UI state.

Active persistent palette work enters the checkpoint fingerprint with its
controller, texture and float bits. Older checkpoints without that new owner
retain their historical fingerprint shape.

## Compatibility and evidence

A controlled capture from the preserved 0.1.125 library reproduces Protect's
original family stop at frame 7657, Map 1, generation 14. It is an isolated PC
compatibility capture, not native numeric evidence and not a player-slot write.
Loading first verifies failed state `4217844766003886434`, then rebuilds the
independently captured successful prefix `12668254840299753117`. Tampered states
reject. Only newly owned IDs 4, 8, 15 and 18 receive this migration.

Separate original ARM fixtures cover spell queues/actions, numeric application
and interval behavior, and persistent palettes. Expectations come from the
pinned original shared object, with full images or complete owned controller
state, RNG and ordered callback traces as applicable. Live input routes cover
all four spells, Shell on both party members, Slow followed by Haste, native
expiration, existing HUD icons and complete replay of saved states. Exact
counts, hashes, renders and validation results are in
`reports/status-magic-0.1.126.md` and `reports/status-magic-fixtures.json`.

## Remaining boundaries and pins

Regen, other timed ailments, aura/periodic HP/MP, Reflect/Runic/chant refund,
scripts/Fusions, shared group/extra/shake effects, drain/MP/high-cap formulas
and item consumption remain explicit boundaries. The factor owner does not
silently accept unrelated attack/defense values or status bits.

Gameplay: `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` (0.13.0).
Presentation: `c0cc6681b255aace4c8695688b418df374d21897` (0.19.0).
Menus: `b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Inspected committed Oracle: `3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith: `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Relevant Oracle Android code remains byte-identical to the gameplay pin; only
Mobile documentation differs. No newer upstream update is adopted. Both
siblings remain untouched. Native binary, decompile and harness SHA-256 pins
are recorded by each new exporter and evidence report.
