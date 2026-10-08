# Native target and first attack request (0.1.76)

Started clean at **7c4ff3d57057b40aba77291057ec3ca7844f9770** (0.1.75),
frame4356/Map300/generation9/game4/phase2/bank0/script48/mode4/owner5/selected5/
PC6821/op0a/packet0a02. The actual opening now executes TARGET2 and then
ACTION0,1 atPC6823/packet64000001. No synthetic encounter or skipped instruction.

TARGET2 selects actual Sol0 through original eligibility, indexed taunt/equipment
preference and weighted random selection. One eligible actor still consumes one
shared RNG draw. The physical attack and resolved lists each contain handle1,
frame target mode2/slot0. Cover/alternate owners are cleared by original stores.
Other target modes retain explicit boundaries; no full target family promotion.

New Game loads all50 actual command gameplay bodies from boot_data section10,
preserving original big-endian decoding to command fields10..2c. Name/description
strings are skipped; these numeric owners do not claim localized menu rendering.
Actual Attack1 has playaction1/flags28737. BSC_SetAction binds target+618/chosen
pass, clears/reapplies original attack modifiers, assigns command1/type0 and
starts enemy action18. Original pending identity/free scan, stack reset, shared
sequence and acting/status-display stores run before native CheckEnemyPosition.
A full pending table retains the source's wait-only start failure. Default target,
party/magic/item requests and owned status-effect release remain explicit callees.

Retain **frame4357 / Map300 / generation9 / game4 / phase2 before ChrActionExec
active action dispatch**, busy driverstage6, pendingcount1/slot5/action18/depth0/
actionsequence2/acting1. This is a callee boundary, not a new opcode boundary.
The enemy script yielded normally: saved/localPC6827/currentop64/top0/frameSeq1/
sharedseq2/owner5/selected5,38 completed instructions/4 popped earlier frames.
Next script packet52 at6827 remains unexecuted while the pending action owns
priority. No damage, movement, action animation, victory or field return yet.
Last field source remains4238/common257/block11/payload406/op50 with operands
150,0,0,2,31,18,2. No old event script may survive eventual post-battle reload.

72 Main frames/groups,73 gates, BCframe72/sceneCounter83;8 scheduler calls.
Sol32/1440; enemy1584/1568/front row/charge16/11/result02200000; turns0/1,
scheduler tick3/debt0/regen344,344. Current wait0/flags0 after the next original
gate, one total battle RNG draw. Enemy status display505=0; Sol505=1. Same
Sol0/member0/object31 at400,80,0 and enemy48/actor5/object30 at156,140,0,
active/non-auto-release/drawable; embedded clocks7/executions73, templates0.
Textures14/image13,19/image532, background12 and original palettes/pools survive.
Same21 members,640 items/512 magic/645 monsters,33-event field root, captured
Map300 raster, field actors/banks and wallet300/0 survive. BGM31 reserved;
playback unknown. Retry/draw checks preserve pending action and RNG state.

Gameplay stays pinned FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
One additional auto.py model is frozen from that exact committed object, SHA
fbeedd4c9e0578e06fca4b907301d2ca0057610ab77c5a9dc236aec5aad436df.
Ten original source slices/two order checks and existing physical/action/
scheduler/command models support this scoped implementation. No new vectors,
expectation changes, all-action promotion or moving sibling-tree intake.
Battle SHA110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae;
action SHAf779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228.
All eight fixture hashes and inherited field/ARM inputs are in the pins report.

Release/all66 CTest targets pass (208.94 seconds), zero failures. Existing retail327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases remain green. Native inventory2499/0/1538; field920/0/3085/17 transports. One new target runs6 grouped source-derived contracts, separate from ARM totals. All150 whole actions and full target/scheduler families remain pending. 373 frozen hash references verify (368 implementation/5 historical review; not unique inputs/tests). Allthree transport manifests are unchanged. Opening executable SHA-256: 7e87c61fc264b8668c6a13c9791ebb4f9e8c589b0a9436c0be8ecf63fa28564b.
Three actual previews (startup message/final battle/final field) inspected;
source/diff checks pass. FFOracle/FFSmith are observed read-only and not modified.

[Scope](BATTLE_ACTION_REQUEST.md), [validation](../reports/battle-request-0.1.76.md),
[pins](../reports/battle-request-fixtures.json), [Desktop comment](../reports/commit-0.1.76.txt).

Next recommended ordinary implementation: native pending action dispatch,
EneActionStart/SetPlayAction toward the first real attack. Original status/HUD
rendering is an alternative. Ask the user to choose before the next milestone.
No new Opus question; consume the existing frozen action contract. Do not push.

## Implementation seam and evidence limits

ScriptMachine opcode0a requires a native selectTargets service. The live executor
binds it to the actual BC frame/lists and shared persistent RNG. Opcode64 binds
queueAction to the reached enemy command leaf; no isolated fixture service is
installed in gameplay. Its true result yields and saves the original nextPC.
State snapshots do not overwrite physical stores performed by these callbacks.

The reached target mode2 is implemented, not all SetAtkTargetBuf modes. The helper
retains other modes explicitly. Taunt short circuits before RNG; equipment4000
gets its own Rand100 and <50 check; otherwise front3/back2 weights preserve the
original subtract-and-<=0 walk, including its cumulative-boundary quirk. Empty
eligible lists consume no draw. Missing persistent member/item owners stop.

The reached enemy command branch uses the original two-pass chosen target fields,
BC81c8 modifier bits, command24 flags and26 play-action byte. Native SetStartAction
scan preserves existing identity entries, first-free placement and full-table
wait-only failure. Action record508..527 is cleared;608=0,504=1,sharedseq increments
and50c stores it. Neutral status-effect ownership permits834/505 clears; a nonnull
188 owner retains before any request mutation. The caller then runs the existing
native CheckEnemyPosition with the actual model/object boxes. Unsupported request
branches are preflighted before this instruction mutates its owners.

The next frame's existing CheckActionWait sees actionsequence2 and preserves
scriptframeSeq1; priority reaches pending dispatch before the saved script
packet52. No opcode is acknowledged solely to advance PC. Frozen models/source
verify the leaf's design;6 native groups are source-derived, not new ARM vectors.
Full target/action/scheduler families retain pending classification.
