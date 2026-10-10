# Native first-action completion (0.1.78)

The actual New Game encounter advances from frame4369/Map300 before
DamageActionExec to frame4393 before CheckCounter active selection. Sol HP71→63;
enemy48 remains43. Both action stacks are empty. The original enemy script and
formation monitor continue; no synthetic scene or forced outcome is used.

## Ordered commit, display and application

DamageActionExec runs the original indexed display pass and then commits the
pending HP/MP/status words. The live hit hides Sol's status, marks hurt byte629,
plays reaction1/0 and number0/0, sets the number controller's notCheckPlaying
flag, and requests the original half-duration15 wait. PendingHP-8 moves to
committedHP-8; actual HP stays71. Result becomes0x800400. Charge/Runic cleanup,
masking, force-wait and hold flags follow the source. Miss/stun callees remain
explicit boundaries until reached and connected; isolated callbacks are not
claimed as implemented live presentation.

The ten-tick hurt reaction uses the existing borrowed actor controller. Number
effect0/0 uses five temporary animation controllers and a30-tick EFD. The digit8
borrows global texture2/sysimg1_0, source rectangle128,0,15,15. Other cells are
hidden by original digit-count rules. Offset, HP/MP/recovery row, reverse/flip,
base-height clamp and exact EFD keys remain source-defined. The startup image
survives scene transitions and number release. Its initial load is the required
subset of the original global image initialization; this is not whole-boot parity.

The original721 float32 sine table is embedded exactly, verified against the
pinned ARM library during the existing effect tests. No trigonometric replacement
or runtime dependency on the binary was introduced.

BattleMain's post-scheduler IsNotCheckPlaying query retains the pending wait-pose
reset while a number is active; normal IsPlaying excludes numbers. Rendering is
read-only. The live first hit reaches24 displayed number frames before the next
gameplay boundary; a separate retail-resource test verifies the full30-tick
release and persistent texture2 ownership.

ReflectionDamage applies HP at frame4389 (completed frame4390), clears hurt,
updates hit count/provenance, starts original return action16 with keepStatus,
clears the original all-slot delta fields and diagonal queued-time word, rebuilds
field parameters and restores the saved shared action sequence. Active magic,
status/death/revival/transform callees stay explicit. CalcActivateParam's actual
no-active-magic branch is source-proven; active palette work is not acknowledged.

Action16 updates home and runs original MovePos, including truncated difference,
Stop gate, distance/12 duration, short snap, moving pose and delayed completion.
The existing parent17 completes its original cleanup. Enemy END_ACTION now calls
the already native InitATBWait before its frame pops; unsupported timer/status
branches still stop. No separate approximate turn timer exists.

## Exact real endpoint

- Frame4393, Map300, generation9, game4, phase2; before CheckCounter active scan.
- Main108 completed frames,109 gates,119 scene counter; scheduler19 passes.
- Sol HP63/MP21, hitflags0x301, result0x800000; enemy HP43/MP5/result0x02000000.
- Both actors: acting0, depth-1, action0; pendingcount0. RNG5, unchanged by effects.
- Enemy script then formation monitor:51 completed instructions,6 popped frames,
  no active BSC frame; last cursor108121. The counter-eligible Sol state is retained.
- Actor objects31/30, positions400,80 and156,140; both facing0. Fixed images14/19
  and global2 survive. Four effects played, three released, number still owns five
  animations at elapsed24. No turn is fabricated to finish that effect.

Older ownership/render regressions now inspect their original pre-damage prefix
at completed frame4369. The new live test follows the same story through the
later boundary and owns the retained-retry assertions. This avoids changing
historical prefix expectations whenever a later subsystem becomes implemented.

Next: consume existing counter-response semantics and implement the ready-player
menu/command/target path. This is ordinary native implementation under FFOracle,
not a research blocker. A usable encounter and field return remain ahead.

[Report](../reports/battle-damage-0.1.78.md), [pins](../reports/battle-damage-fixtures.json).
