# FFSeraph0.1.59: actual New Game members and native numeric derivation

Date:2026-10-06. Starting tree clean at
`86d7394eb334dc6e5759a4357b79a5af5954d71d` (0.1.58).
Ending HEAD is the local checkpoint containing this report; resolve with
`git log -1 --format=%H -- reports/battle-members-0.1.59.md`.
The checkpoint reply records the resolved ending hash. No push performed.

## Live starting boundary

The user's completed interactive opening is confirmed by its saved stop report:
**3277 / Map300 / generation9 / game mode4**, last field source
**common257 / block11 / payload406 / opcode0x50**. It says the opening reached
the first battle and retains the stage before native BattleSceneInit/InitBtl.
[Preserved interactive diagnostic](battle-members-user-stop.txt).
Interactive confirmation timing differs from the reproducible scheduled route;
3277 and4274 identify the same gameplay boundary, not different destinations.
The retained request is already serviced; it is not a pending VM opcode.

No synthetic scene, probe party, PC skip or battle acknowledgement is used.
This milestone closes persistent New Game member initialization and numeric
derivation before attempting battle actors.

## Frozen authority and implementation

Authority remains **FFOracle0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96**,
the frozen contract_ffseraph_battle_core.md dependency2,
battle_resolution section4 and job_progression sections2,6–8. Five model/helper
files are extracted from that exact committed checkpoint:
ffd/jobs/progression.py, ffd/jobs/derive.py, ffd/battle/derive.py,
ffd/battle/cint.py and tools/job_oracle.py.
[Exact model hashes](battle-members-source-manifest.json).
They explain the existing vectors; no Android binary execution, new research,
FFSmith approximation or sandbox party is consumed.

Native BattleMemberTables reads full job learning and AP flags, retaining the
existing conformant level/ability/command-category/linked-magic readers. Job
runtime0x91 flags remain distinct from its equipment-type mask. Native numeric
SetJobStatus scans EXP for level, computes slot capacity and both seven-stat
images with signed widths, wrapping products, fractional job bonuses and caps.
Its equipment callback is the same isolated seam used by FFOracle's60 records;
production connects actual equipment/passive/knowledge owners.

Innate refresh uses the existing learned-category upgrades. Passive selection
reuses the original ordered native code, then populates command-level words,
selected cells, commands and castable-spell bits/counts. Equipment derives full
numeric/hand/stat/resistance/modifier images, including eighth stat mask,
Recollect, signed per-item stats, dominant bare hand, two-hand/dual-wield
scaling and caps. Parameter adjustment above99 is100+(value-100)/2.
The spell path preserves signed command-level words and ARM masked shifts.

The already imported fixtures remain byte-identical. Equipment expect.member
is a changed-byte delta, not a zero-based complete image. The test reconstructs
the expected image from untouched input plus that delta, then compares every
byte, including unchanged inputs and explicit zero writes. It preserves the
fixture's passive/castable callee isolation; production uses the actual owners.
An initial test-adapter error was fixed without altering expected values.

## Persistent initialization and ownership

The existing decompile verifies GameClass's character-index seed,
MEMBER_STATUS::Init, InitGameData and ReadStartData composition, scenario level
bound/caps, last-command sentinels and ordering. The source SHA remains
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
[Six exact source ranges](battle-members-init-source-manifest.json).
Actual chara_set.dat is1603 bytes, SHA
`17a4e01b0fa32683952b504035574616ccc901014ca2c3aefc98e77db11dbba5`.
This is source-verified initialization composition, not whole ReadStartData or
whole InitGameData/InitBtl ARM verification.

New Game builds21 persistent images from original character records, scenario0,
localized system names and actual boot definitions. It initializes only the
source-owned member ranges, seeds index/caps/last-command fields, then follows
the original three passes: starting records with the zero-job-level true path,
extra learned pairs in order and final refresh/full vitals/status0. Learned
abilities each refresh innate/derived state; magic only writes bits until final
refresh. The roster commits after all required decoding/derivation succeeds;
failure preserves the prior owner. Names use bounded strcpy behavior with
bytes after the terminator preserved. Field name preparation and acceptance
update the same persistent member image.

All20 caps per member are3 and levels/AP/JP are0. Heroes0–7 have Jobless and
system word1; guests8–20 retain their fixed jobs and system word2. Jobless learned
mask2 and LoadBootData reward rates100 are connected. Actual Sol/member0:

| field | original native state |
|---|---|
| job / level |1 Jobless /3|
| HP / MP |71/21, current=max|
| attack / hit |12/100|
| equipment |20,0,0,315,0|
| ability cells / capacity |5 Counter,0,0,0,0,0 /4|
| commands |1 Attack,2 Item,3 Defend,4 Change|
| status / command-disable word |0/0|

The real opening preserves all21 member object identities and complete images
through nine map generations/default name acceptance. A separate real-name-menu
test accepts an edited name into the same combat record. A failed invalid-item
new roster retains the old21 records. No BTLACT actor is created.
[Member contract results](battle-members-contract-tests.txt),
[live ownership trace](battle-members-lifecycle.txt), [scope](../docs/BATTLE_MEMBERS.md).

## Live ending boundary and retained provenance

The continuous actual New Game still retains **4274 / Map300 / generation9 /
game mode4 applied / before BattleSceneInit/InitBtl**, field current0x40004/
next0x40100. Last serviced battle request remains **4238 / common257 / block11 /
payload406 / opcode0x50**, packet
`5001000001000101000201000301000401000501000600`, actual work operands
`[150,0,0,2,31,18,2]`. Bank0:13=1 produces encounter flags10/start flags26.

Actual formation150 owns script1000/enemy48 at140,116/flags0/Auto off/no party
override. Active party0/Sol member0, wallets[300,0], bag0/item418 stock0 and
localized names remain owned. Actual tables retain640 items/512 magic/645
monsters; enemy48 remains level2/HP43. New initialized member0 now supplies
the genuine future player-battler state. All13 BTLACT present words remain0.

Map300 still owns33 events (7 local+26 common), four actors and65 shadows.
Hidden player125/member0 is tile1,2/pixels48,80/layer0/direction0/flags0x803.
NPC0 is13,24, NPC1 is13,1, NPC2 is14,24. Resource111 image1/palette0/ref1 and
112 image2/palette0/ref1 remain owned. Banks0:10/11/12=1/2/0 and0:60=caller5
remain intact. Encounter effect6/45 evaluates32 ticks4241–4272 and releases4273,
retaining texture refs and requesting game4/return3/Map300. Common257's current
record is dropped, caller5 retained until reload.

ReleaseProcess/InitInit/MapSelect/event scheduler and presentation timing are
unchanged. No completed battle, reload, field return or audio is claimed. The
updated0.1.59 preview retains its clear first-battle footer. Its native snapshot
uses the same window drawing path through the original opening; it reaches the
same diagnostic with no new presentation stop.
[Preview result](battle-members-preview.txt), [saved stop](battle-members-stop.txt).

## Validation and counts

Release build, **all44 current CTest targets** and existing retail regressions
pass. Retail327 core,302 field,62 walking,792 collision and553 actor checks have
zero failures. Existing4276-call read-only rendering,755 active sentence draws
and grave/knight ordering/pixel checks remain green.
[Complete build/CTest/retail output](battle-members-build.txt).
`git diff --check` and staged checks pass.

174 existing records genuinely move from pending to passing:60 SetJobStatus,
30 InitMemberAbilitySlot,60 Passives and24 equipment. They are counted once in
the existing native inventory, not added again for focused execution. Battle
**2329 passing /0 failed /1708 pending** = BSC2137 + loaders18 + member174.
All150 whole-action vectors remain pending. Field **920 /0 /3085 across17
transports** is unchanged. Effect350 and state-intake936 remain separate.
Two grouped member initialization/retail cases are reported separately; no
unique combined gameplay count is invented.
[Actual battle inventory](battle-members-battle-inventory.txt),
[field inventory](battle-members-field-inventory.txt).

All **159 frozen source/asset hash checks** pass. Allthree lossless transport
manifests match the previous frozen checkpoint; no new family, changed expected
output or opportunistic AI/Fusion/win intake.
[Exact audit](battle-members-fixtures.json), [audit result](battle-members-hash-check.txt).
Read-only newer sibling HEAD/status are recorded there and excluded from intake.
FFOracle/FFSmith are not edited or committed.
Final sibling observation:698d16473eed6fef30ff60bbac6de0c442046d16, clean.
Opening executable SHA-256:
`ecaa51140accc0029e4afa1a696a7fd3350b0ecd177cf8e3b2418dc8ab839842`.

| fixture | SHA-256 |
|---|---|
| battle_oracle_vectors.json |110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae|
| bsc_vm_vectors.json |5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4|
| action_oracle_vectors.json |f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228|
| command_oracle_vectors.json |33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61|
| job_oracle_vectors.json |bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f|
| shop_oracle_vectors.json |dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7|
| effect_keyframe_vectors.json |45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387|
| effect_lifecycle_vectors.json |ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284|

Actual boot_data.dat SHA
`000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d`;
form.bin `1c435448ac9be9142a3f477e5b4a7e161134b723f56db491eb645fbf8a90f3b6`.
Map300, common10000, resources, source ranges and executable SHA are in the audit.

## Reproduction, files and next task

From FFSeraph with the existing frozen snapshots:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_member_tests.exe build/oracle ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle | Set-Content -Encoding utf8 build/battle-members-battle-inventory.log
./build/Release/seraph_event_oracle_tests.exe build/event-oracle | Set-Content -Encoding utf8 build/battle-members-field-inventory.log
python -B tools/verify_battle_members.py
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-members-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
git -c core.safecrlf=false diff --check
```

The audit also reads focused contract output from build/battle-members-contract-tests.log.
Double-click Opening Preview.cmd for interactive input; scheduled snapshots
are test-only. Runtime files: battle_members.h/.cpp, battle_member_equipment.cpp,
battle_state.h, field_story.h/.cpp, field_name.h/.cpp and version banners.
Tests: battle_member_tests.cpp, battle_member_replay.h, native oracle inventory,
field_map_lifecycle_tests.cpp and field_story_render_tests.cpp. CMake connects
the new target to the frozen import dependency and honors the existing option.
Documentation: HANDOFF, README, CHANGELOG, PROGRESS, CONFORMANCE, BATTLE_MEMBERS,
BATTLE_STATE/TABLES, PLAYER_STATS/PASSIVES, NARRATION and reconciliation. Evidence:
this report, source/audit manifests, logs, snapshot and commit-0.1.59.txt.
`git show --stat` supplies the exact committed file inventory.

Next is ordinary native implementation: BTLACT player/enemy/equipment derivation
and remaining InitBtl dependencies from the frozen battle-core handoff. Full
nonzero-level true-path job learned-entry regrant also remains explicit. No new
Opus research question or original-engine ambiguity was discovered. Do not
fabricate party stats or re-research battle mechanics. The eventual field return
must execute init_reload and rebuild events; no old script survives.
