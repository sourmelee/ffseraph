# Debug battle lab on 0.1.193

The sweep's `--debug-lab` mode replays a copied Sol/Nacht Debug master for
each case. It uses ordinary menus and retail formation 3 (two Hornets).
It writes only JSONL evidence. Each row records the master and retail data
fingerprints, the encounter fingerprint before any test-only adjustment,
the actual start and final fingerprints, observed results, and RNG usage.

| Case | Isolated setup | Observed |
| --- | --- | --- |
| Steal, inventory growth | Adjust Antidote stack to 98 through the native bag owner | 98 → 99, repeat leaves 99 |
| Steal, full stack | Original Debug stack of 99 | Successful award leaves 99, repeat leaves 99 |
| Pickpocket | Original wallet, learned command equipped via the menu | 312 → 313 gil, repeat leaves 313 |
| Endurance | Set both retail Hornets' current and maximum HP to 800 in memory | Blizzard leaves Barfire intact, Fire spends one target's charge, unprotected Fire hits harder, Cure restores HP, an enemy takes damage, and Protect lands with both enemies active |

The two theft paths use the already ARM-checked reward implementation in
[0.1.187](bsc-steal-milestone-187.md). The endurance run uses the existing
[barrier contract](elemental-barrier-milestone-188.md). Its seven menu
actions each pay the exact MP cost once.

```powershell
build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports <fresh-output> --debug-lab build/debug-job-validation/intake/slot-4.ffs reports/map-name-desktop-widths-150.txt
```

Two independent runs produced identical `debug-lab.jsonl` evidence.
Its SHA-256 is `13c487edc724f7225ccc933abbee8a9817ac7606e330b6de7047a1f28478db2b`.
All eight live saves matched their intake copies after verification.
