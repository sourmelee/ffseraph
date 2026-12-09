# The last event-op owners and the six unused native ops, 0.1.309

0.1.308 dispatched the nine retail stoppers, but four of them still stopped
at a later owner (`pending_owners`). The owner approved finishing those four
and running the six MoveScript ops that no retail script uses. FieldMachine
now dispatches 95 opcodes, and `ffseraph --field-capabilities` reports an
empty `pending_owners` map. The key stays in the manifest so consumers such
as FFArchitect keep parsing it.

`c:` lines refer to `Decomp/FFV_FFD_compare/libjniproxy.so_new.c`.

## The four former pending owners

| op | owner | behaviour | confidence and evidence |
|---|---|---|---|
| 0x16 | `MenuInit(7)` | The menu opens on the Formation screen (+0xc/+0x10/+0x14 = 7, `InitMenuMode(7, …)`). Leaving Formation shows the main menu, and cancelling there closes it. A script-opened menu offers every screen FFSeraph owns. | HIGH for the entry and exit: MenuInit, FormationFunc and MenuSelectFunc. The menu contents use the existing Formation model. |
| 0x54 | field end | This is not "WaitBattle". SetNextMode(0x100000) enters ModeEnd: modes 0x100000, 0x100002 and 0x100003 move to 0x101000. That mode calls `SetWipe(scene[prev & 0xffff], 0, 0)` with the table {1, 1, 1, 2} (DAT 0x6f3c8), so op 0x54 ends in TitleScene. Failed connects (0x51000 with no 0xb) take the same path. | HIGH: c:140681 and the ModeEnd case. The 16-frame wipe is presentation. Main function 2 (from a mode ending in …02) is refused. |
| 0x55 | `StartSaveScene(5)` | Clear save: system message 0x1a3 (with `<usm0>` replaced by 0x219 + story) asks whether to save. Yes opens the slot list. Cancelling the list asks 0x1a4 ("Return to the title screen without saving?"): yes goes to the title, no asks 0x1a3 again. A save ends the scene, and the script's following op 0x54 then ends the field. | HIGH for the states and messages (SaveSceneExec states 0x32 and 0x34). Saving uses the host save page; the result comes back through the journal input `clearSaveResult`. |
| 0xaa | `MenuInit(0x10)` | The World Map screen. See the next section. | HIGH for the records, list order and view arithmetic. MEDIUM for the desktop key mapping, which replaces touch. |

### World Map (op 0xaa)

* SetWorldMapParam (c:176009) visits the local events (FieldClass+0xf3d8) in
  order. It keeps appearing events whose header byte 0x2f is not 0, in
  0x20-byte records at MenuClass+0xc40:
  * +0x04 kind is byte 0x2f: 2 is a town, 3 is a dungeon.
  * +0x08 is the name, story message word 0x30.
  * +0x0c/+0x10 are the cell from GetEventPosition: bytes 2/3 for an area
    event, otherwise the character's after-position.
  * +0x14/+0x18 are bytes 4/5 for an area event, otherwise 1 × 1.
  * +0x1c is the sort word 0x32.
  * +0xc50/+0xc54 are the map size (FieldClass+0xdc18). The texture is
    `sys_etc_img0_0`.
* The buttons are system messages 0x1ea "Town" at (388, 2, 126, 40) and 0x1eb
  "Dungeon" at (514, 2, 126, 40). The window is at (388, 44, 252, 292) and
  the list at (388, 44, 216, 292). The scroll bar is at x 608, and the 0x1b8
  button at (512, 344, 128, 40).
* CreateWorldMapPlaceList(tab) (c:195306) keeps the records of kind 2 (tab 0)
  or 3 (tab 1). It sorts them with keys `record | order << 8` in
  GameClass+0x185c0. The keys are unique, so QuickSort gives plain ascending
  order. The names come from `GetMessageData(0, id)`. A new list keeps the
  previous highlighted item (MEDIUM: the item is clamped to the new list).
* ExecWorldMap (c:182475):
  * Back (0x400000) closes the screen with SE 1.
  * List event 2 centres the item. The target is
    `clamp(view + (192 − (view + (fw·cell + 18)·scale)), 384 − 384·zoom, 0)`,
    where `fw = (texture − 36) / map size` and `scale = 384 / texture · zoom`.
  * Zoom is clamped to 1.0..3.5.
  * Each frame the view moves toward the target by MoveValue, with a step of
    `clamp(|Δ|·0.25, 8, 32) · zoom`. The vertical step measures Δ from the
    horizontal target (+0xc68). FFSeraph keeps this quirk.
* DrawWorldMap (c:193701):
  * The place markers are 2·zoom squares, coloured from field constants
    0xbf + kind·3.
  * The highlighted place blinks with `(frame/8) % 4 < 3` and has animated
    icon 1.
  * Vehicles 1 and 2 are drawn when their enable byte 0x128+i, flag
    0x126+i and shown character (event 0x127+i) hold. Their icons are 167
    and 166 (DAT 0x41a0a0 = {−1, 167, 166, −1, −1}) and blink with
    `(frame/6) % 4 < 2`.
  * The player icon is 0xa5 and blinks with `< 3`.

Desktop key mapping (MEDIUM; the original is touch-only apart from Back):

| key | action |
|---|---|
| Left / Right | press the Town / Dungeon button |
| Up / Down | move the highlighted item and centre it (list event 2) |
| Enter | centre the highlighted item again |
| Q / E | zoom out / in by 0.5 about the view centre. This replaces the pinch. |
| Esc / Backspace | close |

The host draws the texture at an integer nearest-neighbour scale chosen from
the zoom. The view centre stays on the map point that the original's scale of
0.75·zoom would place there. Icons 0xa5, 166, 167 and the animated icon 1 are
drawn as squares and an outline, because FFSeraph does not yet draw the icon
atlas (LOW, presentation only).

## The six unused native ops

| op | name | behaviour | confidence |
|---|---|---|---|
| 0x06 | script timer | Mask byte 4 and words 5/7 give the state and the time: `ticks = sec·15 + min·900`. The flags follow the FFOracle model. MoveTimer runs after the screen shake each frame. The appear condition (header bytes 34..39) and GetReferenceEtc type 0 indices 0..2 read it. Indices 3..5 (play time) remain a boundary. | HIGH: 14 ARM `vmop` records |
| 0x1a | SetCharaAppearance | Words 2/4/6 under mask byte 1 set the member's +0xb6/+0xb9. The control member is then reinitialised when the member is the one in control. | HIGH: c and the FFOracle model |
| 0x29 | StopPaletteChange | `ChangeOriginalPalette` is empty on Android: the op only selects targets. | HIGH |
| 0x52 | ReadString | The operands are skipped. The op has no effect. | HIGH |
| 0x53 | SetConnectCertify | The connect pause with type 1 and scenario −1. It is not a network check. Offline it gives the ordinary connect result. | HIGH for the request; the result is the owner-approved offline choice |
| 0xab | member +0x58 | Writes a signed word to member +0x58. | HIGH: 14 ARM `pdata` records |

## Persistence

* New checkpoint markers: `ScriptTimer309` (a non-default script timer),
  `ClearSave309` (an open clear-save scene) and `WorldMap309` (an open World
  Map). None exists before these owners run, so earlier fingerprints are
  unchanged.
* The journal input `clearSaveResult` (amount 0 or 1) is appended to the end
  of the input kinds.
* Native saves are refused while the World Map is open. During the clear save
  they are allowed at the location MovePlayer set.

## Validation

Linux GCC 13, Release build of every target:

| test | result |
|---|---|
| `field_owner_ops` (timer, quiet ops, field end mode, World Map records, order, centring, easing, MoveValue) | passed |
| `field_owner_ops_arm_contracts` | all 0.1.308 records, plus 14 0x06 and 14 0xab records, passed |
| `field_capability_manifest` | 95 dispatched; `pending_owners` empty |
| `field_contracts`, `field_scene_effect_contracts` | passed with the timer appearance and reference |
| full CTest without retail data | 188 of 190 passed. `effect_contracts` needs the sibling `libjniproxy.so`, and `battle_presentation_movement` needs other FFOracle commits. Both are environment limits. |
| Windows host | mingw `-fsyntax-only` reports only the existing `Bitmap::Save` overload error |

Still to run on the Windows checkout with the extracted Android data:

* the retail story, replay and native-save suites;
* by hand, the Formation menu from op 0x16, the clear save and title, and the
  World Map.
