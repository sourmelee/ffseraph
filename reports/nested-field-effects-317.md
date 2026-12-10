# Nested field effects and Map 1211

Automatic stops #896 and #897 captured the same retail opcode 0x25 at story
bank 9, Map 1211, event 2, block 55. The field reported an unavailable effect
binding for 6/40. Both endpoints are absolute screen positions. The record
combines a filled rectangle, three animation layers, and five children using
effect 4/289. Two animation layers use the same monster image reference.

The field now validates the nested layer tree for coordinate-bound animation
and draws it with the original parent transform. Bank 5's second image-list
halfword selects a monster below `0x200` or a character at or above `0x200`.
The reference goes through the existing character and monster texture owner.
Controller teardown accounts for both the parent and its allocated children.
An explicit historical replay to the old binding stop retains that stop.

The [ARM audit](../tools/audit_nested_field_effect_arm.py) reads the retail
event and the hash-pinned ELF and archives. ARM uses two endpoint objects,
one active root, five child controllers and 38 animation controllers for
the 164 ticks before explicit removal. It requests texture key `0x0500005c`
twice and 36 ordinary effect texture references. The field emits `(16, 0)`
once, on the first frame. Explicit removal frees all controllers and both
objects. The probe checks ARM lifecycle and draw calls. FFOracle's current
Python lifecycle model stops at bank 5, so the bank-5 check uses ARM directly.

The retail scan found 447 variant-zero coordinate effect packets in the
visited map event tables. Four other animated families have the same nested
structure across 14 effect and map combinations, including 4/23, 4/127,
4/158 and 4/199. The screen-animation tests exercise their binding, drawing
and automatic release. Map 1211 also exercises explicit removal and scene
teardown while the effect is still active.

Both automatic-stop prefixes restored from their original desktop suspend
saves using the portable Android import. Stop #897 advanced from frame
1740721 to 1740766 and the field renderer completed a frame. Stop #896
advanced from frame 1740820 to 1741080 and drew the subsequent battle after
its initial fade. Verification ends during the battle intro. The existing
stop bundles and numbered saves retain their file hashes.

The contract runs are `field_effect_attachment_contracts`,
`field_effect_attachment_render`, `field_effect_screen_animation` and
`field_effect_screen_animation_mobile`. The two screen runs exercise all five
effect IDs using retail data from their respective asset sets.
