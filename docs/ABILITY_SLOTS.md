# Equipped ability allocation (0.1.11)

SetMemberSlotAbility (Decomp/Functions/libjniproxy_c.c around 136050) and
AddMemberSlotAbility (140258) now have native counterparts. The recovered member
layout has six signed-word cells at +0x304 and capacity at +0x302. Ability cost
is passive definition body[0]. Capacity is an explicit input, not inferred from
how many initial IDs happen to exist.

A multi-slot ability stores its positive ID at the head and -1, -2, etc. in
following cells. Writing over any occupied cell clears its owning head and all
following negative cells before inserting the new ability. Replacement can thus
clear cells outside the new span. The append routine finds the first empty head
position that fits the cost, NOT an entirely empty span: existing overlapping
abilities are cleared by the same replacement logic. Tests cover that distinction.

The explicit setter rejects negative positions/nonpositive ability IDs. The
append routine's zero-ID behavior differs: after finding space, it returns true
without writing. A positive zero-cost ability still writes its head cell.
Out-of-array zero-cost writes, malformed continuation owners, negative table IDs
and capacities beyond six are blocked explicitly. Unsupported replacements are
atomic. These checks protect malformed inputs without changing the normal paths.

The CLI now shows slots_base_capacity_probe: six original initial IDs inserted
in order using the job's base capacity. Character 0 gives {5,0,0,0}, capacity 4.
This assumes initial zero mastery; the full capacity computation can grant
additional slots through job/mastery rules and remains a separate dependency.
No final combat state is claimed.

Validation: 14 synthetic plus 1 retail check added; all 211 checks pass. Native
inspection also completed for all 21 character records. Next connect this
allocation and resolved spell knowledge to a clearly scoped initial passive
snapshot, then recover remaining equipment effects and real prologue party state.
