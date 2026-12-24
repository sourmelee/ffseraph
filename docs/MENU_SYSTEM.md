# Config, Quick Save and Save — 0.1.156

Press **Esc** in a controllable field to open the party menu. The new opening
profile adds Config, Quick Save and Save to the existing Items, Magic, Equipment
and Status screens. Job, Ability and Row remain separate implementation gaps.
Old saved menu profiles retain their recorded capabilities; close and reopen
an old active menu to use the new options.

## Config

Up/Down selects a row; Left/Right changes its value. Esc returns to the party
menu. The seven PC controls are:

| Control | Owner |
|---|---|
| BGM | Original music-volume value; real music-channel gain |
| SE | Original sound-effect-volume value; both effect-channel gains |
| Battle mode | Original Wait/Active field used by the ATB scheduler |
| Cursor location | Original Return/Remember command-memory field |
| Battle speed | All six original battle-init timing values |
| Battle messages | All six original message timing values |
| BGM Mode | Existing Original/Chiptune desktop soundtrack adapter |

The F3/F10 master volume and mute controls still apply independently. Config's
music/effect volumes are per-game channel levels. Settings are reconstructed
from the input journal when the game is saved and loaded. Soundtrack choices
inherit the existing host preference until explicitly changed in the game.
Original mobile touch controls, device-orientation locking and billing widgets
are outside this PC screen. The existing F8/F9/F11 display controls remain.

The original `ConfigFunc` property groups are implemented in `field_config`.
The renderer uses original localized labels with the existing PC window skin
and pixel font. Keyboard navigation and the single-list layout are desktop
adaptations; whole Android widget or GPU parity is not claimed.

## Save

The party-menu Save entry uses the original field eligibility script:
`field_constant` word0x0c OR byte0x1d, with bank2 variable0 equal to exactly1.
The query executes the real common event and keeps its side effects. The menu
model performs the logical drawing query once per applicable menu frame and
checks again on activation; rasterization stays read-only. A map-type shortcut
is not used. Lux's town context disables this entry; the verified world-map
context enables it.

The query exposed a missing, already-decoded map default: `LoadMapInfo` sets
FC byte0xdc36, special variable5:6, to1 on every load. The runtime now consumes
that default from Oracle's ARM-verified map-header authority. VM writes still
override it until the next map load. The new adopted-state checksum covers it.

When allowed, Save opens the in-game slot screen (the F5 key that also
opened it was removed from the player game in 0.3.5). The title and
pause menu use it for Load. There are 30 numbered slots and a separate Debug
save. Use Up/Down to select a row and Left/Right, Page Up/Page Down or the mouse
wheel to change pages. Enter confirms, and Esc returns to the previous screen.
Overwrite confirmation defaults to keeping the previous file. Cancelling keeps
the selected slot in view.

The original Debug file still uses `saves/slot-4.ffs`. Normal Save 4 has its
own `saves/slot-4-normal.ffs`, and every other numbered slot uses its visible
number in the filename.

## Quick Save

Quick Save asks for confirmation, initially **No**. Cancelling returns to the
party menu without writing a file. Confirming finishes the normal menu close,
waits for idle field control, and writes `quick-save.ffs` beside the numbered
slots. It then returns to the title. **Continue Quick Save** loads that file.
The existing in-memory Resume command remains available separately.

The dedicated file never replaces a numbered slot. A failed write leaves the
previous Quick Save intact and keeps the live game recoverable through pause/
Resume. Loading can be cancelled before the candidate replaces the live game.
The normal atomic checkpoint writer and strict asset/layout/state validation
are reused. No test writes a real player slot.

The original Suspend confirmation and return-to-title behavior are consumed.
The desktop stores deterministic `.ffs` session checkpoints.

## Replay and evidence

New input kinds append after the historical kinds:13 opens the extended menu,
14 acknowledges an owned host request, and15 records an explicit soundtrack
preference after adoption. They add no game ticks. Gameplay settings change
through recorded menu inputs; physical file I/O belongs to the frontend and is
never performed by `StoryReplay`. New fingerprint fields are gated by the
explicit system-menu adoption, preserving historical checksum shapes.

The immutable Oracle authority is
`10d02645de06db1880a7a95488c8aeeff42ece88`; broader gameplay/presentation/menu
pins do not move. The new fixture contains464 original Config states and48
original main-menu selections, with prescribed widget, input, audio and save-
eligibility services listed explicitly. Two independent512-call exports match
exactly, with no NULL hits. Existing VM, map-header and save contracts are
consumed directly. No Oracle or Smith file is modified.

The native frontend proof uses ordinary Win32 keyboard messages in an isolated
test directory. It verifies all three entries, both Save eligibility outcomes,
all seven controls, actor/RNG suspension, cancellation, overwrite protection,
failed-write recovery, title continuation, four complete replay/tamper specimens
and read-only rendering. The archived world source already has a party menu;
ordinary Escape closes that recorded profile before the new menu opens.

```text
python -B tools/menu_system_contract.py
cmake --build build --config Release
ctest --test-dir build -C Release -R "menu_system_contracts|system_menu_frontend" --output-on-failure
ffseraph_narration ../Android/proper_obb --system-menu-test build/menu-system-replay --menu-town-source reports/actor-frequency-arrival-155.ffs --menu-world-source reports/map-name-world-150.ffs
```

All262 Release tests and the full4,580-context battle rerun are required before
sealing. The retained item-reward stop is a separate next batch; actual story
progression remains on hold at the user's request.

## Native saves — 0.1.205

The in-game party menu is the only writer of native `*.ffsave` files
(docs/NATIVE_SAVES.md): Save (still gated by the original eligibility script)
writes `saves/save-N.ffsave` (Debug profile: `saves/debug.ffsave`) and Quick Save
writes `saves/quick-save.ffsave`. The title's **Load Game** lists native saves and
loads them without replaying any input. **F5**/**F6** and the pause menu's
**Save Game**/**Load Game** open the same native slots (H3, 2026-12-15). Old save
states keep their `.ffs` files and names and stay readable from the title's
**Load State** (`slot-N.ffs`, `slot-4-normal.ffs`, Debug `slot-4.ffs`, legacy
`quick-save.ffs`); nothing writes new ones. A save state can be converted by loading it and using the party-menu Save.
