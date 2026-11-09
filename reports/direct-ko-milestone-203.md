# Direct KO spells in 0.1.203

Starting FFSeraph commit `a777f96c61154586c67bd949c88b38b0cbb8623f`.
Death (44), Ninjutsu Assassinate (232), and the enemy Assassinate
record (474) share the direct KO payload. The spell owner performs
the existing hit and immunity checks, queues KO, and plays the
record's dark prelude and target effect. The committed KO mask
takes precedence over other status additions and sets HP to zero.
The existing death owner handles the transition, including enemy
count, death scripts, and drop bookkeeping.

FFOracle `6352ff8` models these boundaries in `ffd/battle/magic.py`
and `ffd/battle/status.py`. Twenty-four scoped comparisons of
`SetMagicDamage` and `AddStatus` matched the original Android ARM
images, including target immunity, the blocking state bit, both
sides, and mixed masks where KO takes priority. The original library
SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Five focused Release tests passed across spells, damage, death,
effects, and the desktop frontend.

## Archived stop 288

The Mobile archive replay matched terminal fingerprint
`11582186026949146847` and recovered prefix
`14138508447119933248` at frame 11788. On retry, Assassinate
charged 36 MP once (89 to 53) and queued KO on enemy slot 5 while it
still had 20 HP. The queue was observed after one RNG draw from
the prefix. The cast rendered its target effect, released the
controller, and returned at frame 12028. The enemy had zero HP and
KO, the living enemy count dropped by one, and the full retry
used two RNG draws. Independent replay matched completion
fingerprint `2143392499389169347`.

The live Slot 4 copy was already in battle without Black Magic on
Sol's menu. The archived Android Black Mage setup supplied the
Death specimen. Death used one 39 MP payment (89 to 50), played its
target effect, and returned at frame 9566 with enemy slot 5 at
zero HP and KO. The completion replay matched fingerprint
`16287607164459040300`.

## Census and remaining stops

The same 4,580 isolated contexts as the 0.1.197 census changed
three spell-source preflights (44, 232, 474) from unsupported to
entry into native execution. The 211-record learned survey rose
from 107 to 109 admissions. The other spell-source, item-source,
command, and BSC probe rows matched, as did the sampled story route.
The enemy record was checked at preflight and status resolution.
The separate campaign checkpoint remains at Map 9 `SetConnect`.

Entry 288 was removed from the active stop log after replay
verification. The original captures and all nine live saves matched
their hashes. The pre-prune log and proofs are under
`build/direct-ko-203`. Entries 216, 218, 249, 260, 270, and 287
remain. Darkness, Ivory Slash, and Precise Shot all use scripted
child actions and are candidates for a shared follow-up.
