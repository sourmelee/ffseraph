# Row and party formation

Open the party menu with **Esc**, then choose **Row**. There are **five party
positions**. Up and Down select a position and wrap between the first and last.
Left puts a member in the front row; Right puts them in the back. Enter or
Space picks a position. Confirm another position to swap, or confirm the same
member again to toggle their row. Esc cancels a pick or returns to the party
menu.

A member can move into an empty position. Rows stay with members when they
swap, and empty positions are kept where you put them. If you choose two empty
positions, the menu buzzes and keeps your pick. The first occupied position
determines the field leader. Formation changes leave HP, status, equipment
and the bag alone.

Save and Quick Save retain your formation through the existing checkpoint
system. If a historical save opens with its party menu already visible, close
and reopen the menu to see Row. Old journals retain their recorded menu options.

The scoped authority is Oracle `10d02645de06db1880a7a95488c8aeeff42ece88`:
`ffd/menus/ability.py::formation_func`, `open_formation_screen`,
`set_party_member` and `swap_party_member`, with `ability_job.md` §§7–8 and
`contract_ability_job.md`. The original eight cells remain internal storage
for existing party images and original-code vectors. The PC screen draws,
selects and changes only the five playable positions. The field and battle
owners already share the persistent party table and member row word.

The native setter is shared with the field event owner, but the swap uses the
low-level setter directly: its ordered four stores trigger original leader
refresh callbacks, and FormationFunc restores the rows afterwards. It never
runs the event wrapper's PartyMemberAway HP/status repair. Avatar bindings
follow the swapped members in Row and the other party screens. The original
swap distance and animation metadata are retained; the desktop list updates
immediately with its existing window skin and pixel font. Touch dragging and
the Java port's different same-position input behavior are outside this PC
adoption.

Input kind16 opens the new profile, with the same soundtrack seed as kind13.
It adds no game ticks; kinds0–15 and their fingerprint shapes stay frozen.
The extra cursor/widget state is hashed only after the explicit profile opens.
Physical saves stay outside replay.

`tools/row_menu_contract.py` consumes34 original formation cases and10 original
opening cases. It verifies the recorded Oracle result before projecting entire
menu/member images, all party tables, widget marks and ordered calls. It also
sweeps1,024 contexts over the original storage positions, occupied/empty
combinations and row values. Tests separately exercise the five playable
positions and prevent hidden storage cells from becoming keyboard targets.
No new original binary capture or genuine RE blocker is needed for this scope.

The Win32 proof uses the actual earlier world-map roster (0,6,1,7) for swaps
and the current Sol-only Lux roster for row changes and two empty picks. It
checks actor/RNG suspension, the leader and sprites, a retained gap, isolated
Save/reload, read-only rendering and seven replay/tamper checkpoints. Neither
specimen advances the live story or writes player saves.

From the reordered world checkpoint, ordinary walking rolls a formation5
encounter after28 movement inputs. Battle setup keeps the five slots in order
`[7, -1, 1, 0, 6]` and the rows `[0, -1, 0, 1, 1]` (−1 is empty).
The existing route probe's `row-battle` mode stops after party initialization.
It saves and verifies the full checkpoint; two runs match byte-for-byte.

```text
python -B tools/row_menu_contract.py
cmake --build build --config Release
ctest --test-dir build -C Release -R row_menu --output-on-failure
```
