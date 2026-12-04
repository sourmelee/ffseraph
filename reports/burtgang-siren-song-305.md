# Styx's Siren Song, 0.1.305

Castle Burtgang Formation 157 stopped before Siren Song at frame 1614012,
state `16134980711779556483`. The original retry is neutral. The preserved
session is `build/campaign-file2/v304/burtgang-styx/stopped-session.ffsave`,
SHA-256 `5a3cf58f60eb04cf228b52ee8f3631814feeb83fe4017b65b00ac853b23572cc`.

Bank-1 script 469 saves the eligible targets and visits each with one
random draw. It can cast Toad, Mini or Silence, or explicitly mark a miss.
The shared action runner now runs the original script with its existing
target, status, effect and scheduling services. The archived stop still
uses the original failed-input validation path.

Two original ARM script runs used five forced rolls and varied whether
the second target accepted Mini. Both visited the same five targets and
matched the C++ contract for child payloads, modifier cleanup, conditional
effect variants, and wait/apply order. The ARM harness supplied the child
status results and recorded the requests. The live replay tested actual
damage application and rendering. The harness and log are under
`build/campaign-file2/v305/siren-arm.py` and `siren-arm.log`. Original ARM
SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

Android and converted Mobile both restored the exact prefix. Siren Song
used four draws for the four eligible targets, applied Mini to Sarah, and
left Styx at 4,000 MP. Both rendered 35 sampled battle frames, won the
battle at frame 1615051 and returned to Map 1130 at frame 1617517,
fingerprint `14978143707106649621` and RNG cursor 338303. The battle
checkpoint and log directories are `v305/styx-android` and `v305/styx-mobile`.
The native battle-script suite passed, including both five-target cases
for Siren Song and the existing shared-action regressions.

## Castle escape

Portable **File 10** continues the route after Styx at Map 1110, tile
(14,3), frame 1619466. All four active party members have full HP and MP.
Both asset sets rendered it and reached persistent fingerprint
`9766857938397375680` after 42 ticks. SHA-256
`6c95fab4b1c5c63f0ff082149ad42a05c123b6bf4559c0c6d30ca8c0bf14f06e`.

The route crossed the castle courtyard and reached Lugae's airship. The
next stop is Map 1140 event 17, effect 6/8, at frame 1622429. Both asset
sets reproduced `Attached effect needs a field drawing primitive or image
owner` from pre-input state `13812067982642161998`. The ordinary-anchor
session is `v305/styx-escape-1100/stopped-session.ffsave` under
`build/campaign-file2`, with 2,963 inputs and a neutral retry. SHA-256
`eee3b71937da88d996c61ab669820cab5a9679c299632e82332662b9aa0eb97b`.
Both imports have the same three unbound type-3 layers (`-1/-1`) and two
bound animation layers (4/43). The current stop is in attached-effect
validation. The original effect allocator skips the unbound layers.
