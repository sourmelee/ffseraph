# Bottom battle panels (0.1.111)

The battle view now shows the original bottom party and enemy panels. Names use
the persistent member selected by each live actor's member ID. HP, maximum HP,
MP, turn gauge, casting gauge and status fields come from that actor, including
damage that has not yet been written back to the field. Empty native party slots
stay empty; they are not replaced or reordered. The currently selected member
has the original yellow name and a desktop row highlight.

The normal party window is168,275,472,109 and the enemy window is0,275,168,109.
Five native slots divide105 pixels into21-pixel rows. The active member count
parameter also supports smaller parties using the original integer division.
Enemy names/counts follow CalcEnemyGroup's living/absent/special-group rules.
Drawing projects groups locally and never repeats CheckEnemyPosition's actor row
writes. Existing runtime grouping/scheduler calls keep their original ownership.

The gauge frame and status icons use sysanm.dat and the four original sysimg
atlases. The44-pixel gauge interior and its4/2-pixel fill bands come from the
native drawing routine, not an approximate percentage bar. Turn/casting values,
readiness, Haste/Slow colours, status expiry blink, Doom language variant and
element priority use original fields and precedence. Target mode expands the
party panel to the full640-pixel width and adds ailment icons/status text. It
omits the turn gauge, matching DrawPlayerParamWindowTargetMode.

Visibility follows BattleDraw: ordinary commands show party/enemy data; target
selection shows the full party panel; Item/skill/equipment information replaces
it. The existing Item description window remains in charge of that path. Bottom
message and unsupported skill/equipment execution boundaries remain explicit.
Results draw over the panel at their existing lifecycle point. No gameplay,
command availability, targeting, timing, inventory or reward logic changes.

The framed blue windows, selection highlight, Segoe UI font and rasterization
remain desktop presentation choices. Icon source rectangles, panel coordinates,
values, colours and draw order are independently checked against native ARM64
traces; this is not a claim of Android font/GL pixel parity. The complete640x384
image still scales with integer-only nearest-neighbor sampling.

The Focus screenshot is preserved with the matching automatic before/failed
checkpoints, metadata and diagnostic in
[the0.1.110 archive](../reports/user-stops-0.1.110/index.json). Both replay the
real7168/Map1/gen13/formation3 stop at scriptPC144777/opcode21/owner3/selected3.
The opcode selects an actor animation/model flag; implementing that behavior is
separate from this UI milestone. Focus still stops there.

The developer snapshot path now accepts either the existing fixed-width10 test
layout or the exact current desktop glyph-width fingerprint. It verifies the
whole checkpoint through StoryReplay before drawing; incompatible layouts still
fail. Save compatibility adds0.1.110 without changing gameplay fingerprints or
the original retained errors. Capture/player save files are never rewritten.

[Validation and hashes](../reports/battle-hud-0.1.111.md).
