# File 1 campaign continuation into the Void

The run starts from a read-only copy of File 1 at Map 1, tile
(133,223), frame 2342180, in story bank 11. The player had collected
all eight pieces of Dark Matter. The route uses regular field inputs,
battle commands, and ordinary item or magic use between native save
and reload boundaries. No debug profile or injected story flags are used.

| Progress | Local evidence under `build/campaign-file1-327` |
| --- | --- |
| Entered Castle Avalon, opened both entrance chains, and reached the inner gate | `avalon-entry-1`, `avalon-east-lever-1`, `avalon-west-gatechain-1`, `avalon-inner-gate-1` |
| Reproduced and fixed the held ice tint | [ARM and exact replay](avalon-ice-tint-328.md) |
| Solved the ice routes and won Cocytus | `ice-fourth-approach-1`, `ice-to-west.ffsave`, `avalon-cocytus` |
| Cleared the eastern cells and switches and won Shango | `avalon-cell-final-stair-1`, `avalon-puzzle-cleared-1`, `avalon-shango-tactical` |
| Won Imperio/Gehenna, completed the Emperor encounter, and entered story bank 12 | `avalon-imperio-heals`, `avalon-emperor`, `avalon-void-gate` |
| Spoke to Vata, cleared Despair and Suffering, and returned to the Dark Gate | `void-vata-talk-1`, `world-despair-fight`, `world-suffering`, `void-cleared-suffering-rest.ffsave` |
| Reached Burtgang and won Anguish | `anguish-burtgang-1`, `anguish-boss-room-1`, `world-anguish` |

Separate attempts that ended in defeat were kept as diagnostics. The
local tactical driver improved the Shango and Imperio outcomes through
normal targeting, healing, recovery items, and spell selection. The
optional Below Castle Lux branch did not contribute to campaign progress.

## Portable File 22

File 22 resumes at the Dark Gate save point, Map 300 at (18,41),
frame 2545154 in story bank 12. Despair, Suffering, and Anguish are clear,
and all eight members have full HP and MP after a Cottage. The file SHA-256
is `EE38B7B073299D5331BF110CB039D8BE9C5955243CEC7AB79D7790125F9F5099`.
All 23 existing portable native saves retained their hashes.
Android and Mobile cold loads rendered and matched at state
8456482507667072301 with RNG draw count 567392. They also matched
after 42 neutral ticks.

An exploratory continuation reached Mt. Falgabard, Map 1204. The scripted
scene moved the party and the fixed-direction route lost its waypoint.
The scene returned control without an unsupported-operation error. The
resume point is at the Dark Gate before this branch, with the northwest
portal to Misery as the next destination. The final encounter and credits
remain ahead.
