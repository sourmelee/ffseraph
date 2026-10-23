# Battle command batch: action ownership (0.1.112)

The agreed batch covers equipment, Change and spell selection, with the preserved
Focus stop included in its dependency inventory. This first slice completes
Change and Focus through their existing command/action return. Equipment and
spell screens keep their explicit boundaries until their full paths are covered.
No command is enabled by discarding an unavailable callee.

## Shared dependency inventory

| Flow | Original ownership and reached chain | Current scope / next work |
| --- | --- | --- |
| Change | Existing command list, native submit/charge/scheduler, ChrActionExec action4, row/base position, three-frame MoveBasePos, nested ResetAction, parent command cleanup. | Implemented in112. Status masks retain a blocked action exactly as the source does. Real front/back/front menu route and save during movement verify the complete return. |
| Focus | Existing command list and script bank1; actor sequence/facing, raw actor parameters219/220, actor flag0x1013, arithmetic/branches, red palette fade, effect4/82, effect wait, reverse fade, status palette, END_ACTION and parent cleanup. | Implemented in112. Native full-program profiles check first use, stale count reset,150/175/200% and cap3; live menu and genuine captured route check real effects/return. Existing physical damage amplification/consumption is reused. |
| Equipment | Item header/list shared navigation; native equipment slot and candidate builders, item ownership/eligibility, derived member stats, battle actor/model/palette updates, commit/cancel and return to item menu. | Still guarded at Equip header/remembered equipment. Inventory and derived-state writes must be handled as one transaction; cover illegal/empty/two-handed candidates and cancellation before enabling the screen. |
| Spells | Category/skill list builders; learned/usable lists, MP and status availability, target flags, commit/cancel, charge, magic action, effects/damage and return. | Still guarded by the spell/category-list path. Begin with the actual party's White Magic records and their downstream execution; do not claim all magic from successful list display. |
| Other command dependencies | Script-selected enemy commands, throw-item effects, additional layer/resource families. | Explicit guards remain. A longer formation4 Focus/Defend route reaches enemy scriptPC4188/opcode101, owner6, at the existing enemy-command branch guard. It is separate from Focus; no default action is supplied. |

## Source and behavioral scope

Original ARM64 binary and decompile hashes are frozen in
[the native trace manifest](../reports/command-actions-arm.json). The retail
script has SHA-256
`2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1`.
The original declared27-entry colour table is copied verbatim and hash pinned.
FFOracle gameplay0.13.0, presentation0.19.0 and the scoped Item reference remain
at their existing exact commits. Neither sibling working tree is consumed.

The actor flag family ports original bank1 word/byte aliases and invalid-selection
rules. Raw actor parameter reads/writes cover200..243; key0 keeps its existing
turn-count meaning. Other parameter setters remain unsupported. Visual handlers
bind real actors, object/model owners, palette controllers and shared EFD pools.
Script effect dispatch preserves frame base/target ownership, hit-only filtering,
target order, signed priority default7, weapon preparation and reverse facing.
The special throw-item resource owner remains guarded.

The new actor animation, effect, palette and wait packets are enabled only when
their owning services are supplied, including the explicit live actor-fields
binding for raw parameters and the expanded flag family. Isolated generic VM callers retain their
previous unsupported outputs. Unsupported native callees keep their exact PC,
opcode, owner and partial work. No timing or RNG is advanced by drawing.

Palette fade event1 and group restoration follow original scheduling, including
delay, zero-duration persistence and reverse progress. Normal restoration's
party selector includes the original extra endpoint. Native GL mode2 uses
SRC_ALPHA/ONE; the desktop raster now draws this additive effect with saturation.
Software pixel rounding/alpha composition, font and window skin remain display
seams rather than claims of original GPU pixel equivalence. Other blend modes
remain explicit boundaries.

## Replay and verification limits

Old Change/action4 and animation/opcode21 saves validate the complete old failed
tick, including its partial fingerprint, using the prior guard. Only then is the
successful journal prefix rebuilt for112. The failed state is never reused as a
successful continuation. Player saves and archived captures are not rewritten.

The native harness records the MoveBasePos seam as3,false, uses sequence9 for
the animation255 sentinel, records effect allocation arguments and status-palette
group routing, and resolves a selected texture. Full Focus-program probes clear
waits between original VM invocations and record visual/ATB calls; they prove
script behavior rather than wall-clock effect timing. Live tests separately use
the actual clocks/resources and verify saves during movement and effect waits.
The captured user Focus route is checked using its actual Windows glyph layout.

The native stack-cap profiles are isolated; the formation4 live test covers one
complete Focus action. A longer run's unrelated enemy guard prevents claiming a
four-use live cap/physical-consumption route in that encounter. The complete
suite still covers existing physical damage, cleanup, battle results and field
return independently. See [the milestone report](../reports/command-actions-0.1.112.md).
