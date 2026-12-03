# Battle UI and integer scaling

The battle raster uses the original 640×384 canvas. The Windows Adaptive
presenter places the HUD, dialogue and result panels on separate UI canvases.
Those canvases choose a scale based on the client and anchor groups to the
outer viewport. This can change the relative size and placement of the battle
art and UI at the same time. See `computePresentationLayout` and `uiSpace` in
`src/presentation.h`, and `drawAdaptiveGame` in `src/narration_preview.cpp`.
The renderer's Original mode already demonstrates how the native positions
look when rendered through a single transform.

Four captures replay the same historical battle checkpoint at frame 8149,
with debug panels off. The Adaptive column uses the portable installation's
Manual 2× battle zoom, 100% integer HUD and 16:9 aspect settings. The
comparison image is local at `build/heliogabalus-294/battle-ui-comparison.png`.

| Drawable area | Current Adaptive settings | Original one-frame fit |
| --- | --- | --- |
| 1920×1080 | Battle 2× in 1280×768. HUD 2× anchored across 1920×1080. | Battle and HUD 2× together in 1280×768. |
| 1280×720 | Battle 2× with 48 physical pixels of vertical crop. HUD 1× anchored across 1280×720. | Battle and HUD 1× together in 640×384. |

## Proposed battle layout

Add a battle-only setting that uses a single integer-fitted 640×384
frame for battle art, command lists, HP/ATB panels, dialogue, rewards
and their hit targets. Keep the existing independent layout available as
the fullscreen HUD option. Battle input should convert the pointer through
the same transform that draws the hit region. Continue to let full-screen
fades cover the viewport.

The hard 2× threshold is a drawable area of 1280×768. At 1280×720 a full
integer 2× frame cannot fit. A subsequent compact 2× layout can reserve
640×360 logical pixels by trimming 24 pixels of scenery vertically and
keeping the HUD and interactive elements on the same integer grid. Ship
that choice only after verifying that bosses, effects, long dialogues and
menus fit, with fallback to the full-frame layout for unsafe scenes.

Evaluate at 1920×1080 and 1280×720 (16:9), 1280×960 (4:3), and 1280×1024
(5:4), using drawable pixels at 100%, 125% and 150% display scaling. Check
actor and target markers, all command and item list hit regions, five party
rows, story dialogue, victory/rewards, and battle transitions. Compare
against the existing Original renderer and use Android captures when
authoritative positions differ. Keep the underlying battle state and replay
fingerprints invariant across presentation choices.
