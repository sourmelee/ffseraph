# Battle script effect roles in 0.1.235

Battle script opcode 0x1e resolves its actor through the same roster
lookup as the other battle script instructions. It stores the actor in
the base role when the selector is zero and the target role otherwise.
A failed lookup preserves both roles. The effect command reads the
roles from the active battle script frame, including after a wait.

FFOracle `94b763ed` describes this instruction in `ffd/battle/bsc_exec.py`
and the battle script format. A targeted micro-probe ran 60 cases directly
through the SHA-pinned Android ARM `BattleScriptExec`, stopping at a
following WAIT so the frame words were still available. The probes
covered selector variants, direct and indirect lookups, duplicate enemy
IDs, null slots, and missing targets. The native battle script contract
test verifies the full image before and after the wait, the effect's
arguments, unchanged RNG, and replay of the historical failed opcode.
FFOracle's 120 frozen AI cases also passed as regression coverage.

Reachable scripts contain 107 bank-0 sites in 20 script IDs. The Carmilla
case is in the bank-7 variant of the Formation 160/161 encounter. The
player route from the copied Map 2512 save uses bank 0, so its successful
Formation 161 fight does not verify the Carmilla branch.
