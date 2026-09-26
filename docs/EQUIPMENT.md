# Equipment reconstruction (0.1.6)

Current0.1.19 reconciliation: FFOracle battle_resolution.md and battle/derive.py
now recover the full equipment/member-to-actor pipeline and correct EVA/MDEF
identities. Native direct-attribute probes below are preserved; remaining
equipment integration is implementation work, not an unresolved formula.
The dated next-step guidance is superseded by
[FFORACLE_RECONCILIATION.md](FFORACLE_RECONCILIATION.md).

The native item reader loads the original 640 records. The direct five-attribute
equipment pass is reconstructed independently, with explicit input stats. This
does not implement the full SetMemberEquipStatus routine or final combat stats.

Primary source: Decomp/Functions/libjniproxy_c.c, LoadItemData around 133423,
SetMemberEquipStatus at 138748, SetMemberPassiveAbility at 140397.

Items use boot pointers +0x14/+0x18, signed BE16 count, two byte-length text
fields, then 54 body bytes. Body bytes 36..40 sign-extend into the runtime
item's five attribute bonuses. All body bytes are retained for further work.
This follows the Android loader; deleted-slot sentinel behavior from the Toolkit
is not assumed here. The supplied retail table contains 640 ordinary records.

Direct bonuses run in right-hand, left-hand, head, body, accessory order.
ID zero skips a slot. Each bonus immediately clamps the relevant stat to 1..255;
repeated items apply repeatedly. Saturating once after summing is incorrect:
starting at 250, +20 followed by -20 gives 235, while reverse order gives 250.
This pass does not change HP/MP. Other equipment effects can do so elsewhere.

The CLI shows a separately labeled direct-item probe using base stats without
passives. It is diagnostic, not the engine's full sequence. Item 397 has bonuses
{2,2,2,0,0}; character 0's starting items have zero direct attribute bonuses.

The source first resets modifier fields and calls SetMemberPassiveAbility,
then copies base stats, applies passive flat/percentage effects, and processes
equipment. It subsequently calculates weapon/defense properties and other
modifiers. Those stages remain pending. Passive percentages use a saved base
snapshot, not a growing subtotal; the direct attribute subpass cannot replace them.

SetMemberPassiveAbility adds baseline ability 1, abilities from the member's
job list and equipped slots, and item-provided abilities (item body[6], runtime
+0x09). It also scans ability definitions against learned magic and command
categories. Therefore learned ability IDs alone do not specify active passives.
Next recover AddPassiveAbility and the definition/slot/job inputs, then compose
the stages in original order before claiming final player stats.

Validation: 11 synthetic cases and 2 retail checks added; 137 checks pass.
They cover signed bonuses, bounds, empty/repeated slots, per-slot clamping and
order sensitivity. Item 397 was also compared with the existing Toolkit decode.
