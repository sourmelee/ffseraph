# Persistent New Game combat members (0.1.59)

Current0.1.64 creates the real formation's enemy48 using the same immutable
monster definition; all21 member owners/Sol setup remain intact. No RNG draw.
Retain before InitBtlStatus at4274/Map300. [Enemy ownership](BATTLE_ENEMY_SETUP.md).

Historical0.1.63 reuses the same member in complete live Sol player setup,
including source job image/sub fields, real character/battle-animation ownership,
neutral palette and equipment tail. Appearance reads an immutable member;
all21 member owners survive and battle RNG draws remain0. The live stop is
before SetBtlEnemyParam for enemy48. [Player ownership](BATTLE_PLAYER_MODELS.md).

Historical0.1.62 executes SetJobStatus(false)'s real equipment/passive/magic chain
on the same Sol member owner during [InitBtl](BATTLE_INIT.md), then installs
actor stats/commands. Thirty selectable-list ARM cases join the existing
member cases; battle2,405/0/1,632. No nonzero-level true-path regrant is claimed.

Historical 0.1.61 finishes [native battle scene ownership](BATTLE_SCENE.md), applying
the source command-memory and typed remembered-target resets to these same
persistent member owners. Stats/equipment/knowledge/identity remain unchanged;
live InitBtl party/enemy creation is next. Battle counts remain 2,345 / 0 / 1,692.

Historical 0.1.60 adds [native actor services and real scene-entry prefix](BATTLE_ACTORS.md).
The member initialization below remains valid; its battle boundary/counts are
the historical 0.1.59 checkpoint. Current battle inventory is 2,345 / 0 / 1,692,
and the opening retains inside BattleSceneInit before InitEffectWork(0x23).

The real New Game startup now owns its21 original MEMBER_STATUS records before
the opening begins. This closes the persistent-member dependency of battle
initialization. It does not create BTLACT actors, execute InitBtl or advance past
the retained first-battle boundary.

Authority remains frozen FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96:
battle-core dependency2, battle_resolution section4, job_progression sections2,
6–8, ffd/jobs/progression.py and ffd/battle/derive.py. Five additional model/helper
sources are pinned in [the model manifest](../reports/battle-members-source-manifest.json).
The existing decompile verifies GameClass member identity initialization,
InitGameData, ReadStartData, scenario bounds and initialization ordering.
[Exact source ranges and starting-data hash](../reports/battle-members-init-source-manifest.json).
No FFSmith approximation, sandbox party, new binary execution or duplicate battle
research is used.

## Native ownership

BattlePersistentState retains member images independently of maps and battle
actors. BattleMemberTables owns full job learning/flags alongside the existing
level, passive, command-category and linked-magic readers. The AP flag at job
runtime0x91 is distinct from the job equipment-type mask. These tables come from
actual boot_data.dat; names come from actual localized system messages and
characters/equipment/knowledge from chara_set.dat.

MEMBER_STATUS::Init clears only the source-owned ranges, retaining identity,
names and unrelated words. The New Game composition seeds character indices,
scenario caps3, last-command sentinels, identity/job/side, normalized level/EXP,
character attributes, equipment, six ability cells and appearance/system words.
It follows three original passes: starting records and SetJobStatus(true)'s
zero-job-level path; extra learned pairs in source order; final job/equipment
refresh and full current HP/MP/status0. Each extra learned ability refreshes
innate and derived state; magic writes its bit until the final refresh. The
learned-job mask becomes2 (Jobless). The roster commits only after parsing and
all required derivation succeeds. Other persistent tables/RNG remain owned.

All20 job caps are3; levels/AP/JP start0. Heroes0–7 have system word1 and Jobless;
guests8–20 have their fixed guest jobs and system word2. Actual Sol/member0 starts
level3, HP71/MP21, attack12/hit100, equipment20,0,0,315,0 and Counter ability5
in four available cells. His commands are Attack/Item/Defend/Change. This is
the real persistent record, not a boot sandbox actor. New Game reward rates
are100 from the known LoadBootData contract.

Name preparation and acceptance update the same member name buffer with original
bounded strcpy semantics; bytes after its terminator remain unchanged. Field
text retains its existing owner and behavior.

## Conformance scope

- 60 SetJobStatus records compute EXP-derived level, capacity and both seven-stat
 images, including current-job bonuses and integer/clamp behavior. The downstream
 equipment call is isolated exactly as FFOracle specifies. This is the verified
 false/numeric path, not a claim of whole true-path learned-level regrant.
- 30 InitMemberAbilitySlot records verify innate order and learned-category upgrades.
- 60 Passives records verify selected list, command levels, command order and
 castable spells. Existing native passive flag/modifier code is reused.
- 24 equipment records reconstruct the complete original output image from input
 plus expected changed-byte runs. Every byte is compared, including unchanged
 inputs and explicit zero writes. Passive/castable services retain their original
 isolated fixture scope. Production connects actual passive/knowledge ownership.

Equipment implements eighth ability stat mask handling, snapshot percentage
bonuses, Recollect values, armour/weapon fields, signed per-item stats, modifiers,
dominant unarmed hand, two-hand/dual-wield scaling, hand totals and caps. Above99,
parameter adjustment uses100+(value-100)/2. Magic eligibility preserves signed
command-level words, ARM shift masks, per-category counts and linked knowledge.

These174 previously pending records pass genuinely natively, counted once in
the existing battle inventory:2329 passing/0 failed/1708 pending. All150 whole
actions remain pending; no new fixture family or changed expected output.
Two grouped tests separately cover selective initialization/bounds and real
retail ownership/name updates/failed-roster atomicity. State intake936 and field
920/0/3085 remain separate; no unique combined total is inferred.

## Live integration and next dependency

The full original opening preserves the same21 member object identities and
images through nine map generations and default name acceptance. It retains
4274/Map300/game4 before BattleSceneInit/InitBtl under scheduled inputs. The user's
interactive3277 stop has the same common257/block11/payload406 request. Actual
formation150/script1000/enemy48, Sol's party,300 gil, inventory, Map300 actors,
resources and persistent banks remain owned. No battle actor is initialized and
no field script is skipped. [Validation and reproducible commands](../reports/battle-members-0.1.59.md).

Next is BTLACT player/enemy/equipment derivation and the remaining InitBtl
dependencies from the same frozen contract. Whole SetJobStatus(true) regrant for
nonzero learned job levels, action execution, playable battle, audio and field
return remain pending. This is ordinary native implementation; no new Opus
semantic question. Event roots must be rebuilt during eventual init_reload.
