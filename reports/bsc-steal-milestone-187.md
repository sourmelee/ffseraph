# Shared Steal rewards in 0.1.187

The battle VM now reads the original monster steal item, rate and gil
parameters and the party member's equipped steal modifier. The retail
scripts still choose their targets, make the success roll, and mark the
target as already looted. `ATTACK` sub-operation 5 awards the result through
the active bag or wallet in resolved target order.

The owner follows FFOracle's `ffd/battle/bsc_exec.py` and
`ffd/battle/script_attack.py`. In the frozen Android ARM fixture
`tests/fixtures/battle_oracle_vectors.json`, zero-based case 275 awards an
item for each resolved handle, including a repeated handle, with no extra
RNG draw. The fixture SHA-256 is
`110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae`.
Native tests cover that order, wallet capping, invalid selection, the four
parameters, and rejection before mutation if a later resolved target is
invalid.

The localized result expands nested battle value and item tags via the
original result and item-name owners. The authored English item message
has a closed inner tag and no outer close. The original parser resolves
the item name and drops the trailing suffix. The regression covers that
format as well as normally closed nested tags.

## Live results

- The original manual stop #233 verified at frame 21653, rebuilt the exact
  pre-tick state, and finished Steal at frame 21810. The target awarded
  item 432 once and showed its localized name. Its bag stack was already
  at 99, so the quantity stayed at the original cap.
- A later archived Debug stop at actor parameter 111 also verified and
  completed. Separate live Debug trials succeeded with Steal and
  Pickpocket. Pickpocket moved the active wallet from 312 to 313 gil.
  Repeating either command against the same Hornet produced the authored
  unavailable message, no roll, and no award.
- The success and repeat message and return checkpoints independently
  reproduced their state. The 4,580-case census reran with the new
  parameter and award owners. Its first boundaries and story metrics
  matched the previous run because the isolated script entries hit earlier
  scene seams. The complete command paths were exercised in live replay.
- Three focused Release checks passed for script runtime, member and result
  text, and cinematic dialogue.

Mug and Nab Gil still reach the shared nested physical command boundary.
Their theft leaf now exists and can be reused once the child Attack runs.
