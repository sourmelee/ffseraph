# Formation sweep frame-cap triage

The 0.1.315 census recorded eleven formations still in battle at 60,000
frames. All eleven reproduced the cap at 12,000 frames on 0.1.322 with
the default two-member Debug party and a 500-frame Defend window. These
are bounded lab runs of original formations. Field events and their
launch parameters are outside the lab.

## Sweep correction

Niiyama reached BSC opcode 0x11 (bottom dialogue wait), wait flag 0x200,
with the dialogue arrow visible and a command menu open. FFSeraph's
BattleMain already sends Confirm to dialogue first. The sweep continued
to navigate the menu on even frames, consuming the controller branch
that would periodically confirm dialogue. The driver now sends Confirm
when the dialogue arrow is visible. The same formation and party left
battle at frame 473. CTest formation_dialogue_sweep pins this path.

The sweep now reports the scheduler phase, wait flags, open dialogue
arrow, menu owner and actor HP, status and turn counts at a frame cap.

## Results

The roster overrides below belong only to copies of the Debug anchor.
The field call sites were located with FFOracle's event census and
scripted actor dependencies with its BSC disassembler. The frame counts
refer to departure from battle mode in the lab.

| Bank / Formation | Enemy | Debug party | Outcome |
| --- | --- | --- | --- |
| 0 / 152 | Watchbeast | 0, 1, 6, 7, 8 | Left battle at 1,954 |
| 0 / 155 | Baugauven | 0, 1, 6, 7, 8 | Left battle at 1,368 |
| 3 / 113 | Asmodai | 4, 5, 6, 7 | Left battle at 1,045 |
| 4 / 149 | Styx | 0, 1, 2, 3, 19 | Left battle at 1,424 |
| 6 / 212 | Bennu and Conqueror | 0, 4 | Cap. Both original AI scripts immediately end each turn. |
| 7 / 150 | Unit Captain | 4, 5, 6, 7 | Left battle at 2,417 |
| 8 / 154 | Ninja | 0, 1, 2, 3, 15 | Left battle at 679 |
| 9 / 183 | Cocytus | 0, 4 | Cap. The original AI script immediately ends each turn. |
| 10 / 126 | Guardian | 4, 5, 6, 7, 18 | Left battle at 252 |
| 11 / 227 | Niiyama | 0, 4 | Left battle at 473 with the dialogue driver correction |
| 12 / 12 | Nil | 14, 15, 16 | Left battle at 1,214 |

Neither passive formation has a formation script or a direct constant
call in FFOracle's field census. Both begin with 50,000 HP on each enemy.
At 4,200 frames the two-member lab party remained healthy. Conqueror had
lost 32 HP, and Bennu and Cocytus were at full HP. The AI returned and
the scheduler remained active. Wins and the provenance of these formation
rows remain unverified. Cocytus 9/183 is separate from the scripted 10/176
encounter.

To reproduce Niiyama, run CTest formation_dialogue_sweep. To reproduce
the Watchbeast roster trial, pass the Android extract, reports and a
scratch output directory to ffseraph_battle_sweep, followed by
--formation-sweep 0 0 4200 500 152 0,1,6,7,8.
