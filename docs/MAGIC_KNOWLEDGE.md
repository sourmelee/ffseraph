# Linked spell knowledge and innate abilities (0.1.10)

IsMagicLearn at Decomp/Functions/libjniproxy_c.c:138681 checks shared and personal
learned bits for IDs below 256. Either bit immediately returns true. Otherwise,
only categories 1..13 follow the linked-spell table recursively. Other categories
return false. IDs 256 and above always return false even though the magic table
contains 512 entries.

The boot loader at line 132951 copies the section between LE pointers +0x28 and
+0x2c. It contains a BE16 count and pairs of BE16 spell/prerequisite IDs. Retail
contains ten pairs: 137->25, 138->26, 139->27, 140->28, 141->5, 142->29,
143->34, 144->37, 145->1, 146->35. Knowledge flows from prerequisite to spell;
it does not write a new learned bit. Pair order and successful short-circuiting
are preserved. A reached unresolved cycle raises Unsupported rather than hanging.
The resolver returns the complete knowledge vector required by collectPassives.

InitMemberAbilitySlot at line 138524 clears the built-in job list and fills it
from six job runtime bytes +0x25..+0x2a. The original job loader maps body 18..23
to these fields; body 17 supplies base slot capacity, body 5..8 supplies flags.
The native jobDefinitions loader now exposes these along with growth fields.
Learned ability IDs below 128, from either shared or personal knowledge, upgrade
matching innate categories when body[17] bit 2 is set and priority is higher.
The scan runs in ascending ID order and replaces all matching lower-priority
entries. It does not insert abilities into empty jobs or fill equipped slots.

The CLI now prints linked_magic_no_shared_probe (additional spells known through
links) and innate_no_shared_probe. Both explicitly assume empty shared knowledge;
they demonstrate original asset inputs, not actual prologue progression state.
No final player stats or active party are claimed.

13 new synthetic and 2 retail checks bring the total to 196 passing checks.
They cover recursive knowledge, categories, bit short-circuits, cycle rejection,
ordered links, ID limits, table bounds and shared/personal innate upgrades.

Next reconstruct AddMemberSlotAbility / SetMemberSlotAbility and capacity changes
so the raw six ability IDs become the actual equipped-slot layout. Then compose
passive collection with explicitly sourced shared state and final equipment effects.
