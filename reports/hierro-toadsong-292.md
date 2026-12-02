# Toadsong in Hierro Cave

The story-bank-6 route from Ashmonte reaches Hierro Cave B1F, Map 503.
Formation 36 reaches spell 408, Toadsong, on the next neutral input after
the preserved session at frame 1186294. The prefix has runtime fingerprint
`17675891250457206934`. The unmodified input is
`build/route-bank6-291/hierro-west-501/stopped-session.ffsave`,
SHA-256 `64b023cc7c4ee56ede1d7ed50ea1b7d7fd8fdcc0c8342842e69dbc426a4f40a2`.

The retail spell points to bank-1 BSC 408. Its preset target receives
the Toad payload (spell 30) on rolls 0–40 and the Sleep payload (spell 29)
on rolls 41–80, with a separate magic hit check for either payload.
Rolls 81–100 mark the target as missed without attempting a payload.
The status visuals require successful application. The two effect waits,
damage presentation and apply steps use the existing shared script runtime.
Enemy execution consumes no MP and the payloads make no HP change.

FFOracle's BSC VM and the original Android ARM dispatcher agreed on twelve
script paths, including both threshold boundaries and both outcomes of the
status-result check. The graphics and payload calls were stubbed in that
comparison. Separately, the original ARM ATK_CAST resolver and FFOracle
agreed on 32 comparisons using the two actual retail payload records.
The original ELF SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

The only execution change is admitting this audited script to the shared
bank-1 owner. Existing spell-boundary replay validation still reproduces
the earlier stop before payment or RNG. The native regression covers the
two status paths, natural misses, payload hit failures and immunities, as
well as the effect waits and retirement.

The Android retail corpus has one magic record that uses this bank-1
script and three enemy AI sites that select it. Two select it directly
(bank-0 scripts 131 and 438) and one uses a weighted choice (script 270).

Both Android 1.2.0 and converted Mobile assets restore the preserved session
and accept the original neutral input. Formation 36 applies Sleep to party
slot 1 and Toad to slot 0, with no HP change and two RNG draws per cast.
Both asset sets render 63 battle frames and return to the field at frame
1188173 with persistent fingerprint `440066449041598901`. Their exact
continuations agree at frame 1188473 on fingerprint `1378175052748847397`
and RNG draw count 269185.

The Android route continues through Maps 501 and 504, wins another
Formation 36 encounter, and reaches Hierro Cave 1F, Map 500, tile (17,6),
at frame 1198345. The ordinary save is
`build/route-bank6-292/hierro-500/map-500-route.ffsave`,
SHA-256 `1171de3cfba9e67f3b71571593b35594e52c74f66d827b20a4bda67b32213ecd`.
Both asset sets load and render it, settling at frame 1198387 and
persistent fingerprint `285652994255057447`. Formation 35 defeated the
party on the first attempt at the next leg. This was the normal defeat
phase.

The focused native spell and battle-script suites passed when linked
against the updated core. They include 1,280 original ARM spell profiles
and the ten new retail Toadsong cases.
