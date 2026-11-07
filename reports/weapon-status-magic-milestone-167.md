# FFSeraph 0.1.167 — weapon damage with status effects

## Below Castle Lux

The 0.1.166 Mobile checkpoint from formation 28 stopped on enemy spell
372 at frame 15966 on map 702. Loading that stop now checks the exact old
failure and fingerprint, replays the successful prefix, and retries the
failed input under the new owner. The replay rejects a modified archived
fingerprint. Both archived inputs produce byte-identical victory pairs.

At frame 15967 the Alacran in slot 6 is executing spell 372. By frame
16087 Diana has gone from 32 to 29 HP and acquired Poison, with MP still
25. The desktop battle snapshot shows the Poison indicator. Ordinary
Attack commands finish the battle, award 21 gil, and restore control on
map 702 at frame 16636, generation 28, at (16, 8). The checked route
pair is in `build/weapon-status-167/fight`. The route writes diagnostic
checkpoints outside the player slots.

The route also wins formation 24, walks to (10, 1) and takes the north
stairs into map 701. The current playable checkpoint is
`build/weapon-status-167/exit/route-next.ffs`, frame 17414, generation
30, at (10, 24). The party has 333 gil. A separate loss in formation 24
still retains before `BattleScaduleLose` on map 702. The defeat pair
is in `build/weapon-status-167/north`.

The route probe uses the original Mobile archive and
`reports/map-name-desktop-widths-150.txt`. Run `input 0 0`,
`wait 120` and `fight 3200` from the archived 0.1.166 pair. From
the victory checkpoint run `go-fight 10 1`, then `wait 32`,
`input 131072 0` and `wait 32`. The fight helper sends only ordinary
menu inputs and selects Attack against a surviving enemy.

## Shared behavior

Formula 8 uses the caster's weapon-backed physical damage calculation.
The spell's landed hit queues HP damage first, then an ordinary status
mask or the Slow/Stop timers. Ordinary status immunity and locking
apply independently of landed HP damage. Multiple eligible targets
halve the timers unless the spell disables splitting. The existing
action, status commit, target effect and palette owners handle the
result.

FFOracle `10d02645de06db1880a7a95488c8aeeff42ece88` supplies
`ffd/battle/magic.py`, the battle resolution format, and the native
`SetMagicDamage` runner. Its Android ARM64 library hash is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The 84 synthetic profiles compare full battle images and RNG draw
counts. They cover player and enemy sources, partial and full immunity,
status locks, single and multiple targets, KO exclusion and the
no-split flag. Regenerate with `tools/export_weapon_status_magic_arm.py`.
The fixture SHA-256 is
`fe1251624e0f86298a3c91520e02862d6e6b54fcf8048197e0feb6897cf474f0`.

## Corpus results

| Spell probe result | 0.1.166 | 0.1.167 |
| --- | ---: | ---: |
| Entered native family service | 133 | 148 |
| Returned before a service | 1 | 1 |
| Unsupported | 378 | 363 |

- Ordinary status masks enter the native family for enemy IDs 352, 369,
  372, 377, 382, 383, 391, 427 and 473.
- Slow/Stop timers enter the same family for enemy IDs 345, 347, 349,
  351, 404 and 465.
- The 4,580-context rerun covered 512 magic records, 50 commands and
  840 distinct BSC records. The 50 command rows and 840 BSC rows match
  0.1.166. The learned survey has 67 admissions, 144 unsupported IDs
  and 111 menu entries.
- All 15 target effects execute and draw in the Android asset probe.
  Each returns its effect, object and animation owners to the starting
  counts. Spell 372 additionally exercises the shared family from a
  retail battle through status commit, rendering, rewards and field return.
- Enemy IDs 357 and 428 still need the ATB-reset path. FFOracle
  specifies its RNG gate and result bit. This is an implementation gap.
  No new original-game uncertainty surfaced.

The complete JSON and Markdown census is in
`build/weapon-status-167/census`. All 11 focused Release checks passed.
The preservation audit matched 2,983 paths, including the four live
save slots.
