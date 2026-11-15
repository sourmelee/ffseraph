# Enemy battle-script screen shake in 0.1.241

Starting commit `f040e2495f4d5bd7cf4742eab39f93ac6ec51aea`.
The native live battle-script adapter now binds the original background
shake owner for SHAKE (0x32) and SHAKE_STOP (0x33) in either script bank.
Existing scoped callers and the archived missing-service boundary
keep their prior behavior. The capability probe binds the same owner
when running with generic presentation services.

FFOracle's `ffd/battle/bsc_exec.py` and `docs/formats/battle_scripts.md`
describe both instructions. Its opcode census finds 30 SHAKE sites
in 18 records, with five bank-0 and thirteen bank-1 records. These
are instruction sites, including previously supported cases.

The native regression checks Baugauven's operands, the initial
unsupported path, the scheduler wait, and exact start/stop writes.
The three original Android ARM comparisons exercised retail
instructions at PC 7234, 7255 and 28720, with a synthetic trailing
wait. All matched the seven background words, preserved the actor
shake table, and resumed at the expected PC. The original library
SHA-256 is `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

Both asset sets cold-load the copied Map 2603 entry and start the
shake at frame 378968 with X 3, Y 0 and frequency 2. The opcode
itself consumes no RNG. The live shake runs during Heat Wave and
the subsequent dialogue. It reaches the next unsupported operation
at frame 379095, Formation 155, PC 7250 (0x35 ENEMY_MODEL). The
matching stop fingerprint is `4724965084553624840`, with 68764
total RNG draws. The logs are in `build/baugauven-241`.
The Android and Mobile logs are byte-identical. All 24 existing
save and replay files matched their starting hashes.

Focused CTest coverage passed for script runtime, shared actions,
battlefield parameters, spells, the battle scheduler and title
checkpoint replay. The full census was outside this milestone.

The encounter remains in progress. The next action swaps to model
89, variant 0, plays the animated transform, and yields back to the
script. FFOracle has the original opcode and action-0x15 contracts.
The existing native enemy-model replacement and transformation
action are the integration points. Learned admissions are unaffected.
