# First real enemy turn (0.1.75)

Current0.1.76 executes actual TARGET2 and enemy Attack1 request, retaining4357
before ChrActionExec. See [current request scope](BATTLE_ACTION_REQUEST.md).
Earlier checkpoints below remain historical.

The actual New Game opening advances from4353 before CalcBattleFieldParam through
native enemy48 scheduling. TARGET02 is retained at4356/Map300/PC6821. No combat yet.

## Calculation and original service order

CalcBattleFieldParam clears both12-word physical tables11c/160, scans13 present
singing actors in indexed order and reads actual persistent magic+500. Mask2e
selects entries; field26 chooses own/opposite side, flag42/800 chooses table2,
strength2a/regen2c supplies the signed amount, and field24 negates the winner.
Strict abs(old)<signed strength preserves first-slot ties. The two tables combine
with32-bit wrap; table2 survives. HP14c/MP150 timers independently reset to
4*time_unit only when both sides have zero respective modifiers. Missing magic
records and invalid sides retain explicit ownership boundaries.

Main then scans death hooks using real native script/frame services. The neutral
Counter path clears BC bit0, resets present resultbit24/damage-rate100, clears
all13 hit words1a4 including absent slots, then clears flags0/9. Active counters
retain at the callee. CheckBattleEnd counts present actors without statusc0,
partitioned by side, independent of HP; two living sides return0. Victory/defeat
retains before menu/ownership work. Hold follows Counter/End, before status ticks.

Inactive status work proves absent automatic/timed statuses, ailments and neutral
factor owners. Non-expiring positive field/HP/MP timers decrement16. Actual HP/MP
timers reset360 then become344 each pass. Active/expiring work retains explicitly.

## Actual turn and continuation

| Original frame | Proven live result |
| --- | --- |
|4353|Scheduler tick1; Sol16, enemy1584; enemy charge0/11, resultbit20|
|4354|Tick2; Sol32, enemy charge16; append actual slot5 handle6 to queue0, resultbit21|
|4355|Tick3; pop/clear queue0/head1/tail1; normal enemy auto query0; bank0/mode4/script48 start6795/turn1; debt0/resultbit25; native enemy position; script execution deferred|
|4356|Busy driver admits real sequence1; HP%100<30 false; cursor6821/currentop0a, savedPC6795; TARGET02 retained|

Queues preserve modulo13 indexing and identity checks across all13 cells,
including off-ring entries. Queued absent actors use source eligibility without
an invented presence requirement. Signed32 speed multiply/add, gauges/charge,
ticks/turns/debt wrapping are preserved. Completed stores/callees do not replay
on retained retries. Original player command copies precede SetStartAction; that
service and active auto/menu/song owners remain explicit. Main callers without
calculation ownership retain the verified earlier stage7 boundary.

Actual script TARGET02 at6821 is followed by action packet64000001 at6823.
BSC_SetTarget(2) is ordinary implementation under the existing frozen battle
handoff; no new Opus question. Combat and post-battle field reload remain pending.

## Evidence and limits

Authority: FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96, existing
scheduler/status snapshots, original source and bsc.dat. Twelve source slices/
five order checks and two six-group native targets are separate from whole-
scheduler ARM conformance. No new fixture family/model, altered expectation or
pending-family promotion. [Validation](../reports/battle-turn-0.1.75.md),
[complete pinned inputs](../reports/battle-turn-fixtures.json).
