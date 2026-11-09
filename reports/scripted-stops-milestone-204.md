# Scripted battle stops in 0.1.204

Starting FFSeraph commit `fe7eaf385ebcc5d9b843fde96a442df9e5ca7ce6`.
Five retail bank-1 scripts now share the existing weapon-child,
physical ATTACK, formula ATTACK, damage and palette owners. The
parent cast resumes after a weapon child clears its source mode.
Direct scripted magic uses the spell payload, including the damage
limit flag, without starting another cast or charging MP again.
Screen fade cleanup clears the original effect bits. Ultima's
effect uses source replacement when blending is disabled and retains
the alpha test.

## Archived replays

Each original terminal and prefix matched before retry. All six
actions completed, drew their effects, and independently replayed to
the same completion fingerprint.

| Stop | Spell | Completion frame | MP | RNG draws from prefix | Completion fingerprint |
| --- | --- | ---: | --- | ---: | --- |
| 216 | Ivory Slash (225) | 10694 | 89 → 61 | 3 | `18243913012359096453` |
| 218 | Raging Fist (115) | 10505 | 69 → 39 | 8 | `5423975114141995847` |
| 249 | Darkness (95) | 9585 | 89 → 88 | 3 | `4374266101242229201` |
| 260 | Precise Shot (147) | 10594 | 89 → 86 | 2 | `12212423948503417782` |
| 270 | Darkness (95) | 11084 | 89 → 88 | 3 | `9364980374485960114` |
| 287 | Ultima (48) | 11552 | 89 → 9 | 6 | `13392746661956370579` |

Raging Fist ran five physical hits before its final apply. Darkness
ran a weapon child and then applied its 441 HP self-damage in both
captures. Precise Shot applied its weapon child's damage to the
enemy and returned. Ultima hit both enemies, completed the victory
phase, and returned to field control on Map 1 at frame 11615.
The field checkpoint replayed with fingerprint `5656916109735777054`.
Stop 260 used the stock Android asset tree with the verified
legacy Mobile replay identity.

## Verification and preservation

FFOracle `6352ff8` supplies the VM, attack and presentation
contracts in `ffd/battle/bsc_exec.py`, `ffd/battle/script_attack.py`,
and `docs/formats/effects.md`. Sixty original Android ARM
comparisons matched the Oracle model for the actual ATTACK packets
used by the replayed scripts. Six more verified screen fade
cleanup. Original library SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
All six focused Release tests passed.

The 4,580-context census advanced five spell preflights and four
bank-1 script contexts. Learned admissions rose from 109 to 114 of
211. In the isolated probe, two Ivory Slash contexts reached an
effect service and two Darkness contexts reached a fade wait.
Live replay proves completion beyond those boundaries. The other
probe rows and the sampled story route matched. The ordinary
campaign checkpoint remains at Map 9 `SetConnect`.

All six verified entries were pruned from `stop-history.log`,
leaving it empty at the time of the check. The pre-prune log and
replay evidence are under `build/scripted-stops-204`. Original
captures remain in the earlier intake folders. All nine live saves
matched their starting hashes.
