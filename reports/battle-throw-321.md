# Throw and the battle-script item bank

The archived Debug Throw action used to stop in script 837 when the script
read stock for the selected item. It now returns in 83 frames on the same
archived battle-menu prefix. The implementing code handles item-bank reads
for an explicit or selected item, signed weapon power and stock assignment.
Assignment calls the existing inventory reconciliation, including deleting
the list row when the stack reaches zero.

The thrown-item effect uses the selected item's flight and impact entries
against the resolved hit list. The original effect flow stops allocating
further effects on a failed allocation. Twelve comparisons against the
hash-pinned Android ARM library cover item-bank reads and writes, clamping,
slot removal, hit filtering, ordered effect requests, facing and allocation
failure. The library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

The live sweep equipped Throw on a copied Debug party and selected each
eligible item through the command menu in an unmodified retail formation.
All **103** choices returned to the scheduler, applied damage, and consumed
one unit. Six representatives spanning the flight entries `62, 63, 64, 68,
69, 82` also consumed their final unit and cleared its menu row. Trial
records include HP, action return, stock, RNG and state fingerprints. These
trials sample one target and one deterministic RNG sequence per weapon.

```powershell
& build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports build/throw-all --player-throw-lab
& build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports build/throw-last --player-throw-lab "22,100,115,205,212,458" 1
```

The battle-script and command-action contracts, both player menu lab
regressions and the five-spell enemy lab passed. Call still stops at the
learned-magic test in its command script.
