# FFSeraph 0.1.61 — real BattleSceneInit ownership

2026-10-06. Starting HEAD: `f8df79d898640fbf652eb28d26ef831a3badc180`, clean.
Ending HEAD is the local commit containing this report, reproducibly obtained
with `git log -1 --format=%H -- reports/battle-scene-0.1.61.md`; the final chat
also records it. No push. FFOracle and FFSmith are not modified or committed.

## Starting and ending live boundary

Start: frame **4274**, Map **300**, generation **9**, game mode **4**, inside
the retained BattleSceneInit call **before InitEffectWork(0x23)**, decompile
line **61441**. The 0.1.60 actor/queue prefix had executed on the same image.

End: the real opening **finishes BattleSceneInit** and stops **before the first
BattleScene frame / InitBtl** (BattleScene's source case 0 calls it at line
62662). Frame/map/generation/game mode remain **4274/300/9/4** because this is
progress within scene entry. No battle frame, InitBtl, outcome or field return
is acknowledged. All 13 BTLACT present bytes are zero. The user's interactive
3277 boundary and the scheduled 4274 trace identify the same encounter request;
confirmation timing changes ticks.

The last field source remains frame **4238**, common **257**, block **11**,
payload **406**, opcode **0x50**, bytes
`5001000001000101000201000301000401000501000600`, resolved operands
**[150,0,0,2,31,18,2]**. The field packet is already serviced. The unsupported
boundary is now a native battle initialization service, not a skipped opcode.

## Native systems implemented

Preserve and reuse the actor/queue prefix. New `battle_scene.h/.cpp` continues
the original scene setup in source order:

- Release shared MtxTextureManager slots **35–511**, inclusive/clamped. Drop
  actual native image payloads and reset texture color/reference work. Preserve
  slots 0–34, separate PaletteCtrl state and old field registry keys/bindings.
- Rebuild the same animation/object/effect/particle allocator ownership at
  **1024/32/256/512**, with original descending free-list order. Release native
  controller payload ownership, effect texture keys and used lists. Preserve
  field records and borrowed actor associations; this is manager initialization,
  not another field reset. Controller representations use the native presentation
  seam and are not ARM-addressed Mtx memory images.
- Reset exact command-ID, enable, sublist, script-record, battle-flag, hook,
  input/screen and scene scalar spans. Preserve encounter/start/formation words,
  Auto, return mode, background/palette/BGM and unrelated image bytes.
- Acquire actual **bsc.dat**, 146,178 bytes, with explicit reference counting.
  Subsequent Load shares bytes; Get does not increment; last Release drops them.
  No battle script executes during scene setup.
- Apply persistent command-memory reset from **GC+0x1a158**, default **0**.
  Setting 1 preserves last-command sentinels; four typed remembered-target cells
  still reset conditionally. This setting is not engine edition. Preserve all
  existing member allocations and other stats/identity/equipment/knowledge.
- Check the formation script's signed word at record+8. Negative disables it.
  Actual **1000**, record **108010**, PC **108018**, begins `0904`, so it remains
  pending for InitBtl. This is validation, not script execution.
- Create native main widget, four-button list and auxiliary Auto Mode button;
  use actual English system labels in source order **471 AUTO**, **469 PAUSE**,
  **470 ESCAPE**, raw **502 Auto Mode**. Keep ID 100, source rectangles, slide
  step 24/target −100, Auto selection and inactive/invisible auxiliary button.
- Allocate six sublists/six subwidgets, attach portable owner handles to the
  original BattleClass offsets, clear final scene words and finish setup.

The menu objects use the contract's presentation seam. Input, command selection,
rendering and future gameplay waits are not silently supplied by construction.
The actual labels are plain; formatted alternatives retain an explicit boundary.
App memory-list bookkeeping is represented by native RAII ownership rather
than host pointers or original allocator addresses.

## Live story and ownership proven

Before texture release, capture a read-only image of the actual loaded Map300
field owners. The stopped preview displays that capture. Shared field image
payloads are truly released: chip texture108 and character/resource images are
absent. The old registry metadata still names resources111/image1 and112/image2,
each with registry count1 but **texture_owned=0**. No fresh field scene is made.

The same map data, event loop with **33 events / one retained root**, four field
actors, animation data, 65 shadow bindings, names and persistent owners remain
attached until original release/reload. Two retry calls retain the same menu,
script bytes, captured-image allocation, event loop/root and phase history,
with script reference count1 and no tick or actor movement. Repeated rendering
returns identical pixels without mutating gameplay.

Live request: formation **150**, enemy **48** at raw (140,116), background0 /
palette0 / BGM31 / script1000 / encounter flags10 / start flags26 / Auto off.
Return mode3/map300; field current0x40004/next0x40100. Banks0:13=1,0:10/11/12=
1/2/0 and0:60=5; wallets [300,0], bag418 stock0. Party member0 / Sol is actual
Jobless level3, HP71, MP21, ATK12, hit100, equipment20/0/0/315/0, Counter5.
All21 member identities/allocations survive; actual tables retain640 items,
512 magic records and645 monster records. Enemy48 definition remains level2 /
HP43. No live party/enemy BTLACT creation or synthetic encounter is claimed.

## Evidence and counts

Authority remains frozen FFOracle **0.13.0 / 35d1207868f7ef3b072d0d529b5b08a56b4bdb96**:
the battle-core handoff, battle_resolution §8.18 and native presentation seam.
Original lifecycle details use the previously pinned decompile, SHA-256
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
Full BattleSceneInit range61342–61754 SHA
`0f0604cc83f27ff6a6594e04cd241600badae880ea63b6632fa8d61fda57d268`.
InitEffectWork range61830–61926 SHA
`221b6e851d3770b8394d2d7ab8715d96b82bb8452ece4207c809cc311c5ee746`.
The [source manifest](battle-scene-source-manifest.json) pins all16 function/
subranges, the source projection and retail script resource.

**32 randomized complete BattleClass images** match **331 direct stores
extracted from the source**. Five separately grouped source/ownership contracts
cover texture range/selectivity, manager payload/free-list lifetime, command-
memory/typed targets, numeric preservation and real script/menu ownership.
The projection is source evidence, not an ARM fixture or whole SceneInit ARM
verification. Its SHA is
`50dfa87b8d1cb751fdd182817d46d41ab5c071f8ca9710a504de3fb0e8fb2fbe`.
Existing16 original actor query/weapon ARM records and396 model/source cases
remain green and retain their previous classifications.

Battle: **2,345 passing, zero failures, 1,692 pending**. All **150 whole-action
vectors remain pending**. Field: **920 / 0 / 3,085**, **17** lossless transports.
No new FFOracle vector family; no AI/Fusion/win intake; no expected output or
transport manifest change. Do not sum grouped tests/model projections into a
unique ARM gameplay total.

All **46 Release CTest targets pass**, **223.86 seconds** in the final run.
Retail regressions: **327 core**, **302 field**, **62 walking**, **792 collision**
and **553 actor** checks, zero failures. The existing lifecycle regression
retains **68** cases, including64 ARM InitPlayer records and four grouped
ownership/live checks. **187 frozen file/asset/source-range hash checks** pass,
and allthree import manifests match0.1.60. `git diff --check` passes.

Final Release/CTest, retail and hash-audit evidence is recorded in the sibling
logs and [complete fixture audit](battle-scene-fixtures.json). The actual native
preview is rendered through the live opening and its saved image is visually
checked. Source corrections were completed before final validation: the source
command-memory branch is modeled as a persistent setting, and function hashes
cover their complete bodies rather than an inner loop's closing brace.

## Frozen fixture hashes

| Fixture | SHA-256 |
|---|---|
| battle_oracle_vectors.json | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors.json | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| action_oracle_vectors.json | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| command_oracle_vectors.json | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| job_oracle_vectors.json | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors.json | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |
| effect_keyframe_vectors.json | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors.json | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |

The 17 field source hashes, older native ARM fixtures, source models, retail
maps/catalogs/messages and all import manifests are in the complete audit.
New retail bsc.dat SHA:
`2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1`.
The existing actor-model test fixture remains SHA
`61c89eafbf07ba58501c944229cde729b72f81cb6887341c992716070f63c9a3`.

Starting sibling observation: **0f546ce17825b554aa3aba4f0f9479b31c6a667b**, clean;
excluded from intake. Final audit observation:
**0faf8a123c9eeed7bf9b2456ca7ae1c9df78d84c**, clean and excluded. Frozen
authority35d1207 is unchanged. Native opening executable SHA:
`a53a2b1b02e29a33cc2f253314d01430114b5680294f6ba369df1e1dcbae0569`.
No FFOracle/FFSmith source or dirty expectation is consumed.

## Reproduction and changed files

From FFSeraph with existing frozen snapshots:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_scene_tests.exe ../Android/proper_obb tests/fixtures/battle_scene_source.txt
./build/Release/seraph_battle_actor_tests.exe build/oracle tests/fixtures/battle_actor_model.fov ../Android/proper_obb
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/seraph_oracle_tests.exe build/oracle
./build/Release/seraph_event_oracle_tests.exe build/event-oracle
python -B tools/verify_battle_scene.py
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/battle-scene-preview.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
git -c core.safecrlf=false diff --check
```

The audit reads captured build/contract/lifecycle/battle/field logs under
build/battle-scene-*.log. Capture those corresponding commands there before
auditing. Exporting the source projection is optional/reproducible with
tools/export_battle_scene_source.py; normal tests read the committed projection
and never regenerate FFOracle expected outputs.

Runtime: new battle_scene.h/.cpp; battle_state.h command-memory setting;
effect_runtime.h/.cpp manager ownership; field_palette.h/.cpp texture-only
release; field_resources.h/.cpp shared range; field_story.h/.cpp live entry/
capture; field_story_render.h/.cpp retained raster; main/narration banners and
stop text. CMake adds the 46th target. Tests: new battle_scene_tests.cpp/source
projection; lifecycle/render/presentation boundary and retry checks. Tools:
source export and frozen audit. Current docs: HANDOFF, PROGRESS, CHANGELOG,
README, CONFORMANCE, reconciliation, BATTLE_SCENE/ACTORS/MEMBERS/STATE, NARRATION
and FIELD_STORY_RENDER. Reports contain this report, exact source/fixture audit,
build/focused/actor/lifecycle/inventory/hash/preview/stop evidence, screenshot
and the GitHub Desktop comment. `git show --stat` gives the exact file inventory.

Next: ordinary native **InitBtl** implementation from the frozen battle-core
handoff — real party/enemy actor setup, ability/model/status owners, formation
script execution, initiative and ATB. No new Opus blocker/question. Preserve
explicit missing services, do not implement the150 actions yet, and rebuild
all field scripts through eventual init_reload; no old event survives battle
return.
