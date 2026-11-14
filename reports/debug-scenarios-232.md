# Isolated Debug Scenario setup in 0.1.232

F4 → Set Up Scenario starts from an idle field. Use Left and Right to
adjust values or Enter to type a value. Start Scenario loads a copy of
the current game. F4 → Return to Previous Game parks the scenario.
F4 → Resume Parked Scenario restores it, including a battle in progress,
while the launcher remains open.

The setup accepts a five-slot party edit, job and ability grants,
full HP/MP and status recovery, one item count, gil, a persistent flag
in bank 1–5, a layer-0 map destination and facing, an RNG seed, and a
formation and background from the loaded assets. Maps, member IDs, and
formations use the loaded retail records. The battle starts through the
original field-to-battle handoff.

The Windows frontend test started retail Formation 4 twice with 1,200 gil,
two copies of item 1, flag 1:42, and seed 1234. The live battle-start
fingerprints matched. It parked the battle, restored the original
runtime and then resumed the exact prior battle fingerprint. A second
scenario warped to Map 501 and verified the edited party, recovery and
job/ability grants. Save-file comparisons cover regular and debug slots,
Quick Save, and the regular F4 field checkpoint. Separate scenario field
checkpoints are stored in `saves/debug-tools/scenario-checkpoint.ffsave`.

The parked battle is an in-memory runtime. Field checkpoint files restore
through native map load. Work still pending includes a durable mid-battle
format with exact action, scheduler, script, and presentation continuation.
No campaign save or learned-ability admission was changed.
