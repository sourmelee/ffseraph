# Battlefield element spells in 0.1.194

Enfire, Enblizzard, Enthunder, Enaero, Enstone, Enwater, Enlight and Endark
now complete from the Res. Enhance battle menu. The native owner takes the
element, percentage and duration from the retail magic record. It reuses the
existing physical and magic damage multiplier, shared battle effects and
background palette controller. These records apply a 125% field factor to
matching attacks while active. Enstone also uses the authored actor and
background shakes. Expiry reverses the tint and yields the scheduler before
other periodic work for that pass.

## Selection

| Rank | Candidate | Evidence and expected impact | Risk and verification |
| --- | --- | --- | --- |
| 1 | Battlefield element lifecycle | Eight live Debug stops shared kind 5. FFOracle models activation, expiry and the damage factor, and Seraph already owns the multiplier, tint event and waits. | Bounded changes to spell targeting, field state and scheduler. Check all eight casts, one expiry and the authored shake. |
| 2 | Map 2 animated background | Known campaign and dungeon-return dependency. Two missing animation bindings appear in 40 Android map headers. FFOracle has ARM-backed background and camera vectors. | Higher cost. Requires shared animation loading, map timing and perspective drawing. Verify ordinary dungeon ingress, handoff and return. |
| 3 | Sustained Song/Dance | Twenty submitted-action stops across commands 16 and 17. FFOracle models the lifetime and Seraph already owns the side-table arithmetic. | Higher risk. Requires persistent action ownership, cancellation, status intervals and presentation. Verify each lifecycle and interruptions before counting live completions. |

Throw is a separate one-command gap. The latest live stop requests
`BSC_GetValue` type 4 key `0x10000000`. Item-specific motion remains a
second owner to verify before calling Throw playable. Call currently stops
at BSC condition subtype 5. Spellblade has ten records, with several shared
script operations still to close. None of these were changed.

## Verification

FFOracle's `ffd/battle/magic.py`, `action.py`, `status.py` and
`physical.py` specify the behavior. A focused run on the original Android
ARM library (SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`)
compared all eight element bits through both `CalcActivateParam` and
`CheckChrStatusInterval`. It checked the element, factor, timer, pending
magic and waits, and captured the original texture 12 event arguments.
Activation uses event 1 at strength 128 for ten frames. Expiry reverses
the same event over eight frames.

| Archived live failure | Cast returned | MP paid | RNG words through return | Verified final |
| --- | ---: | ---: | ---: | --- |
| Enfire at 9491 | 9569 | 18 once | 0 | Expiry at 10242, fingerprint `466145820509389523` |
| Enstone at 9495 | 9573 | 18 once | 50 with shake | Return at 9573, fingerprint `2141876973432664900` |

Both archived terminal fingerprints verified before the failed input was
retried from its successful prefix. Both resulting checkpoints replayed
exactly. The eight menu trials each charged MP once and preserved all actor
HP and status values. The first six cost 18 MP, and Enlight and Endark cost
22. The focused native contract covers replacement, matching physical and
magic damage, expiry order, and restoration of the neutral factor.

The 4,580-context census changed only the eight learned mode-1 spell
preflights. Each moved from unsupported to the original animation service,
and all eight have separate complete live Debug actions. Bank-1 and other
BSC contexts and the census story metrics are unchanged. Learned admission
is now **99/211**. The Debug lab's evidence is byte-identical to 0.1.193.
Logs, archived inputs and test-only verifiers are under `build/enhance-194`.
