# FFSeraph 0.1.176 — in-game save slots and Manatoise handoff

The party-menu Save entry, F5 and the pause menu open the same numbered
save list. Load from title or pause uses the same list. The list,
confirmation and loading views use the existing party-menu windows and
pixel font. Each page shows five rows with the stored map, play time and
timestamp when present. Up/Down selects. Left/Right, Page Up/Page Down
and the mouse wheel change pages. The confirm and cancel paths keep the
selected row visible when returning from the dialog.

The 30 normal slots have a separate Debug save at the end of the list.
The Debug save keeps its legacy file `slot-4.ffs`. Normal Save 4 uses
`slot-4-normal.ffs`; the other numbered files match their visible
number. Quick Save keeps its dedicated file. The field eligibility
script still governs party-menu Save. FFSeraph 0.1.176 uses the same
0.1.175 deterministic checkpoint runtime and replay format.

## Manual play

Open the non-Mobile `Opening Preview.cmd` and choose **Load Game**,
then **Save 5** on the first page. The party is at (8, 18) in Northern
Cave 1F, map 902, frame 76033, facing the character who starts the
Manatoise encounter. Enter or Space interacts. Opening Preview
verified this exact live file through its checkpoint replay and
rendered the field at the saved position.

Save 5 is a byte-for-byte copy of the verified pre-interaction route
checkpoint. Its SHA-256 is
`6201ae987216b64c1e5f7395ee6c677a062ec2843187d4d7cc9fd4c40c12a86c`.
The copy used a new path. The four existing save files retain their
verified hashes. Automatic stop reports and checkpoint bundles go
under `build/Release/reports/automatic-stops`.

The Fight-only automated route lost to Manatoise at frame 77599 and
exposed the missing shared defeat handler. The corresponding
`story-encounter/route.json` in `build/actor-parameters-175` confirms
deterministic source, before and final replays and rejection of a
tampered fingerprint. The manual handoff resumes before the fight.

## Verification

The isolated Win32 frontend test covers saving and loading Save 30
with mouse and keyboard, cancelling an overwrite on the sixth page,
retaining that page on cancelled load, and verifying a genuine legacy
Debug save alongside normal Saves 4 and 30. The focused Release
checks cover checkpoint replay, system menu behavior and packed
field actor parameters. The party-menu route writes Save 30, preserves
the other files and returns to the field. Its Quick Save checks
preserve all 30 numbered files and the Debug file. All four
menu replay and tamper specimens pass. Preview screenshots and test logs are in
`build/save-menu-176`.
