# Player-facing presentation defaults

Audit snapshot: 2026-12-22. Owner decisions from the A26 review (15 December).
Goal: on every platform, the first launch looks and plays like a finished game,
not a debugging workbench.

## Rules that hold everywhere

1. **Whole-number nearest-neighbour scaling** applies to art, text and UI
   windows. The one exception is an opt-in "fill" setting, which is never a
   default.
2. **UI scale matches the game picture.** Dialogue, menus and battle windows
   use the same whole scale as the field. Display keeps a UI-scale option for
   accessibility.
3. **The field is expanded by default.** It fills the screen at the largest
   whole scale and shows more map, symmetric around the original camera.
   - Scripted pans and framing are unchanged.
   - Battles stay framed, at 640x384 or the portrait crop below.
   - UI windows stay inside the 640x384 picture area: the screen's bottom
     edge in an expanded field, never under the touch pad.
4. **Developer mode is off by default**, PC included. Turning it on (in
   Options or with a launcher flag) reveals these:
   - Debug Tools, Stop History, the Story and Battle Inspectors
   - Replay States and the title's Load State
   - F4 and debug notices
5. **Stops are friendly.** If the engine reaches something unfinished, the
   player sees: "Something went wrong. Your game was saved just before this
   point." The two choices are **Continue**, from the last recovery point, and
   **Title**. The technical report is still written quietly.
6. **Control hints follow the input in use** and switch automatically:
   keyboard key names, controller symbols (Xbox, PlayStation or Nintendo) or
   touch names.
7. **Every assist is off by default:** game speed, encounter control, text
   speed, and Seen-scene fast-forward (an Options toggle). When Seen-scene is
   on and available, its badge is a button that can be tapped or clicked.

## Per screen

Since 0.3.2 these come from **Screen fit → Automatic** (see
[PRESENTATION.md](PRESENTATION.md#screen-fit-032)): Expanded on handhelds,
Pixel-perfect crop on TVs and PCs. The table's PC, PS4 and docked Switch rows
therefore crop up to 10% at a whole zoom (1080p: 3×) instead of expanding at
2×; the player can pick Expanded in Display.

| Screen | Field | Battle | Touch pad |
| --- | --- | --- | --- |
| PC, any aspect | Borderless fullscreen on first launch (Alt+Enter toggles a window), expanded at the largest whole scale | Framed, centred | Only after a touch |
| Steam Deck / 16:10 | Expanded | Framed | Only after a touch |
| Switch Lite 1280x720 | 2x, exact | 2x, exact | n/a |
| Vita 960x544 | 1x, expanded | 1x framed | n/a |
| R36S 640x480 | 1x, expanded vertically | 1x framed | n/a |
| PS4 1080p | 2x, expanded | 2x framed | n/a |
| Android landscape (A26: 2340x1080 minus the camera cutout) | 2x, expanded | 2x framed | Smaller pad in the side bars when they fit; otherwise over the expanded field |
| Android portrait (1080 wide) | 2x, cropped to 540 px around the original camera | 2x, cropped to keep every fighter visible | Below the UI band |

## Android layout

**Landscape:**
- The pad sits in the bars beside the game picture. It is measured from the
  drawn scene, not the whole window; build 3 measured the window, so the pad
  never moved.
- II (pause) goes in the top-left corner. The minimap stays top-right.

**Portrait** runs top to bottom:
1. The game picture, at the top of the screen.
2. The UI band:
   - Dialogue re-wraps to the band at 2x.
   - In battle, party status runs across the full width, with commands on
     the left and enemies on the right below it.
3. The pad.

**Taps:**
- Battle commands and targets, field menus and shop rows can be tapped.
- Tap-to-walk is an opt-in assist (not original behaviour).

**Pad:**
- A retro pixel-art pad by default; a minimal translucent style is an option.
- Size (S/M/L), opacity and a left-handed swap are options.
- Vibration is an option: a short tick on every pad press.
- Extra buttons: game speed and dash (held).

**System:** Android's status and navigation bars are hidden (immersive mode).

## Later decisions (15 December, second review)

- **Portrait picture is flush with the top edge.** The camera hole may cover
  a few pixels of map.
- **Portrait band, when free,** shows the location and each active member's HP
  and MP, like a handheld's second screen.
- **Portrait menus get their own 2x layouts** (540 UI pixels wide), menu by
  menu. Until each one exists it shows the 640x384 design at 1x.
- **Landscape dialogue between the pads:** when the pad is over the field,
  the dialogue window narrows to the gap between the D-pad and the buttons and
  re-wraps.
- **B is Cancel/Dash everywhere,** touch included: held in the free field it
  dashes, elsewhere it cancels.
- In portrait, II joins the pad above B (the picture's top-left is game).

## Status (15 December, build 4)

Done in the SDL frontend (Linux, Android, consoles to come): pad measured from
the drawn picture, II placement, portrait picture/band/pad, re-wrapped
dialogue, battle band, status strip, dialogue between the pads, touch dash,
player defaults. `--device-shots` renders a layout check at 2244x1080,
1080x2340, 1280x720, 1920x1080, 960x544 and 640x480.

Not yet: portrait menu layouts, taps on battle commands/targets, menus and
shop rows, tap-to-walk, pad art and options (style, size, opacity,
left-handed, vibration), speed and dash buttons, the tappable Seen-scene
badge, input-following hints for touch in battle ("M Menu").

## Re-flow and space (15 December, third review)

- **Re-flow at a whole scale.** Menus and dialogue use the largest whole scale
  at which the 640x384 design, stretched or squeezed between 0.84x and 1.5x,
  fills the space. Windows and gaps stretch; text and pictures stay whole
  pixels (`reflowUiSpace`, `presentation.h`). Hand-made portrait layouts
  still replace this screen by screen.
- **Portrait: taller field picture.** A free field grows to the band's top
  and shows more map; the band keeps 176 UI pixels. Battles keep 384.
- **Narrow landscape bars:** a full-size pad over the picture, never tiny
  buttons in the bars.
- **Notices are toasts:** about 2.5 seconds near the top, then gone.

## Battle and window fit (16 December)

- **Cropped classic battles lose rows from the top first.** The windows then
  cover the original bottom rows.
- **Classic windows squeeze when a fighter would be covered.** They shrink in
  proportion, bottom edge fixed, at most 20%, and always at a whole scale:
  only window heights and row gaps change, never glyphs or icons.
- **Any tall window gets the portrait layout**, PC included (rotated
  monitors, tall windows).
- **Full-screen menus run edge to edge**, with every border visible.
