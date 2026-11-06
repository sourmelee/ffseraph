# Relative field actor movement

The actor queue now resolves five commands through the existing cardinal
movement and facing owners.

| Command | Behavior |
|---|---|
| `0x08` | Walk toward the controlled actor. A shared tile rejects the step. |
| `0x09` | Walk away from the controlled actor. |
| `0x0A` | Walk ahead. Validation uses physical facing and execution uses look direction. |
| `0x1C` | Face the controlled actor. |
| `0x1D` | Face away from the controlled actor. |

Direction uses the larger coordinate difference and chooses vertical on a
tie. Turning on a shared tile resolves to down, or up for facing away.
The resolved walk uses the existing collision path. On a refused step,
the queue turns, then retries or skips according to the actor's flag.
Relative dispatch uses the original current speed and frequency for the
wait. Collision at clamped edges and passive hits still require their
existing field services.

FFOracle identifies these commands in its Android event contract at
`10d02645de06db1880a7a95488c8aeeff42ece88`. The pinned original
`CommandToMoveDir`, `IsValidCharaCommand`, and `SetNextCharaCommand`
resolve queue details delegated by that contract. The ARM fixture captures
complete actor and animation scalars at `MoveScript(0x68)` and the following
`MoveCharaEvent` ticks on synthetic flat geometry.

The live Lux proof starts from ordinary player control, enters Diana's
house, and returns to town for the reunion. It restores Diana and Glaive
to their original party positions. The same successful state is exercised
from the archived failure's verified prefix. Archived pre-dispatch waits
can record input 19 as a replay preference. It consumes zero game ticks.
