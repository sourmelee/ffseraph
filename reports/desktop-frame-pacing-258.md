# Desktop frame pacing and field dash

FFOracle's event timing contract (`docs/formats/events.md` at
`00e5599a3ff7c848d612da490dcda090ee80f514`) documents Android's 30 Hz logic
cap. The existing field vectors and live world-map route keep the usual
walk at six simulation ticks per tile.

On Windows, 120 deliveries from the old 33 ms window timer took 5.65 seconds
(21.27 Hz). The replacement monotonic clock delivered 60 callbacks in 2.001
seconds (29.98 Hz) in the Windows presentation test. The window uses a
high-resolution waitable timer where available and a message-aware timeout
otherwise. The clock gives up overdue frames after a stall to avoid a burst
of gameplay updates. The probe measures scheduling overhead separately from
rendering and does not establish the cadence of every scene on Android.

Dash is a desktop preference. Holding Shift or the left bumper halves the
duration of each newly accepted walking step, rounded up. The current tile
finishes at its original speed when the modifier changes mid-step. Movement
still uses the existing collision, tile-completion, animation and event code.
Scripted movement and battle use their established frame counts.

Controls imports existing keyboard and controller mappings. The default
left bumper still selects the previous member in menus. If an older profile
uses left bumper for a conflicting field action, Dash defaults to that
profile's previous-member button. Remapping either device preserves the
other device's Dash binding.

The Windows frontend test covers defaults, input hold and release, remapping
conflicts and legacy settings. The native-save test suspends one tick into a
three-tick dash on the world map, reloads to the same runtime fingerprint and
compares 90 continuation ticks. It checks the single move-end trigger, one
direction RNG draw per accepted tile, and a six-tick walk after release.

All 11 focused Release CTests passed. They cover the Windows presentation
and title frontend, live walking, native saves, archived replays, original
ARM field control and motor, battle main and turn scheduling, and the
field and battle presentation matrices. The full suite was outside this pass.
