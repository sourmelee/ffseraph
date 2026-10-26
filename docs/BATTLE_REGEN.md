# Regen and periodic battle updates — 0.1.127

Regen (spell 17) now runs through the original casting, black-background
prelude, effect 77, target palette, timed application and complete healing
cycle. Its actual record costs 12 MP, targets one party member and requests
32 healing ticks. The separate Sol/Nacht lab remains the validation environment.

## Status lifecycle

The strict new spell predicate accepts timed mask `0x10`, HP/damage mode 0,
owned White/Black hit formulas and existing visual dependencies. It preserves
the earlier factor, HP and physical spell predicates. Only the newly owned
Regen family receives execution and old-boundary migration.

The original queue respects timed immunity and divides the duration toward
zero for multiple eligible targets. The retail Regen menu remains single
target. Application sets `BTLACT+b8.7`, initializes `+1c8` from the battle time
unit only on first activation, and writes the remaining tick count at `+1cc`.
Reapplication replaces the tick count without restarting an active countdown.

The countdown loses two per scheduler pass. A pass starting below two queues
`max(1, maxHP/64)` healing at `+c8`, sets the original result/damage-phase words,
and consumes one tick. It reloads the countdown while ticks remain; the final
healing tick clears the Regen bit. The caller requests original Regen number
effect bank 0/entry 3. Existing damage/reflection owners cap actual HP and clear
pending work. The native scheduler order, including poison overwriting pending
Regen healing when both happen on the same pass, is preserved.

Regen has priority over the owned speed/defense palette colors. Its native
event-2 pulse uses red, strength 96, duration 6 and a forward start. This differs
from the factor palette's strength 160. The existing status palette owner and
complete checkpoint fingerprint cover its controller/texture work. The bottom
HUD already reads the real Regen bit and remaining count, including blinking.
When the final tick clears Regen, the palette refresh follows the original
waiting-animation lifecycle; it is not forced early by the new code.

## Periodic HP/MP

The whole interval now owns the original side HP/MP arithmetic and timer
reloads. Global timers count down by 16 and reload to four battle time units.
The side rate scales the appropriate maximum by `/255`, with native signed
word wrap and minimum positive/negative changes. HP/MP cap behavior, zero-rate
HP critical-state refresh, ordered animation requests and MP depletion to zero
are preserved. Direct HP loss requiring `DeadBtlCharacter` remains an explicit
boundary before mutation. Invalid side identities and other status/death/field
element dependencies retain their boundaries. Song activation is a separate
spell family and remains unsupported; numeric interval evidence does not claim
a completed live song UI route.

## Evidence and compatibility

Three new original ARM fixtures cover queue/action images, setters and complete
interval images, and complete palette controller/texture frames. Expectations
come from the pinned original shared object, with explicit pointer, RNG and
callback seams. Numeric results do not derive from the PC implementation.

A controlled capture from the preserved 0.1.126 library reproduces Regen's old
stop at frame 7652, Map 1, generation 14, MP 111. Loading verifies failed state
`16852470729521234429` before rebuilding independently captured prefix
`6863364962437724560`. Altered captures reject. This capture is isolated PC
compatibility evidence and does not write a player slot.

Live routes resume that stop and separately use UI-selected Fire to create a
real surviving injury before casting Regen. They check 32 healing queues,
32 original healing-number effects, actual HP gains, full expiration and saved
state replay. Exact counts, hashes, renders and regression results are in
`reports/regen-magic-0.1.127.md` and `reports/regen-magic-fixtures.json`.

## Pins and remaining work

Gameplay: `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` (0.13.0).
Presentation: `c0cc6681b255aace4c8695688b418df374d21897` (0.19.0).
Menus: `b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Inspected Oracle: `3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith: `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Relevant committed Android code is unchanged from the gameplay pin. No newer
upstream update is adopted. Binary/decompile/harness/exporter/fixture SHA-256
pins appear in the new evidence. Both sibling repositories remain untouched.

Sap, Stop, Doom, other timed ailments, periodic HP death, field-element expiry,
Reflect/Runic/chant refund, scripts/Fusions, grouped/extra/shake effects and
item consumption retain explicit boundaries. Preserve normal Slot 3 and the
Slot 4 lab. Local milestone commits only; never push.
