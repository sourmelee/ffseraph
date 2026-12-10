# Player ability and item sweep

The Release sweep ran on FFSeraph 0.1.319 with the reference Android extract.
The existing Debug battle menus and loadout checkpoints exercised 232 distinct
command and selection pairs, including all 211 learned spell IDs. Each of those
211 IDs returned to the scheduler in at least one live trial. Across all
232 trials, 229 actions returned, one opened a secondary command menu
(Memorandom), and two stopped during the submitted action. The survey covers
one battle context per pair, with different job and ability loadouts.

The isolated scan still reports an unsupported leaf entry for Moogle Dance
(195). With the battle's destination anchors installed, its live turn finished
in 252 frames. It spent 40 MP in one decrement, used five RNG draws and produced
an effect. The independent rerun reached the same final state fingerprint,
`6070797110931321052`.

| Command | First live stop | Follow-through needed |
| --- | --- | --- |
| 27 Call | Bank 1 script 827, opcode 0x09 subtype 5, learned-magic check | Verify the shared knowledge predicate and the scheduler's player-child summon path together, including the no-summon message and cost/RNG behavior. |
| 37 Throw | Bank 1 script 837, opcode 0x09 reading selected-item stock (type 4 key `0x10000000`) | Bind selected-item stock, its attack parameter and decrement to their native owners. Use FFOracle's whole-action Throw vectors, and follow through to damage, stock and scheduler return. The retail Throw filter exposes 103 weapon records. |

Both boundaries also reproduced with the new script-owner classification.
FFOracle's retail disassembly identifies the Call predicate and its child summon
choices. Its battle action specification and oracle already describe the Throw
formula and inventory payment. Throw is the next shared batch because a single
script drives its full list and its execution has complete original action
vectors.

## Ordinary battle items

The sweep found exactly the 17 records in FFOracle's retail Item filter
and selected each at the real battle menu. Each trial starts from a separate
native copy of the Debug anchor, with the selected item stocked at two,
both party members wounded and the intended ally given a relevant condition
for cures. The retail Goblin formation and the selected items retain their
original data.

All 17 returned to the scheduler, consumed exactly one unit, and changed
the ally's HP, MP or status. Specimens include Potion (420, +100 HP),
Ether (423, +50 MP), Phoenix Down (426, KO to 79 HP in this seed),
Antidote (432, Poison cleared) and group recovery (504, both HP and MP).
An independent full run matched all 17 start and final fingerprints,
stock counts and RNG draw counts. W-Item's two-pass payment, Throw's
other weapon payloads and field-only items remain outside this item sweep.

## Reproduction

Use the Release sweep executable with the reference Android assets and the
tracked Debug checkpoint in `reports`.

```powershell
& build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports build/player-items --player-item-lab
& build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports build/player-dance --player-ability-lab 5 195
```

The optional Item ID list makes the specified trials strict. The output
records the selected row, actual turn, inventory delta, actor state and
fingerprints. To repeat the wider archived matrix, use the
[Debug loadout instructions](debug-job-validation-183.md#reproduction).
The merged local stream is
`build/player-ability-recheck-319/player-ability-census.jsonl`. No original saves
are written.
