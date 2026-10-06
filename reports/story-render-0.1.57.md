# FFSeraph 0.1.57: maps and actors in the actual opening

Date:2026-10-06. Starting tree clean at
`a2faea133bf5db99943cc7ffd29f0c8f60e6f0b9` (0.1.56).
Ending HEAD is the local checkpoint containing this report; resolve exactly with
`git log -1 --format=%H -- reports/story-render-0.1.57.md`.
The checkpoint reply records the resolved hash. No push performed.

## User-visible repair

The previous opening window ran actual story/map logic behind a fixed blue fill.
It now renders the loaded field maps, chip textures, far controllers, actors,
shadows, completed palette colors and original title effects. The logo appears
over white, and dialogue overlays the actual maps. Original palette state may
still make early narration blue; the fixed preview rectangle is removed.

The user's closed Map300/Tick3869 session cannot be classified from that number
alone: interactive confirmation timing changes tick counts. The footer now explains
the first-battle boundary, and a stop saves version/frame/map/generation/game mode,
diagnostic and last field source to `build/Release/opening-preview-last-stop.txt`.
[Captured diagnostic](story-render-stop.txt).

Double-click `Opening Preview.cmd`. Enter/Space continues narration/dialogue,
Enter accepts the name, P pauses, N steps, R restarts, Esc closes. Audio, playable
battle and field return remain pending. PC text/2D rendering is not Android pixel
parity. [Precise drawing scope/limits](../docs/FIELD_STORY_RENDER.md).

## Live starting and ending boundary

Both remain **frame4274 / Map300 / generation9 / game mode4 applied / before native
BattleSceneInit/InitBtl**, using the existing scheduled confirmation trace.
Field current `0x40004`, next `0x40100`. Retained diagnostic:

```
Live battle requires native BattleSceneInit/InitBtl ownership: formation 150 from Map 300
```

Last field source **4238 / common257 / block11 / payload406 / opcode0x50** is already
serviced. Packet `5001000001000101000201000301000401000501000600` resolves work
operands `[150,0,0,2,31,18,2]`. Bank0:13=1 yields encounter flags10/start flags26.
No new opcode, PC acknowledgement or gameplay advancement is added by drawing.

The continuous real New Game route enters Maps101/100/200/1/300. Actual form.bin
formation150 supplies script1000/enemy48 at140,116/flags0/Auto off/no party override.
Real party0/member0/Sol, wallets `[300,0]`, bag0/item418 stock0 and localized names
retain provenance. Actual640 items/512 magic/645 monsters remain owned. Persistent
battle members are still empty, explicitly asserted; no initialized BTLACT or
completed battle/reload/field return is claimed.

Map300 retains33 events (7 local+26 common), four actors and65 shadows. Hidden
player125/member0 is at1,2/pixels48,80/layer0/direction0/flags0x803. NPC0 is13,24,
NPC1 is13,1, NPC2 is14,24. Resources111 image1/palette0/ref1 and112 image2/
palette0/ref1 remain owned. Saved bank0:10/11/12=1/2/0 and bank0:60=caller5 retain
their prior owners. Encounter effect6/45 evaluates32 ticks through4272 and releases
4273 while preserving texture references. Common257's current record is dropped;
caller5 remains until reload. ReleaseProcess/InitInit/MapSelect are unchanged.
[Existing lifecycle assertions, rerun with this build](story-render-lifecycle.txt).

## Native implementation and evidence

`field_story_render` reads existing owners into a640x384 canvas. It uses presented
scroll, main-frame chip animation, character/resource bindings, original 2D
layer/depth/terrain ordering and equal-key swapping, actor visibility, alpha,
position/elevation/offset/shake, shadow bindings and far foreground repetition.
It interprets the map fill as serialized ARGB, including alpha. Original invalid
animation sequence/sprite guards draw nothing; unsupported bound owners,
rotations/background controllers and invalid rectangles retain explicit errors.
Sentences draw before type0 fade/flash, then the message/name UI. Existing effect
drawing supplies the title logo. No synthetic destination scene or extra tick.

Read-only original source SHA
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`
is unchanged. [Seventeen exact function ranges](story-render-source-manifest.json)
cover LoadMapInfo, DrawMainProcess/DrawMapField/DrawMapAll/DrawMapChips,
SortIndexOfChara, both DrawChara paths, MtxAnmData/MtxAnmCtrl drawing, DrawFar/
DrawFarOfFore, DrawFade, IsShakeTargetOfChara, chip lookup/animation and IndexSort.
These are source-derived presentation contracts, not new ARM gameplay vectors or
whole DrawMainProcess verification. No duplicate battle research was performed.

Explicit presentation limits: flat 2D nearest sampling and Windows fonts/alpha,
completed texture colors without intermediate palette interpolation/PaletteExec,
oblique projection/terrain clipping, minimap HUD, other wipes and encounter
event-layer drawing. These limits do not skip unsupported event instructions.

## Screenshots and launch verification

Native snapshot mode uses the same window drawing path. Six snapshots were
visually reviewed: [logo697](story-render-logo.png), [Map101/tick900](story-render-map101.png),
[Map100 dialogue1350](story-render-dialogue.png), [Map200/tick1800](story-render-map200.png),
[Map300/tick2550](story-render-map300.png) and [retained battle4274](story-render-battle.png).
The final launcher test ran from the workspace parent with an absolute screenshot
path, proving asset/executable lookup independent of cwd.
[Launcher output](story-render-battle.txt). No Android pixel comparison is claimed.

Final opening executable SHA-256:
`2eac475e6c9bf9fc273b8d3e20d8ab471ccde717a81b851a10f7613581ed2437`.

Reproduce the final launcher check from the workspace parent in PowerShell:

```powershell
& './FFSeraph/Opening Preview.cmd' --snapshot "$PWD/FFSeraph/build/story-render-battle.png" --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
```

Earlier snapshots use the same inputs only up to their target tick; logo697 has
only confirmation533. Production input is interactive; input schedules are test-only.

## Frozen authority and exact hashes

FFOracle **0.13.0 / `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`** remains the pinned
implementation authority. No new vector family or expected output is imported.
Battle-core contract SHA
`212e9d2043644a4080c5ea019b2fe2b1f7e7dd75d37ed3afc9484ff83c1e4d4e`.
All three lossless transport manifests are unchanged.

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

Actual boot_data.dat SHA
`000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d`;
form.bin `1c435448ac9be9142a3f477e5b4a7e161134b723f56db491eb645fbf8a90f3b6`.
All **143 frozen source/asset hash checks** match; the complete
[audit](story-render-fixtures.json) records field transports, ARM fixtures, map
chunks, original resources, source ranges and native inventories.
[Audit output](story-render-hash-check.txt).

Initial sibling state8397ea8 had concurrent dirty work; final read-only observation
was `b049853362653cae80b00b0eed2cbad625d12f0a`, clean. Both newer states are excluded
from this frozen milestone. FFOracle and FFSmith were not edited or committed;
no opportunistic AI/Fusion/win intake or moving expectations.

## Verification and counts

Release build and **all42 CTest targets pass**. Existing retail checks327 core,
302 field,62 walking,792 collision and553 actor pass with zero failures.
[Build/CTest/retail log](story-render-build.txt). `git diff --check` and staged
checks pass.

Three grouped presentation cases pass: integer fade/flash; isolated map ARGB/
animation guards; continuous real opening drawing. The latter makes **4276
read-only live render calls** and checks game counters/RNG/battle words/event-loop
identity/trigger queue size plus all actor words/character animation phases across
draw calls. Maps0/101/100/200/1/300 are observed;4274/Map300/generation9/game4 is
retained. Repeated retained-boundary pixels agree. These are render calls, not
distinct gameplay tests; no combined unique total is inferred.
[Current CTest output](story-render-contract-tests.txt).

Native battle **2155 passing / 0 failed / 1882 pending**, unchanged, including
BSC2137 and18 complete loaders; all150 actions pending. Field **920 / 0 / 3085**
across17 transports unchanged; effect350 and state transport936 remain separate.
No FFOracle vector is promoted by this presentation milestone.
[Battle inventory](story-render-battle-inventory.txt),
[field inventory](story-render-field-inventory.txt).

Reproduce from FFSeraph (the audit reads saved actual inventory output):

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_oracle_tests.exe build/oracle | Set-Content -Encoding utf8 build/story-render-battle-inventory.log
./build/Release/seraph_event_oracle_tests.exe build/event-oracle | Set-Content -Encoding utf8 build/story-render-field-inventory.log
python -B tools/verify_story_render.py
git -c core.safecrlf=false diff --check
```

The audit expects UTF-8 inventory logs; the checked-in capture used Python UTF-8
streams. The reproduction commands explicitly choose UTF-8 for PowerShell.

## Files and next task

Native: src/field_story_render.h/.cpp, narration_preview.cpp, main.cpp and
CMakeLists.txt. Tests: field_story_render_tests.cpp. Current docs: HANDOFF.md,
README.md, CHANGELOG.md, PROGRESS.md, CONFORMANCE.md, NARRATION.md,
FIELD_MAP_LIFECYCLE.md, FFORACLE_RECONCILIATION.md and FIELD_STORY_RENDER.md.
Evidence: this report, manifests/audit, logs/screenshots, verify_story_render.py
and commit-0.1.57.txt. Use `git show --stat` for the exact committed inventory.

The next gameplay boundary is **ordinary implementation**, with no new Opus
question: initialize actual persistent New Game MEMBER_STATUS, then consume
job/passive/equipment and actor derivation in frozen battle-core dependency order.
Never fabricate the live battle party from an inspection snapshot. No old event
script may survive the eventual init_reload field return.
