# Equipment-granted statuses at battle start in 0.1.184

The Debug save audit found 16 job setups that stopped after auto-equip in
formation 3 on the world map. The appearance phase had placed the actors
and reached the equipment-granted Haste bit, then stopped at
`AppearBtlCharacter requires SetMagicStatus(1,10)`.

FFOracle's `ffd/battle/start.py` applies startup status bits 0 through 17
in order for each present actor after placement and before its final palette
update. The original uses duration 10. FFSeraph now dispatches timed bits
from that phase to its shared timed-status owner. This uses the same
immunity, factor, and timer rules as the existing spell and scheduler paths.
The separate enemy-initialization phase still has its own boundary.

Authority was read at FFOracle commit `cafd2c19bec43335d06d9525f9791c90f06c8616`.
Zero-based case 11 of `tests/fixtures/action_oracle_initbtl_vectors.json`
shows factor 24 and duration 1240 at time unit 124 on enemy slots 6 and 7.
The vector file SHA-256 is
`2c292fe6f849958d6a37dd9b6ba3e71ec8377185d32ee787b4dd44d2da069566`.
Its original Android library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

## Validation

The appearance contract covers actor and bit order, Float before timed
statuses, duration, immunity, retry at an unowned status, and no second
dispatch after completion. The old terminal save compatibility uses the
existing replay rule that first verifies the complete archived failed tick,
then reconstructs the successful prefix. A resumed session retries from
that prefix with the current owner.

The source Debug slot is the same intake copy used for the
[0.1.183 job audit](debug-job-validation-183.md). The old-runtime capture
at frame 9161 is under `build/equipment-start-status-184/before`. The
`loadouts` mode of `ffseraph_battle_sweep` produces the per-job startup
results and battle-menu checkpoints in an isolated output directory.

- All 18 job setups reached their battle command menus with gear equipped.
  The former workaround was unnecessary for all 16 setups that originally
  stopped.
- The upgraded Freelancer checkpoint verified the old stopped state and
  rebuilt the exact prior state. The original tick finished startup at
  frame 9162 on map 1, formation 3. Equipment record 638 contributed mask
  `0x552`. Haste had factor 24 and timer 900 at time unit 90. Opening
  Preview replayed and rendered the equipped menu at frame 9226.
- The new startup and menu checkpoints independently reproduced their
  fingerprints. Altering the archived terminal state while keeping the file
  checksum valid was rejected during replay. All eight player save hashes
  matched the intake copies.
- The 4,580 native corpus probe rows and the census story-route metrics
  matched the 0.1.183 run byte for byte. The isolated admission remains
  68 learned IDs with 111 entries in the census menu fixture.
- Five focused Release checks passed. They cover appearance, enemy setup,
  the startup tail, the initialization prefix, and checkpoint compatibility.

## Next shared battle gap

The BSC top-message family is the next batch. The census reached `MSG`
as its first boundary in 28 scripts across 58 contexts. Riposte, Backup,
and Clarity are direct Debug specimens. The original has distinct timed,
held, wait, and close behavior. Steal-family scripts also use this owner
after their gameplay branches, making it useful ahead of the Steal batch.
