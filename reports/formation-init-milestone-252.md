# Formation initialization in 0.1.252

Starting commit `df9044e6db81c80e245c02b8da412edd324e06a8`.
FFOracle authority remains `4b4e8be6f99f668a59a54ff3ea9e2ab044b393ae`.

## Reproduction and implementation

The resumed Rusalka route played the singing frog scene, the return
conversation and party restoration. The native copy at
`build/audit-251/night-return/map-202-route.ffsave` has party
`[0,3,1,2,-1,-1,-1,-1]`, night flag 163 clear and flags 166/167/168 set.
The ordinary vent interaction on town Map 200 enters sewer Map 700
and applies Toad to the four party members.

Walking route `000000222220020` from the copied Map 700 checkpoint
stopped at `BattleScene::InitBtl retained before formation init hook:
script 1002 payload 108495`. The source is
`build/audit-251/sewer-entry/map-700-route.ffsave`, frame 861110,
at (7,10). The pre-fix log is `build/audit-251/sewer-701/route.log`.

FFOracle `ffd/battle/start.py::_formation_script`, the frozen initbtl
vectors and original `BattleClass::InitBtl` specify the missing owner.
After background setup and field-element reset, start a bank-0,
mode-0 formation frame for each present actor in slot order. Execute
that frame once immediately, then continue initialization and appearance.
The implementation shares the existing live script callbacks, including
models, status, targets, effects and ordered action services. A pending
start is retained across an unsupported retry. Archived pre-hook stops
keep their original validation before the successful prefix is rebuilt.

The retail corpus has three distinct formation records with hook 0,
IDs 1001, 1002 and 1004. All three pass retail-packet regression tests.
Record 1001 changes selected character appearances. Record 1002 applies
the Toad model and status. Record 1004's no-death branch selects Sarah
and depends on a one-member party. FFOracle labels record 1004 unused
by the retail formation links. No player-ability admission is inferred.

## Verification

`tools/verify_formation_init_arm.py` runs the original InitBtl routine
with isolated callees over 32 presence, start-rejection and dynamic
presence profiles. It verifies the actual start/execute interleaving.
Original binary SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
This evidence covers orchestration. The live VM and model services are
covered separately by retail scripts and continuous native execution.
FFOracle's three InitBtl unittest cases also pass against its frozen
authority. FFOracle was read-only throughout.

Seven focused CTests passed covering native saves, historical
checkpoints, weapon flags, effects, script runtime, battle background
and battle rendering. The script-runtime test was rerun after adding
the final record-1004 branch coverage. The full 321-test suite was
not rerun. The existing script callback body was moved into a named
runtime method so normal execution and initialization use the same owner.

## Live route

Android and Mobile run the original Map 700 reproduction. At frame
861411 Formation 71 has finished five initialization frames, one for
each present actor. All four party models are 2 with status `0x20`.
Rendering produces six commands and preserves state
`1988780060782791126`. RNG draw count is 201104. Battle return at
frame 863171 records phase 3. Field scripts pass Maps 709 and 700,
then return control on Map 701 at frame 863284, (6,19).

The two Map 701 files differ in artwork metadata. Their persistent
fingerprint is identical, `7987959024969136387`, and cold load matches
it exactly. After 180 identical idle ticks, both runtimes have state
`2952425739999706784` and 201162 RNG draws. Both render 640×384 field
images. The Android rendering was inspected. This establishes native
headless rendering and determinism. Interactive and original-retail
visual comparisons remain pending.

The Android continuation uses route `0000000000000333300000`, passes
Formation 72 and reaches Map 702 at frame 864928. The latest copy is
`build/formation-init-252/sewer-702/map-702-route.ffsave`.
Its persistent fingerprint `7969038558555642279` matches after cold
load. It also returns field control and renders at frame 865108.
Logs, raw renderings, PNGs and checkpoint copies are under
`build/formation-init-252`. These are copied continuations with the
source's 20× EXP/gil/AP rates. The next sewer floors remain to be verified.

The original #670 battle snapshot, complete runtime snapshots and
full mandatory campaign completion remain outstanding. The new
campaign tooling continues from native files, without a New Game journal.
