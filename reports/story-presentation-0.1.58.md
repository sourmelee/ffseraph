# FFSeraph0.1.58: tombstone depth and the interactive caption stop

Date:2026-10-06. Starting tree clean at
`6b33de11449d69bb4d295927b5ddf59d4bf6430e` (0.1.57).
Ending HEAD is the local checkpoint containing this report; resolve with
`git log -1 --format=%H -- reports/story-presentation-0.1.58.md`.
The checkpoint reply records the resolved hash. No push performed.

## Actual reported starting state

The user's cemetery screenshot shows the tombstone covering the knight's head.
The second screenshot shows Map300/Tick3425 with “Opening story running”. The
local saved stop report supplies the actual next frame: **3426 / Map300 /
generation9 / game mode3**, diagnostic:

```
Sentence drawing currently owns mode2 with valid clip rectangle
```

Last traced field source is **common280 / block2 / payload18619 / opcode0x57**,
packet `57`, an already-serviced return. It is not the caption producer and is
not an unsupported VM instruction. The caption producer is actual Map300
**event5 / block15 / payload4876 / opcode0x01**, packet
`01003c000e0000000002000000100280006401ffffff000000`.
It requests message60, enter14/hold0, mode0/alignment0/spacing2,
clip0,16,640,100, wait1, foregroundwhite/backgroundblack.

The window only drew mode2 sentences. Painting this mode0 caption threw before
presenting its completed frame, so the visible3425 “running” footer was stale.
The report was preserved before stopping the old preview process which locked
the executable. [Original saved diagnostic](story-presentation-user-stop.txt).
The exact interactive key schedule is not recoverable; no claim is made that
its tick numbers equal the scheduled regression trace.

## Native repair and source authority

The tall tombstone is an actor, not an incorrectly placed map chip. Actual Map200
at the scheduled frame1800 has knight event3/slot2/layer0/tile13,10/pixels432,336
and grave event4/slot3/layer1/tile13,9/pixels432,304. The map overhead threshold
is1. The renderer had unconditionally applied actor-layer*3+1 group priority.

Original BootSceneInit sets GameClass+8 to0 for FFL and1 for FF5. Actual ver.txt
beginsFFL. SortIndexOfChara uses layer*3+1 only for edition1; normal FFL actors
use group1 with ground-Y depth. The renderer now uses the Dimensions branch,
retaining signed depth bias, shake, equal-key swapping and terrain overrides
4096→group7 /128→group4. The grave's normal depth precedes the nearer knight.
No actor position/layer/image/flags, chip geometry or game ownership is changed.
No FFSmith approximation is consumed or modified.

DrawSentence supplies the newly connected formats:

- Mode0 fades all lines together using elapsed/enter or elapsed/exit integer RGB
  interpolation. It retains the original full exit duration.
- Mode1 scrolls over `max(viewportHeight,(20+spacing)*lineCount-spacing)` during
  entrance, bottom-aligns during hold and exits using viewport height. It keeps
  foreground color and original clip-edge admission.
- Mode2 per-line reveal is preserved. Sentence advancement, waits, triggers and
  all event PC behavior are unchanged. Unknown formats/invalid clip rectangles
  remain explicit presentation boundaries.

The window catches drawing failures inside the viewport paint, restores the
graphics state and completes that same paint with its diagnostic footer. It
does not keep showing a previous “running” footer. The stop report remains
saved beside the executable. These are presentation repairs; no opcode is skipped
or merely acknowledged to move the story forward.

Original source SHA
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`
is unchanged. Previously pinned drawing ranges still match, including
SortIndexOfChara. [Additional exact ranges](story-presentation-source-manifest.json):

| function | source lines | SHA-256 |
|---|---|---|
| BootSceneInit |132380–132503|c796ced9114198e1aa5331ea005a07acacf9ef5f05197658aaf62305b0bca6f9|
| ScriptSentence |115333–115493|52987e962e1ed7487d38f8b0bde231d971a903d8a9d30972e8a8c7fd1bad73b8|
| DrawSentence |115767–116023|d0c96ac9116ff9e2cb0f493e33a86ddde6d1d2714bc58495771c610f57c82684|

ver.txt SHA `262917d7e79b3ca4030612c4487763b43f6d15333d5d5ebb241dcf08dfb20a86`.
These are source-derived presentation contracts, not new original ARM executions
or whole DrawMainProcess/Android pixel parity. Existing presentation limitations
remain documented in [FIELD_STORY_RENDER](../docs/FIELD_STORY_RENDER.md).

## Live ending boundary and retained state

The repaired executable reruns **actual New Game continuously** using the same
scheduled confirmations. No synthetic destination or party is constructed.
Caption60 appears at3623 under that schedule; native screenshot3660 displays it
and awaits input. The route continues through name entry and actual encounter
handover, retaining **4274 / Map300 / generation9 / game mode4 applied / before
BattleSceneInit/InitBtl**. This matches the previous headless checkpoint and moves
past the reported interactive presentation failure.

Field current `0x40004`, next `0x40100`. Last serviced battle request is
**4238 / common257 / block11 / payload406 / opcode0x50**, packet
`5001000001000101000201000301000401000501000600`, operands
`[150,0,0,2,31,18,2]`. Bank0:13=1 gives encounter flags10/start flags26.
Final diagnostic:

```
Live battle requires native BattleSceneInit/InitBtl ownership: formation 150 from Map 300
```

Actual form.bin formation150 owns script1000/enemy48 at140,116/flags0/Auto off/
no party override. Party0/member0/Sol, wallets `[300,0]`, bag0/item418 stock0,
localized names and actual640 item/512 magic/645 monster definitions retain their
owners. Persistent battle members remain empty; no initialized BTLACT, completed
battle, reload or field return is claimed. Audio remains pending.

Map300 retains33 events (7 local+26 common), four actors and65 shadows. Hidden
player125/member0 remains1,2/pixels48,80/layer0/direction0/flags0x803. NPC0 is13,24,
NPC1 is13,1, NPC2 is14,24. Resources111 image1/palette0/ref1 and112 image2/
palette0/ref1 remain owned. Bank0:10/11/12=1/2/0 and0:60=caller5 are preserved.
Encounter effect6/45 evaluates32 ticks and releases4273 with texture refs retained.
Common257's current record is dropped, caller5 retained until reload.
ReleaseProcess/InitInit/MapSelect and event ownership are unchanged.
[Current lifecycle assertions/trace](story-presentation-lifecycle.txt),
[final saved stop](story-presentation-stop.txt).

## Verification

Release build and **all43 CTest targets pass**. Existing retail checks327 core,
302 field,62 walking,792 collision and553 actor pass with zero failures.
[Full build/CTest/retail output](story-presentation-build.txt).
`git diff --check` and staged checks pass.

Three additional grouped cases verify sentence formats, the actual grave/knight
frame, and active captions along the live story. At1800, the grave precedes the
knight and **1122 fully opaque knight pixels** agree with a control rendering
that hides only the grave and restores its exact actor words. Game state/RNG
remain unchanged. **755 active sentence-slot draws, including193 mode0**, preserve
sentence state/next-state/elapsed through the real4274 boundary.
[Focused CTest output](story-presentation-contract-tests.txt).
The existing **4276-call** continuous map rendering test now also draws active
captions and checks unchanged counters/RNG/battle words/actors/animation phases/
loop identity/trigger queue size. [Full renderer output](story-presentation-full-render.txt).
These are pixel/draw observations within grouped tests, not distinct gameplay
cases or a manually inflated unique combined total.

Three native Windows screenshots were visually checked:
[correct cemetery1800](story-presentation-cemetery.png),
[naming caption3660](story-presentation-caption.png),
[retained battle4274](story-presentation-battle.png).
Native snapshot output confirms the caption awaits input with no paint stop,
then reaches the retained battle diagnostic.
[Caption output](story-presentation-caption.txt), [battle output](story-presentation-battle.txt).
There is no original Android screenshot comparison/pixel parity claim.

Final opening executable SHA-256:
`be526e600cae045bdf1d05c797d80e1d43f1c2f2aff8f38a6a0d50b23c0b1e4e`.

## Frozen FFOracle intake and counts

Authority remains **FFOracle0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96**.
No vector family is imported or promoted; expected outputs remain byte-identical.
Native battle **2155 passing /0 failed /1882 pending**, including BSC2137 and18
complete loaders, all150 action vectors still pending. Field **920 /0 /3085**
across17 transports remains unchanged; effect350 and state intake936 are separate.
[Battle inventory](story-presentation-battle-inventory.txt),
[field inventory](story-presentation-field-inventory.txt).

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

All **147 frozen source/asset hash checks** pass and three lossless transport
manifests match. [Exact full audit](story-presentation-fixtures.json),
[audit output](story-presentation-hash-check.txt). Actual boot_data.dat SHA
`000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d`;
form.bin `1c435448ac9be9142a3f477e5b4a7e161134b723f56db491eb645fbf8a90f3b6`.
Common10000 chunk SHA
`2907e3af9237f651d7876ebede9d227b6d1683ce462124140344eaaecc6c47c5`.
Map300 and the remaining map/resource hashes are in the full audit.

Final read-only sibling observation:698d16473eed6fef30ff60bbac6de0c442046d16,
clean; this newer checkpoint is excluded from intake. FFOracle/FFSmith were not
edited or committed. No opportunistic AI/Fusion/win intake, changed expectations
or duplicate battle research.

## Reproduction, files and next task

From FFSeraph, using the existing frozen fixture folders:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_oracle_tests.exe build/oracle | Set-Content -Encoding utf8 build/story-presentation-battle-inventory.log
./build/Release/seraph_event_oracle_tests.exe build/event-oracle | Set-Content -Encoding utf8 build/story-presentation-field-inventory.log
python -B tools/verify_story_presentation.py
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/story-presentation-cemetery.png --tick 1800 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/story-presentation-caption.png --tick 3660 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/story-presentation-battle.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200
git -c core.safecrlf=false diff --check
```

Production input is interactive; snapshot input scheduling is test-only.
Double-click the unchanged `Opening Preview.cmd` launcher for the repaired build.

Native files: field_story_render.cpp, field_sentence.cpp, narration_preview.cpp,
main.cpp and CMakeLists.txt. Tests: field_story_presentation_tests.cpp plus active
caption drawing in field_story_render_tests.cpp. Current documentation: HANDOFF,
README, CHANGELOG, PROGRESS, CONFORMANCE, NARRATION, FIELD_STORY_RENDER,
FIELD_MAP_LIFECYCLE and FFORACLE_RECONCILIATION. Evidence: this report, audit/source
manifests, logs/screenshots, verify_story_presentation.py and commit-0.1.58.txt.
Use `git show --stat` for the exact committed file inventory.

The next gameplay boundary is ordinary native implementation: persistent New
Game MEMBER_STATUS initialization, then job/passive/equipment/actor derivation
in frozen battle-core dependency order. No new Opus question. Do not fabricate
the party from a probe snapshot or duplicate battle research. Event scripts must
be rebuilt on eventual init_reload; no old script survives battle return.
