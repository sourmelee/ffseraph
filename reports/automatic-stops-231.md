# Automatic stops and Debug Tools in 0.1.231

The runtime proof runs used the Android and Mobile asset launchers' data
and copied field recoveries. FFOracle stayed at
`94b763edcf02af689f900c1cd165d3afc747d149`. The frozen battle, action and
field hit vectors name original library SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

## Map 2501 and Map 2504

- The full-restoration family uses the original fixed HP and MP deltas and
  signed status-removal mask. Fallen targets use the retail slot order and
  eligibility rules. Monster return uses the unchanged actor and the
  original 20-frame palette and action wait.
- Formation 159 exercises retail spell 388. Slot 6 restored to 1,800 HP and
  225 MP at frame 291779, with two living enemies and RNG draw count 50525.
  By frame 291804 the actor was visible, with KO clear and the return action
  retired. The fingerprint at that frame was `11556747620981398292`.
- Rejoining battle exposed missing bindings for the original impact and
  power overrides, damage and apply yields, scripted HP setter, and
  death-hook completion. The existing effect, damage, and death owners now
  handle these operations. Both asset sets reached victory and controllable
  Map 2501 at frame 294301 with native fingerprint `14996136421357762919`
  and 51248 RNG draws.
- Loading Map 2504 at its default spawn from a copied recovery reproduced the
  live scripted movement and passive contact. Both asset sets emitted
  trigger `0x1a` for event 8 at frame 295613 and reached field control with
  native fingerprint `721087006819446224`.

These are live reproductions from isolated field recoveries, with explicit
formation or map entry. They do not reproduce the player's historical input
journals or advance a player save. Stop IDs 491, 497 and 503 were archived
from the active history. The capture bundles, backup history, and proof logs
remain in `build/stops-231`. The Formation 159 recovery is in
`build/stops-230/recovery-01.ffsave`, SHA-256
`2788db2c03b2302b566fbf46d8a78e59f0d860f7dfc9b3d67f4b5b1cc0c9a9df`.
The copied Map 2504 setup used `build/stops-231/recovery-01.ffsave`,
SHA-256 `f8eccdc7ee0ca2c9723b137a4b40d28fa0eaa19de9daa627b876e838d37fae1e`.
The two sibling spell records,
332 and 333, share the restoration record shape. Only 388 was exercised
through the retail battle. No learned-ability admission census was run.

## Desktop menu

- Gameplay and menu controls can be rebound in Options or from the in-game
  Config page with Ctrl+Enter. Controller bindings go through XInput and
  have their own settings. Keyboard remapping and persistence were exercised
  by the Windows frontend test. Physical controller input was not tested.
- F4 opens Debug Tools. It shows the current map, player tile and layer,
  most recent event, RNG draw count, and stop message. It can capture or load
  a native checkpoint while the party is at a field save point, and resume
  the latest automatic field recovery after a stop.
- Debug Tools writes `saves/debug-tools/field-checkpoint.ffsave`. It uses
  the existing native save format, so normal field loading reinitializes
  map scripts. This file does not capture the active battle or event stack.
  The frontend test verified cancellation, direct load and the exact field
  location while comparing numbered, Debug, and Quick Save files.

Ten focused CTest cases covered actor commands and collision, battle spell
and action behavior, BSC, native save, and the desktop menus. Ten FFOracle
tests replayed the frozen field hit, battle and whole-action evidence.
Hashes of all 24 existing save files matched the pre-test inventory.
