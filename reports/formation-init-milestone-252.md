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
source's 20× EXP/gil/AP rates.

## Further ordinary-input continuation

The following routes use copies of the preceding native file. Digits mean
0 up, 1 down, 2 left and 3 right. All battle commands use the ordinary
default Attack controls. No story flags, items or rewards were injected.

| Source | Inputs | Result |
|---|---|---|
| Map 702 | `000033333300033333311131` | Formation 71 victory, Map 703 at frame 867422 |
| Map 703 | `111111222200` | Side room Map 704, frame 867714; inspected separately |
| Map 703 | `11111133333111111311111133333330000` | Formations 72 and 74 victories, Map 705 at frame 870276 |
| Map 705 | `0000333333300333000222222212112`, face up and interact | Eduardo's full joining conversation, field control at frame 873172 |

The final file is
`build/formation-init-252/eduardo-join/map-705-talk.ffsave`.
SHA-256 is `5307d3d5245bf19097d03dd4bb129180ea42ad27e322828bc1bed975b6082d81`.
Its persistent fingerprint is `9282663000395928187`. It contains party
`[0,3,1,2,11,-1,-1,-1]`, at (6,5), layer 1. Canonical Python decoding and
byte-identical encoding pass. Compared with the Map 705 entry, the four
existing members' JP at `+0xc0` changes from 17 to 20, Eduardo's `+0x134`
changes from 0 to 1, and story flag 1:114 is set. Inventory and gil are
unchanged. This is a completed joining event, not merely a dispatch result.

Both asset sets load the same final file with an exact persistent match.
After 180 identical idle ticks, both reach frame 873352, full state
`2107063016480758943`, persistent state `5840046058364557776`, RNG count
201680, and render a 640×384 field image without mutating gameplay state.
The Android image was inspected. These are headless native engine and
renderer checks; interactive and original-retail visual parity are not claimed.
Logs, images and a checkpoint hash manifest are beside the final copy.
All 36 protected original player/Debug save hashes still match.

Exploration limitations are retained in the local logs. The Map 704
conditional interaction was not forced. A separate copy spent one existing
Maiden's Kiss while investigating that room; it is not the campaign source.
The first Eduardo probe used a battle-wait mode, completed the conversation,
then exhausted its budget because no battle occurs there. Rerunning with
dialogue completion produced the checkpoint above. Neither was an engine stop.
The next objective is the conversation's Bubbly Water request; its route
and the following mandatory event remain unverified.

The original #670 battle snapshot, complete runtime snapshots and
full mandatory campaign completion remain outstanding. The new
campaign tooling continues from native files, without a New Game journal.
