# FFSeraph next-session handoff

Updated 2026-09-20.

The user explicitly prefers a proper native PC reconstruction from decompilation,
not an Android binary compatibility layer and not FF5-engine injection. They
authorized storing this work in FFSeraph. Preserve the existing Toolkit/FFSmith.

Read README.md, docs/BATTLE_SCRIPT.md and docs/ROADMAP.md first. The original
root CLAUDE.md maintenance requirements apply to changes in Python/ or Engine/;
this first milestone changed neither. FFSeraph is versioned independently.

State: FFSeraph 0.1.15 builds natively; 196 synthetic + 46 retail checks pass (242).
Latest visual result: native original sequence playback for enemy 48, bank0
entry2 of btlanm_sp. Sequence13 defaults to four 4-tick keys, frames12/13/12/14,
loop [0,16), local offsets -24/-24 and horizontal flip1. Left/Right browse18
sequences, Space pauses, N single-steps. ~30 ticks/s preview timer is provisional.
Native parser retains all key parts and supports original loop-limit semantics.
Preview only renders white, zero-rotation parts with flips0..3; other transforms
and out-of-sheet frames display an explicit blocked label. No silent cropping.
Snapshot supports --tick N. Tick0/4/12 PNGs in reports visually inspected; window
controls still not manually exercised. Read docs/NATIVE_PREVIEW.md.
Next visual step: original formation placement and caller-selected animation IDs,
then recover controller update cadence. Global position/scale/background choice
remain diagnostic. No playable battle yet. Older Next notes below are historical.
Current next step: read docs/INITIAL_STATE.md. initial_state.cpp connects slots,
innate/learned knowledge, passive effects and partial stats. New CLI mode
--inspect-initial-state assembles all 21 characters under explicit zero mastery,
base capacity and empty shared masks; 20 numeric results, character 13 blocks
on passive 102's eighth stat bit. Expected CLI exit 2; reports/initial-state.txt.
Next recover that field, remaining equipment/modifier processing and final caps;
actual prologue roster remains absent. Older "Next" notes below are historical.
New: ability_slots.cpp reconstructs set/add allocation with six-cell boundary,
negative continuations and original overlapping insertion. CLI shows initial
slots under base job capacity. Read docs/ABILITY_SLOTS.md. Next compose a scoped
initial passive snapshot from innate abilities, allocated slots and resolved
magic, then finish remaining equipment effects and actual party-state provenance.
New: magic_knowledge.cpp resolves original ten linked-spell mappings and detects
reached cycles. jobDefinitions exposes flags, base slots and innate IDs;
innateJobAbilities refreshes/upgrades the job list. See MAGIC_KNOWLEDGE.md.
Next: equipped-slot allocation (AddMemberSlotAbility/SetMemberSlotAbility), real
shared-state provenance and remaining equipment effects. CLI knowledge/innate
probes explicitly assume empty shared state.
New: collectPassives traverses original candidate sources from explicit snapshots;
magicCategories loads 512 entries. IsMagicLearn also follows linked spells, so
raw learned bitsets cannot stand in for resolved spell knowledge. See PASSIVES.md.
Next trace linked-spell loading at c:132956 and job/equipped ability initialization.
New: addPassive wrapper applies selection, flags, modifiers and learned command
rank masks using explicit PassiveContext. commandCategoryMasks loads original
command definitions. Read updated docs/PASSIVES.md. Next gather real job/slot/
magic candidates and shared/member context; CLI stat probes still omit passives.
New: passives.cpp reads 113 definitions and implements isolated list selection
and numeric stat bonuses. See docs/PASSIVES.md. selectPassive's bool represents
the decision to apply incoming effects; addPassive now implements those effects
within the recovered bounds. Continue candidate gathering before claiming
integrated player stats.
New: equipment.cpp reads all 640 items and applies the direct attribute subpass
in slot order, clamping after each item. CLI labels it direct_item_probe; no
passive, weapon/defense, or final equipment integration. Read docs/EQUIPMENT.md
for SetMemberPassiveAbility dependency findings and next steps.
New: player_stats.cpp loads level/job growth and computes initial base stats
under explicit zero mastery/permanent boost assumptions. Read docs/PLAYER_STATS.md.
Inspection includes pre-equipment values; no actual player actor created yet.
Next recover SetMemberEquipStatus/passive effects and real opening party state.
New: native chara_set startingData reader and --inspect-start-data CLI. Reads
all 21 records; second 543-byte ability section decoded to learned lists and
bitsets via startingKnowledge. Slot refresh/job callbacks are not implemented.
Read docs/STARTING_PARTY.md for source references, player stat dependencies and
return-mode evidence. Next recover SetJobStatus,
SetMemberStatus and opening field party membership; no guessed player stats.
See the new stat-evidence section: seven attribute bytes are HP/MP plus five
stats, not the Toolkit's STR-first labels. Level/job table load sites documented.
The user ran 0.1.0 successfully on their machine and explicitly requested further work.
`build.ps1 -Retail` reproduces the verification in PowerShell 7 with VS2022.
`build/Release/ffseraph.exe ../Android/proper_obb 150 --enemy-only-fixture`
now executes six actual instructions and finishes the frame (exit 0).
`--enemy-hp 12` is an explicit damaged-state fixture: it takes the original
below-30% branch, sets control bit 8, requests phase 6 and stops (exit 4).
Add `--run-end-sequence` to drain the script continuation and advance the isolated
end-phase/fade/wait driver to scene 4 cleanup (exit 5). No full battle/game yet.

New: EndBattle party persistence is implemented as a separate snapshot API in
src/battle_cleanup.cpp; read docs/BATTLE_CLEANUP.md. Verified recovery arithmetic
and status writes against named ARM EndBattle symbol; saved complete disassembly.
No real-party state or resource services are fabricated; CLI behavior unchanged.
Next: recover remaining EndBattle cleanup/field return and the actual prologue
party state; then integrate frame/action scheduling. Read ACTOR_PARAMETERS.md.
Parameter 9 is HP percentage, verified from ARM jump table. Enemy 48 has original
level 2, HP43/MP5 from boot_data. No fake damage routine was added: 12 HP is an
explicit test override. Initial monster status effects remain blocked. The
enemy-only roster is not the original party. Phase 6 is BattleScaduleEnd, not
BattleScaduleLose. Keep cleanup, rewards and field return explicitly incomplete.
Party writeback is now reconstructed independently, but complete cleanup is absent.
The full action-priority scheduler is absent; the end driver assumes no other
actions and an idle fade. Timer/fade primitives follow source update ordering.

Resolved: GetBuffToWord is signed (ldrsb + bfi), verified from the supplied binary.
Backward branches now work. Hook entry modes are still not implemented.
Decompiler address = ELF VA + 0x100000, verified using four named function symbols.
The initial naive direct-offset lookup read code instead of the jump table;
corrected before implementation. Do not repeat it. Binary provenance and full
113-entry parameter dispatch map are saved in reports/binary-audit.json.

The original RNG wrapper now has a concrete lead: GetRand -> srand/rand with
lazy clock-derived seed. See ledger. Do not equate Android libc rand with MSVC
rand or claim exact RNG reproduction yet.

Build gotcha solved locally: inherited Path/PATH duplicate keys break MSBuild;
build.ps1 sanitizes only child environment key casing. No global settings changed.
MSVC exception unwinding is explicitly enabled via PUBLIC /EHsc on seraph_core,
propagating to CLI/tests; the current build has no compiler warnings.
