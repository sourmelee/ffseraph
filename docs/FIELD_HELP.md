# Native Help dialog — 0.1.89

Continuation 0.1.90: native map zoom now executes, and both routes retain a
later member/equipment reference in common 281/block 2/payload 18943, at the
same frames 7852/8212. The pending original fade/view transition are preserved.
[Zoom scope](FIELD_MAP_ZOOM.md), [validation](../reports/map-zoom-0.1.90.md).
The earlier checkpoint notes below retain their historical scope.

## Authority and ownership

This milestone uses the existing FFOracle 0.13.0 event/scene contract and the
original SetHelpDialog, HelpFunc, MenuFunc and LoadHelp code. No newer FFOracle
model or fixture is imported. Exact source, binary, helper, retail inputs and
new ARM fixture hashes are in [the input manifest](../reports/help-dialog-fixtures.json)
and [the ARM report](../reports/field-help-arm.json).

Opcode 0x76 reads [flag, column, page] as unsigned bytes, normalizes flag to bool
and calls SetHelpDialog(column,page,flag). Native dispatch preflights the catalog
and active-menu ownership before committing the script PC, then sets wait kind
0x14, mode 0x30004 and extra 1. Generic completion refuses this packet. A missing
catalog, invalid column/page or already-owned menu remains an explicit boundary.

The catalog reads system_message.msd section 3 in the selected language and its
section-14 signed column ranges. LoadHelp trims trailing empty records, retains
interior blank lines and owns the original final empty sentinel. The title is
separate from body lines; GetHelpTotalLineCount includes that sentinel. Page
count is (total lines + 16)/17. The retail English table has 15 columns; How to
Play has 31 body/sentinel entries and two logical pages.

SetHelpDialog initializes current/requested help states, column, page, return -1,
topStart and top index exactly. Top-start enters column selection, while the
actual packet enters page state 2 directly. HelpFunc adopts a requested state,
resets page on that transition and requests the original widget reset. Confirm,
Back, page direction, list movement and widget-selection branches use original
key masks and sound 1. Confirm on the last logical page closes a direct dialog;
Back closes it immediately. Top-start returns from the page to its column list.
The privacy column requires an external-link provider. Config-parent return and
HelpFunc's config start state remain unsupported rather than inventing a parent.

## Pause, completion and PC presentation

The existing field mode table maps 0x30004 to MenuClass mode 11. Seven pause
frames precede its MenuInit; MenuFunc preserves the original five-frame opening
and closing tests, including the opening counter's double increment. Active
menu ticks replace field simulation. Closing then uses the existing 0x31000 end
path: original flag, non-consuming trigger 0x20, control-member refresh and main
mode request. The waiting root resumes only on that protocol.

The PC preview draws the original help title/body and interior blank lines on
an owned panel, using the original 640x384 viewport, window/scissor geometry and
24-pixel body spacing. Up/Down and wheel scrolling adapt the original touch
scroll owner; Enter/Space and Backspace feed native menu actions. Left/Right
retain native logical page changes. A page counter makes that state visible.
As in DrawHelpPage, drawing reads contiguous page-0 lines at the scroll offset:
logical page selection does not replace the body text. Repainting never ticks
field owners. Android texture/widget/background/font parity, touch inertia,
link launch and parent-menu integration are not claimed.

## Evidence and live continuation

512 original ARM records compare SetHelpDialog (64), HelpFunc (256) and MenuFunc
(192), exact scalar help state, stage/timer/frame wrapping, return, sound and
soft reservations and widget-reset counts. Original key/read/sound routines
execute natively. ResetWidget, inert MoveWidget and diagnostic printf are
prescribed seams. Every original call has a clean NULL guard. This is separate
source-derived evidence, not a new FFOracle vector family or Android UI proof.
One native group checks actual catalog content/trimming, scroll bounds, open/
close timing, service/wait ownership, malformed packets/ranges and boundaries.
Thirteen unchanged field_dialog Help operand projections are compared separately;
the full family remains pending.

Both New Game regressions keep their earlier combat/return/reload/heal/join
assertions, verify the exact Help packet at 7617/7977, freeze field/member/RNG
owners during the menu, then follow the retained root into real Map 1. Their
next unexecuted packet is common 261/block 18/payload 2646, 7240000000, map zoom,
at frames 7852/8212. No event or destination scene is synthesized.
