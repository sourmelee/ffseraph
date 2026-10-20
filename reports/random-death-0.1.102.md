# FFSeraph0.1.102 — original enemy death/drop cleanup

Baseline10b1faa81162208286a86f2d2f55ada92cf8c5f0 (0.1.101), clean after
its local commit. The user's order remains1→4→3→2: random encounters, original
field main menu/status/navigation first, battle equipment, then Change. This
checkpoint continues milestone1; ordinary combat victory/rewards/return remain
unfinished. No push; this work does not modify either sibling repository.

## Exact committed authority

Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96 and presentation
c0cc6681b255aace4c8695688b418df374d21897 remain pinned. The scoped Item
pin b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b stays unchanged. FFOracle
still observes0.30.0/34bdd2510de1e3e47a7a1d55604e4e998247dc8b; none
of its newer models were adopted. New untracked tileset_genealogy work appeared
in FFOracle during validation; only status metadata was inspected. Its contents
were not read or imported. FFSmith remains clean at
859a2b0d7e998a31f59af43c4f84b8cd122a1be4; it was not modified.

Five exact35d120 blobs are frozen: death.py, status.py, battle_resolution.md,
tools/battle_oracle.py and the full unchanged battle_oracle_vectors.json. The
fixture SHA256 is110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae.
The new dedicated death FOV is a lossless transport of that complete fixture;
it matches the existing frozen transport byte for byte. It never reads sibling
working-tree model or fixture files. Frozen inputs reject differing bytes.
[Source and transport pins](battle-death-source-manifest.json).

Original code references: DeadBtlCharacter66705, ClsDeadChrStatus80481,
ClsChrGuard80556, ClearCommand80715, AddEnemyDropData80809, AddDropItem81073.
The existing action-stack and ATB owners execute their original callees.

## Implemented behavior

DeadBtlCharacter preserves the no-death byte and actual bank0 death-script hook3
gate. It uses real monster/member records to collect the battle's drop and
EXP/gil/AP totals, chooses the original death action, updates the live enemy
count/roster flag, clears HP and death-related statuses/guards, reapplies the
existing original Float leaf, removes queued commands and resets ATB. The object
visibility/animation binding reads the live scene model. Missing non-Float
statuses, persistent wait-effect release, party model rebuild and scripted
END_ACTION death continue to retain explicit native-owner boundaries.

ClearCommand keeps the original two-ring drain/requeue order, temporary scratch
slots, field masks and action-record clearing. AddDropItem keeps the bounded
unrolled search semantics even for unusual counts. Reward arithmetic retains
32-bit wrapping, truncation, original caps, weights and shared RNG draws. Totals
are battle-local; no member EXP/AP, gil or inventory is awarded before victory.

## Original fixture checks

58 unchanged original ARM projections pass:8 guards,8 death-status clear,
8 command clears,8 drop-item cases,12 enemy-drop cases and14 death cases. Hook
order, actor/member images, BC fields, object visibility, command queues, pending
actions, totals and RNG use are compared through the existing native fixture
adapter. Two other original dead vectors448/452 reach non-Float auto statuses;
they retain their explicit missing status boundary and are not counted as
successful original projections. No expected output or registered native/field
inventory is edited; no whole family is promoted.

The fixture dispatcher targets args.t. Its legacy loot pair is separate from
native BC reward totals; the latter use bcx.exp_total/gil_total/ap_total. The
adapter follows those exact original schema owners. Neither detail changes any
fixture byte or production rule.

## Actual encounter and checkpoint replay

The unchanged Counter opening and normal Right/Up walking select formation4 and
enter at8064 with party0,1,3 and enemies5..8. At8258 the first actual enemy death
now completes once; the live count falls4→3 and one KO/action24 is queued. The
shared field RNG advances472→473. Battle-local totals are9EXP/2gil/1AP and
zero item drops, matching the actual monster definition. Real command selection and14 active-flash
rasters remain verified. Persistent member records, money and bag counts stay
unchanged by death collection.

The next exact stop is8259/Map1/gen12/cell71,77/RNG473:
`BattleScene retained ChrActionExec action 24 step 0 requires its native handler: formation 4 from Map 1`.
It is original EneActionDead: palette color/event1, duration20, actual particle
strips, SE2 reservation/stop, wait and final visibility/reset. That action is
not bypassed. Ordinary end checks, victory results/rewards and field return are
still pending before milestone1 is complete.

An archived0.1.101 death-stop save was captured before production changes with
its unchanged core and an isolated driver. [Exact provenance](checkpoint-0.1.101-intake.json)
pins all artifacts. The old complete failed tick is verified, then its successful
prefix is independently reconstructed; death resumes once at8258→8259. Existing
0.1.99/100 upgrades and new-version disappearance-stop replay pass. Loading never
rewrites old files; tests and snapshots do not touch user saves/audio preferences.

## Validation

Release build and all106 CTest targets pass, zero failures,237.83s. A final
dedicated committed-fixture import check also passes after confirming that its
transport is byte-identical to the existing frozen oracle file. The exact
0.1.99/100/101 upgrades, current stop replay, actual accounting, unchanged
persistent member/money/inventory state and frozen unsupported retry all pass.
The actual Windows preview reproduces the8259 action24 boundary and was visually
inspected. Integer-only nearest-neighbor rendering remains unchanged.

[Exact checkpoint hashes](random-death-fixtures.json),
[GitHub Desktop description](commit-0.1.102.txt).
