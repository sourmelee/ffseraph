# Live party queries and first battle request - 0.1.53

Authority: frozen FFOracle35d1207/0.13.0 `ffd/field/references.py`, canonical
events.md subsystem references and field_subref200. Native fieldPartyReference
ports GetReferenceParty c121981: identity, player packed position/X/Y/layer/
direction/map, active-party slot/control slot/count, wallet, game25348 words,
learning low bits and memory. Invalid parameters diagnose/return0; missing
required owners refuse. Game25348/learning/memory are explicit providers, not
assumed zero. The live host supplies actual player/map, initial active-party
groups and wallets only. No progression or party mutation is implemented here.

FieldBanks holds a shared query owner, borrowing the persistent actor0 and mapId;
transaction copies and MapSelect keep it. The host callbacks read actual party
groups (GetPartyMemberID136761/GetMemberNum143512/GetControlMemberPos150330) and
wallets (GetMoney137769). They do not synthesize a battle roster.

66 complete frozen party-query records compare return, diagnostic count, null
guard result, every helper name/argument/order and unchanged player data at the
original prescribed game-helper scope. Other134 subref records remain pending;
the full200 family is not promoted. Three grouped native cases cover ownership,
running-common caller queries and the pending battle packet (69 focused cases).

GetReferenceEvent target6/type0/index5 now reads the immediate caller only when
the queried event is the running command's event. Frozen event_refs `_info_slot`
and GetPrevEventInfoID122885 redirect to the root stack; original popped count-1
maps to our included-current vector size-2, clamped to root. Nested calls preserve
the immediate caller, not just root. Other-event stale slots and other scheduler
references remain explicit. Full field_evref300/scheduler conformance is pending.

The actual Map300 root5 calls common257. On4238 it saves player X/Y/layer to
bank0:10/11/12, encounter metadata to13/14 and caller5 to60, runs common263, then
reaches the real battle packet at common257/block11/payload406:
`5001000001000101000201000301000401000501000600`.
Seven signed/indirect operands read actual bank2:0..6:
**150,0,0,2,31,18,2**. The trailing byte remains retained in the raw packet.

Historical0.1.53: opcode50 was a typed pending service; it did not advance PC or prepare battle
owners. Generic acknowledgement refuses. No ScriptEncount flags/drop data,
LoadFormation owner, ModeBattlePause/wipe, InitBtl, action or return/reload is
claimed. This is the first genuine battle instruction reached by the live opening.
The long-range field/battle/field objective is still unfinished.

Eight battle contract/canonical documents are pinned from the same committed
release: [manifest](../reports/battle-core-contract-0.13.0-manifest.json).
0.1.54 [native handover](FIELD_BATTLE_HANDOVER.md) now executes this exact request,
loads formation150 and runs the encounter effect before retaining4274 at native
BattleSceneInit/InitBtl. Party/member/field provenance remains unchanged.
Next consume the battle-core
dependency order; preserve headless simulation and the presentation seam. On
return, init_reload rebuilds events: **no old script resumes**. No new Opus question.

Historical0.1.53 read-only frozen-model inspection of actual form.bin bank0/150 yields Auto-off,
script1000, enemy48 at140,116/flags0 and no party override. This is input provenance,
not a native battle-load claim. Existing `Formation.noEscape` misnames record byte0:
the contract identifies **Auto-off**. Reconcile that before battle ownership;
escape permission comes from the actual encounter operand6 bit0.

[Validation](../reports/first-battle-0.1.53.md),
[hashes](../reports/first-battle-fixtures.json).
