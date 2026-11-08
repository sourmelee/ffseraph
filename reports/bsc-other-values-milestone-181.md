# Shared BSC other-value bank in 0.1.181

Manual stop #233 was bank-1 script 830 at PC 144186 in formation 3.
The authored CALC assigns zero to the stolen-item result. Bank 6 now reads
and writes through the native battle and active-wallet owners. Its other
slots expose the original reward totals, stolen gil, clocks, battle
parameter, target count, level averages and party/enemy counts. Read-only
and unassigned slots keep the original write behavior.

The implementation follows FFOracle's `ffd/battle/bsc_exec.py`
`get_other_value` and `set_other_value`, checked against the original
`BSC_GetOtherValue`, `BSC_SetOtherValue` and `GameClass::SetMoney`.
The wallet operation clamps the active side and preserves the other side.
Retail disassembly finds 12 bank-6 CALC destinations across eight scripts.

The full archived failed tick verifies first. Rebuilding its independently
verified prefix and retrying advances through PC 144186. The direct
before-checkpoint also advances to frame 21654. The same turn later stops
at frame 21711, PC 144226, where Steal reads enemy parameter 111. The
subsequent script also reads the steal item and equipment rate and can
invoke BSC ATTACK sub-operation 5. That is a separate theft capability.

Four focused Release checks passed. The 4,580-context battle census kept
the same magic and command outcomes, 67 admitted learned records and 111
menu entries. Distinct scripts with an observed unsupported boundary
decreased from 238 to 221, and raw unsupported script contexts decreased
from 676 to 611. These are synthetic context improvements. The corpus
run verified 2,936 preserved artifact and player-file hashes.

The stop logs, replay images and census are under
`build/stop-intake-180`.
