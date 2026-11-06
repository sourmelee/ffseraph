# Field Ability menu

Open the party menu with **Esc**, choose **Ability**, and select a member.

- **Up / Down** select a row. The cursor skips continuation cells, and innate
  abilities can be inspected in the left column.
- **Enter** on an editable cell opens the learned list. Select **Remove** or a
  learned ability. Grey entries are already active or covered by a higher rank.
- **S** cycles teaching order, the original menu sort keys, and cell cost.
  The list resets to **Remove**. The next key leaves the Android sort wait and
  is handled in the same frame.
- **Q / E** switch members from the cell view, skipping empty positions in the
  five-position party. **Esc** backs out one level.

A multi-cell ability can shift upward if the selected cell is too near the end
and there is a contiguous fit. Removing it clears the full run. A change to
equipment abilities checks room for the returned gear. On exit or a member
switch, a changed equipment mask runs the existing Remove All and Optimize
owners and opens Equip with a status notice.

The menu consumes FFOracle's Android Ability contract at
`10d02645de06db1880a7a95488c8aeeff42ece88`. It reuses the learned-list builder,
slot placement, equipment refresh and job status owners. The desktop layout,
keyboard controls and inline messages are presentation choices. Job switching,
the subsequent Job-to-Ability flow, and touch input are separate work.

The Win32 opening records replay input 17. Existing journals keep their menu
profiles, including journals saved with a menu open. Close and reopen the
party menu after loading such a save to get the new screen.
