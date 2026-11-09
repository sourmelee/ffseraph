# Sustained Song and Dance in 0.1.195

Six Songs and two Dances use the existing side modifier tables and
original kind-3 spell application. The field modifier belongs to the
caster even when the targets are enemies. The caster's idle effect
borrows its actor object, stays active without blocking battle waits,
and releases its controller, animations, and image references through
the normal battle effect owner. The existing scheduler and status
paths clear the modifier and its effect.

| Record | Retail effect |
| --- | --- |
| 118 Aiding Anthem | Own-side HP regeneration |
| 119 Magic Madrigal | Own-side magic attributes |
| 120 Brave Ballad | Own-side physical strength |
| 123 Swift Shanty | Own-side speed |
| 124 Angelic Aria | Own-side HP and MP regeneration |
| 126 Heroic Hymn | Own-side strength, magic attributes, and speed in the stacking table |
| 130 Frailty Polka | Enemy-side physical strength reduction |
| 132 Slow Minuet | Enemy-side speed reduction |

## Evidence

FFOracle's `ffd/battle/magic.py`, `status.py`, `scheduler.py` and
battle resolution §8.13 specify the state and field math. The original
Android ARM library, SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`,
matched all eight retail records at kind-3 activation, actor-bound effect
creation, and explicit release. The native effect test also verified
that Aiding Anthem outlives its initial animation duration, does not
hold the battle scheduler, and frees its owned resources.

All eight casts completed from the Android Debug battle menu with exactly
one MP payment at the retail cost. Archived terminal states were verified
before retrying the original failed input for two specimens.

| Specimen | Field value | MP | RNG through return | Final replay |
| --- | ---: | ---: | ---: | --- |
| Aiding Anthem | Own HP regeneration +4 | 89 → 67 | 0 | Expired at frame 9767, fingerprint `18000639338568795573` |
| Frailty Polka | Enemy strength −25% | 89 → 63 | 0 | Expired at frame 9852, fingerprint `6922056213990182935` |

Both persistent effects drew visible pixels before the caster's next turn.
In a separate in-memory branch of the active Anthem replay, the ally's HP
was lowered and the periodic timer was brought to its next tick. The native
scheduler healed the ally from 1667 to 1694. An injected pending Silence
then went through native status reflection and cleared the song, effect,
and side modifier. The archived checkpoints and live saves stayed intact.

The 4,580-context census changed only these eight spell contexts, from
unsupported to the native animation service. All eight also have live
completion evidence. Learned admissions are **107/211**. The twelve other
records in the two menus use direct effects or scripts outside this
lifecycle. Bank-1 classifications and the census story metrics are unchanged.
The four pre-existing Debug lab scenarios still produce the same evidence.
Verification logs and derived checkpoints are under `build/song-dance-195`.
