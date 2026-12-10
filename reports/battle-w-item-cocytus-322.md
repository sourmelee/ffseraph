# W-Item payments and the Cocytus formation sweep

## W-Item

The lab equips learned ability 75 through the field menu on a copy of
`debug-party-prepared-122.ffs`. It selects both items and their targets
through battle command 26 in retail bank 0 Formation 1. Each case seeds
inventory and party health on its own native anchor. The lab records both
item child passes, the exhaustion branch, removal of spent stacks, MP,
status, RNG draws and fingerprints. The caster spends no MP in all four cases.

| Trial | Observed result | Battle RNG draws | Final fingerprint |
| --- | --- | ---: | --- |
| Potion and Ether, separate targets | Caster gains 100 HP, ally gains 50 MP | 2 | `13864863290071208220` |
| Two Potions in one stack | Ally gains 200 HP, two Potions spent | 2 | `405168252010452423` |
| Last Potion selected twice | Ally gains 100 HP, one Potion spent, second pass takes step 500 | 2 | `943302732059258127` |
| Phoenix Down then Potion | Ally leaves KO at 179 HP, both items spent | 3 | `7424098435505315763` |

The original Android `ChrActionMagic` was run with the Potion item record
fields (ID 420, payload 298, consumable flags), command 26 and a mocked
`GameClass::AddItem` that updates the test inventory and records calls. The
original payment branch enters step 2 after each available item. With one
Potion, pass two enters step 500 and makes zero `AddItem` calls. FFOracle's
`battle.menu` exposes the positive current quantity to each selection and
`battle.action.chr_action_magic` models the later stock check. The live native
FFSeraph lab independently confirms the menu accepts both choices.

## Cocytus

The retail field call is in bank 10, Map 1025, event 12, script index 171.
It launches Formation 176. Monster 506 runs its intro from BSC bank 0.
The script fades the party members 4–7, then addresses member 18 (The Mask)
later in the scene. The sweep now records the chosen roster and the last
script step when it leaves battle or reaches its frame cap.

| Copied Debug roster | Observed result |
| --- | --- |
| 0, 4 | Reproduced the palette stop at `0x11522`, where member 5 is absent |
| 4, 5, 6, 7 | Passed the palette sequence, reached the frame cap after the unresolved selection of member 18 |
| 4, 5, 6, 7, 18 | Completed `BATTLE_END` and `END_ACTION` at `0x117ec` and `0x117ed`, then left battle at frame 1059 |

Original ARM `BSC_SetPaletteFade` selector 0 attempts a one-byte read at
address zero when the selection is `-1`. The in-range inactive-slot control
returns and the in-range active-slot control issues one palette event. The
Debug sweep exposes the original unsafe precondition. This lab completes the
battle script and leaves battle mode. Executing the Map 1025 caller and
verifying its subsequent field progression remain separate campaign checks.

## Reproduction

Both comparisons used FFOracle `301f1e0` and the Android ARM64 binary with
SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The two W-Item runs produced byte-identical JSONL. Seven focused CTests
passed, including ordinary Item, W-Item, Throw, both Call paths, battle
item results and native saves. The whole-suite regression was outside this pass.

```powershell
ctest --test-dir build -C Release -R '^(player_(w_item|item|throw|call_sylph|call_empty)_lab|battle_item_result_contracts|native_save_contracts)$' --output-on-failure
& build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports build/formation-176-default --formation-sweep 10 10 12000 5000 176
& build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports build/formation-176-mask --formation-sweep 10 10 12000 5000 176 '4,5,6,7,18'
```
