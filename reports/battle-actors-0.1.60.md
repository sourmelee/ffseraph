# FFSeraph 0.1.60: actor services and real battle scene-entry prefix

Date: 2026-10-06. Started clean at
`efbe0074c9e91cdf65f1c8f1ccc86ede7eaea68b` (0.1.59).
Ending HEAD is the local checkpoint containing this report; resolve using
`git log -1 --format=%H -- reports/battle-actors-0.1.60.md`.
The checkpoint reply records the resolved ending hash. No push performed.

## Live starting and ending boundaries

Starting: real New Game / scheduled **frame 4274 / Map 300 / generation 9 /
game mode 4**, before BattleSceneInit/InitBtl. The user's earlier interactive
stop at frame 3277 reaches the same first-battle request; confirmation timing
changes ticks. No synthetic scene/encounter or replacement field root.

Ending: the same frame/map, **inside BattleSceneInit, immediately before
InitEffectWork(0x23)** (original source line 61441). The original numeric
actor/queue prefix executes once on the existing BattleClass image. The frame
stays fixed because the scene-entry call is suspended at its next missing
service. InitBtl, present party/enemy actor creation and battle play have not
run. All 13 actor present bytes are zero.

Last serviced field request: **frame 4238 / common event 257 / block 11 /
payload 406 / opcode 0x50**. It is not an unexecuted VM packet:

`5001000001000101000201000301000401000501000600`

Resolved operands: `150,0,0,2,31,18,2`. Field current/next modes are
`0x40004`/`0x40100`; game return mode/map are 3/300. No instruction is skipped
or acknowledged without implementation. The next call is an ordinary native
scene effect/resource service, not a new Opus semantic blocker.

## Native implementation and authority

`battle_actors.h/.cpp` implements:

- Exact numeric partial BTLACT reset from frozen INIT_RANGES / INIT_DEFAULTS.
  Preserve identity/member fields, action aliases and animation blocks; clip
  defaults before preserved bytes +0x507 and +0x633.
- Member-to-actor copy, signed level/resistance fields, adjusted stats, maxima,
  equipment totals and status masks. Serialize portable persistent member
  handles instead of host/ARM addresses.
- Hand selection, dominant unarmed hand, dual-armed byte and original early
  return. Missing/out-of-table item ownership stops explicitly.
- Enemy numeric derivation from monster images, signed masks/model-sub, HP/MP,
  factors and innate flags; one speed draw exactly when max > min.
- Player numbers split before/after ability/model/palette service calls;
  poison timer and hand setup follow those services. The services are not
  silently acknowledged. Enemy model/position/start-status work is separate.
- CalcMyTimer, GetCharacterParam and SetUseWeaponParam: wrapping arithmetic,
  boost/side modifiers, masked hand selection and signed per-hand totals.
- BattleSceneInit numeric prefix: return-mode write; source-owned wait/queue
  heads and pointer tables; 13 partial resets and slot IDs 0–12; party/target/
  list/window ranges. Stop before effect work. Animation blocks remain a
  presentation seam; no battle model/animation is currently bound to them.

The host retains its completed prefix/exception. Retrying cannot reset again,
advance field frames or replace persistent records. Whole SceneInit/InitBtl is
not claimed; optional numeric services are ready for later initialization.

Authority stays **FFOracle 0.13.0 /
35d1207868f7ef3b072d0d529b5b08a56b4bdb96**, battle-core dependency 2 and canonical
battle_resolution sections 2, 4 and 8.19. Seven committed actor/derive/status/
magic/physical/helper files form an additive `build/battle-actors-0.13.0`
snapshot. [All source hashes](battle-actors-source-manifest.json).
Original decompile SHA:
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
Scene prefix lines 61342–61440 SHA:
`30ec8b2d84f888aa9caf1adbb5bbc47477374c342231ecb1a3034deb7c60794d`.
[Source ranges](battle-actors-init-source-manifest.json). No new Android binary
execution, FFSmith approximation or duplicate battle research.

## Proven persistent and field state

All 21 persistent member identities/images survive the opening, including
Sol/member 0: Jobless, level 3, HP 71, MP 21, ATK 12, hit 100, Counter ability 5,
equipment `20,0,0,315,0`, commands Attack/Item/Defend/Change. Formation stays
150 / script 1000 / enemy 48 at (140,116), flags 0, encounter/start flags 10/26,
Auto off, no party override. BC+0x8bb0 now contains return mode 3. All 13 slot
identities and reset defaults are installed; no actor is present.

Actual 640 item / 512 magic / 645 monster definitions retain their owners.
Enemy 48's definition is level 2 / HP 43. A separate retail numeric test derives
Sol from his actual member (hand 20, type 2) and enemy 48 to HP 43 / MP 5.
Those test images are not installed as live battle actors or claimed as InitBtl.

Map 300 retains 33 events (7 local, 26 common), four field actors and 65 shadows.
Hidden player 125/member 0 stays tile (1,2), pixel (48,80), layer 0, direction 0.
The other actors retain tiles (13,24), (13,1), (14,24). Resources 111/112 retain
images 1/2, palette 0 and one reference each. Wallets stay `[300,0]`, item 418
stock is zero and localized names remain 21. Banks 0:10/11/12 = 1/2/0, 0:13 = 1,
caller 0:60 = 5. The consumed launcher record is dropped; the caller/event
system remains retained until eventual reload. Field release/init/map-select,
VM/scheduler, resource ownership and movement are unchanged.

## Validation and count discipline

Release build and **45/45 CTest targets pass**, 215.52 seconds. Retail checks:
327 core, 302 field, 62 walking, 792 collision and 553 actor checks; zero
failures. These are separate totals, not a combined unique gameplay count.

Existing original ARM records `cparam` 8 and `weapon` 8 now execute natively
with unchanged expectations. Returns, RNG counts and complete actor/member/
BattleClass images agree. Count these 16 once in battle conformance:
**2,345 passing / 0 failures / 1,692 pending**, up from 2,329 / 0 / 1,708.
All 150 whole-action records remain pending.

Separately execute **396 frozen model/source projections** and one grouped
retail/guard case. Compare complete changed/unchanged images: 72 resets; 64
each member, hands, enemy, player and parameter cases; four source-composed
SceneInit prefixes. Parameter cases contain multiple queries, not additional
counted cases. Player ability/model/palette calls retain the frozen reference
model's isolated scope. These are not new ARM vectors or whole lifecycle proof.
Projection SHA:
`61c89eafbf07ba58501c944229cde729b72f81cb6887341c992716070f63c9a3`.

Field stays **920 / 0 / 3,085**, 17 lossless transports. Prior state-intake and
effect totals remain separate. No new FFOracle vector family imported. All
three import manifests match the previous checkpoint; audit verifies **169
frozen file/asset/source-range hash checks**. `git diff --check` passes. The
native preview executes/renders the actual opening to the new boundary; its
saved screenshot was visually inspected. It still explains that battle scene
setup is unfinished; playable battle and audio remain pending.

The first full run found one presentation test asserting the old boundary text.
After updating it, all targets/retail checks passed. Focused checks caught a
member-to-actor field-placement error and optional-metadata adapter assumption;
both were corrected before final validation. No expected output changed.

## Frozen fixture hashes

| fixture | SHA-256 |
|---|---|
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

Starting sibling HEAD: `698d16473eed6fef30ff60bbac6de0c442046d16`, clean.
Final audit observation: `0f546ce17825b554aa3aba4f0f9479b31c6a667b`, clean and
excluded from intake. Authority remains 35d1207; newer expectations are not
consumed. FFOracle/FFSmith are not edited or committed. Opening executable SHA:
`7ea7ae2cfc970597f34eb2226167eb0ed7808c6625dd75364cc9cc913f108e2d`.
[Complete frozen audit](battle-actors-fixtures.json).

## Reproduction, files and next task

From FFSeraph, with existing frozen snapshots:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_actor_tests.exe build/oracle tests/fixtures/battle_actor_model.fov ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle | Set-Content -Encoding utf8 build/battle-actors-battle-inventory.log
./build/Release/seraph_event_oracle_tests.exe build/event-oracle | Set-Content -Encoding utf8 build/battle-actors-field-inventory.log
python -B tools/verify_battle_actors.py
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-actors-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
git -c core.safecrlf=false diff --check
```

The audit also reads focused output in build/battle-actors-contract-tests.log
and live output in build/battle-actors-lifecycle.log; capture those commands
there before auditing. The model export tool reproducibly extracts the committed
sources and regenerates the FFSeraph test fixture. Normal tests use the committed
fixture; they never regenerate FFOracle expectations.

Runtime: battle_actors.h/.cpp, field_story.h/.cpp entry latch, main/narration
version banners and stop text. Tests: actor replay/tests/model fixture, oracle
inventory, lifecycle and story render/presentation boundaries. CMake adds one
target inside the existing oracle-test option. Tools: frozen model export and
audit. Documentation: HANDOFF, PROGRESS, CHANGELOG, README, CONFORMANCE,
reconciliation, narration, state, members and BATTLE_ACTORS. Reports contain
build/inventory/focused/lifecycle/hash/preview/stop logs, screenshot, manifests
and GitHub Desktop comment. `git show --stat` gives the exact file inventory.

Next: ordinary implementation of InitEffectWork(0x23) and remaining original
BattleSceneInit resource/window ownership, then InitBtl player/enemy models,
statuses, formation script, initiative and ATB in contract order. No new Opus
question. Do not acknowledge missing phases, fabricate actors or consume the
150 action vectors yet. The later field return must execute init_reload and
rebuild all event roots; no pre-battle script survives.
