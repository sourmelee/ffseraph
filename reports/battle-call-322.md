# Call and learned battle-script conditions

The archived Call loadout reached bank 1 script 827, opcode 0x09 subtype 5,
then stopped 107 frames after command selection. With the new condition
owner, that loadout executed a child magic action and returned in 300
frames. The original stopped checkpoint still verifies at frame 9521.

The predicate reads the selected player's persistent member through the
same spell knowledge and active shared learning used by the menus. The
original ARM comparison covers true and false responses from both learning
queries, an enemy selection, and an unknown kind. It verifies the member ID,
record ID, branch and wait. The native runtime contract tests all 12
combinations of the two sides, three query kinds and two results.

| Copied Debug setup | Observed outcome | MP | Battle RNG draws | Final fingerprint |
| --- | --- | --- | --- | --- |
| Sylph learned | Summon child and action return in 375 frames | 111 → 111 | 6 | `3374447572118375496` |
| No learned summons | Original failure message and action return in 115 frames | 111 → 111 | 2 | `4640476791609361630` |

Both cases use the real command menu in retail Formation 1. Only the
knowledge bits are seeded in the copied anchor. The battle RNG counts cover
the whole measurement window. The script reuses the established player
action scheduler and the summon action's existing presentation owners.
An independent run matched both complete trial records and final fingerprints.
The ordinary Item, Throw and five-spell enemy labs passed alongside the
learned-condition, Call and native save tests.

```powershell
& build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports build/call-sylph --player-call-lab 49
& build/Release/ffseraph_battle_sweep.exe ../Android/proper_obb reports build/call-empty --player-call-lab 0
```
