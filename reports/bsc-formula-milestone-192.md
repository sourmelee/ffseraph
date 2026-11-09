# Battle-script formulas and actor stats in 0.1.192

The native battle VM now reads 33 plain actor fields and writes the 29
plain writable fields. Reads use the active actor image, including stores
from earlier instructions in the same frame. Plain writes below key 100
clamp negative values to zero. HP, row and persistent-member operations
still use their respective owners.

`ATTACK` sub-operation 4 applies its signed rate and spread in resolved
target order, queues HP or MP changes, and leaves the result to the
existing damage and apply phases. The verified recovery scripts also use
the shared palette and damage-phase owners. The native scheduler can
retire a recovery frame when damage presentation queues a wait during
that pass. The new wait remains active for the following frame.

FFOracle authority is `ffd/battle/bsc_exec.py` and
`ffd/battle/script_attack.py`. Eight frozen original ARM formula outcomes
passed against `tests/fixtures/battle_oracle_vectors.json`, SHA-256
`110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae`.
The committed VM tests include live actor read-after-write, multi-target
formula operands, and scheduler wait preservation. The Release battle
script and spell contract suites passed.

## Live Debug results

| Command | Verified archive | Replayed action result |
| --- | --- | --- |
| Clarity 38 | Frame 11097, actor MND read | Both members queued 6 MP. Sol recovered 77 → 83. Nacht remained capped at 89. The turn returned at frame 11145. |
| Benediction 35 | Frame 9336, actor MND read | Both members queued 122 HP. Sol healed 1010 → 1030 at cap. Nacht healed 1010 → 1132. The turn returned at frame 9384. |
| Throw 37 | Frame 9481, actor stat read | The old tick verifies and advances to the script's current-item value lookup. |

The Clarity route equipped the learned command and White Magic from the
ordinary Debug menus. Three prior Cure casts spent 4 MP each. The first
two Clarity rolls failed normally and the third entered recovery. Both
successful commands reproduced their final state from their complete
input journals. Opening Preview rendered the Clarity recovery effect.

## Retail census

The 4,580-context rerun changed 98 script contexts across 29 records.
Eighty-six were bank 0 and 12 were bank 1. Thirty-one now return within
their isolated context, 40 reach a scene dependency, and 27 reach a later
unsupported boundary. Learned spell admission remains at 89 of 211 and
the story metrics are unchanged. The live recovery proof covers the
command paths beyond the isolated script services.
