# Live Map101 transition — 2026-09-30

FFSeraph0.1.36 genuinely enters Map101 through the opening's pending request.
This is logical runtime entry with original destination data and ownership; the
inspection window does not yet render/play the destination map.

## Repository state

- Starting HEAD: `c3b9b7788effbbd744b69b33189a2ec87cb0104f` (`Character-image cleanup`).
- Ending HEAD: `c3b9b7788effbbd744b69b33189a2ec87cb0104f`.
- Starting status was clean. The0.1.35 milestone was already committed; no new
  checkpoint commit was necessary. The0.1.36 changes remain uncommitted for review.
- No FFOracle/FFSmith edits, commits, resets or cleanup. Only the eight already
  consumed fixture families were copied once into a local snapshot before work.
  No battle action implementation or AI/fusion/win intake occurred.

## Executed path and precise boundary

With inputs533/700/800, frame831 still executes common0x104/block35/payload2362/
opcode0x41, storing **101,0,1,1,0,0**. Its old frame tail finishes. At832 the old
scene still owns31 dispatch entries, three roots, four layers, one character
animation binding and four effect texture references; effect pools are inactive.

Frame832 now executes UpdateMode/InitInit/ModeInit. The same scene, banks,
resource registry and actor registry survive; the old event roots are explicitly
released. The existing MapSelect reset is called after InitInit and before LoadMap.
Map101 load completes on832, and next mode becomes0x20000.

At **frame833**, Map101 event0 sets global flags10/11. Range dispatch at the
requested cell1,1 then reaches **event10, block0, payload3423, opcode0x21,
operands6,0**. The service and PC remain pending; repeated ticking does not advance
the frame or run its tail. Both the live regression and narration preview independently
reach this exact boundary using the shared FieldStoryRuntime.

## Implemented release and initialization

ReleaseProcess releases empty script-button slots, map layer/tile/attribute/effect
arrays, chip-attribute/map/encounter storage, event roots/call stacks/local program
and dispatch ownership,64 character animation bindings, three far controllers,
the background controller, screen filter, message strings/work, sentence owners,
and remaining map allocation ownership including scroll storage, in source order.
Common definitions, chip caches, actor scalar records, shadow controllers and global
resource-animation parents survive this phase. Effects retain their old references
until InitEffect. Actors reset later through InitChara during LoadMap.

InitInit reuses the existing44–107 character-image cleanup unchanged, then disposes
referenced111–126 resource images. It initializes message/selection work, minimap,
far/background controllers, scroll info, screen filter, message/select/sentence
state, effect pools/reference work, shake and shadows. InitScrollInfo has zero
layers after ReleaseMap; InitMiniMap preserves+fa30..fa38. Effects finalize before
pool reset and restore original descending allocation order. LoadShadow binds64
sequence1 shadows and one sequence2 player shadow. ModeInit runs the established
bank reset, destination load, mode variable/fade/BGM-fade resets and next-mode
request. Original system-menu reset branches are inactive for this host's absent
MenuWidget. No unsupported service is silently acknowledged.

Details and original source locations: [FIELD_MAP_LIFECYCLE.md](../docs/FIELD_MAP_LIFECYCLE.md).

## Destination state proven

- Map101: actual mpk0_0 chunk119330/3568,27x45, four layers,11 local+26 common events.
  Chunk SHA256: `9c2dad4c68c308e7a8fa9a45646c135e0d8fac2842634189eb07d598df0798cb`.
- Player125/slot0, member0, layer0, tile1,1, pixel48,48, facing/look0. Header default1
  is not substituted. Actor registry contains exactly nine populated slots.
- Actual character-event IDs1–6,8,9 are attached. IDs1–5 remain hidden;6,8,9 have
  executed their appearance work before the next unsupported service.
- Nine actor animation bindings. Shared image0 has six owners and an invalid
  texture because fldchr0 is absent, matching the original failed-load path.
  Images77/10/1 decode in image-info slots1/2/3. No fake image or actor was created.
- Resource images1/2/3/4 occupy texture slots111–114 with palette0 and one reference
  each; all four have decoded pixels. There are65 shadow bindings and far parent2
  with rectangle0,0,640,120. Background controller is allocated but map enable=false.
- Chip texture cache, new chip attributes and four scroll layers are present.
  Initial appearance uses an explicit PC seed0x53455241; two nonzero RNG draws.
  Original process RNG parity is not asserted.

## Verification

- Release build: success, no compiler warnings/errors in the final build log.
- **17/17 CTest targets passed; zero failed.**
- **68 lifecycle cases passed, zero failed:**64 ARM InitPlayer records, resource
  sharing/disposal, effect reset, missing-image ownership and the complete opening.
- Retail-inclusive suites:327 reconstruction,302 field,62 walking,792 collision,
  553 actor checks; each reports zero failures. These overlap CTest runs and are
  **not summed into a new unique-test count**.
- FFOracle conformance: **2,137 passed,0 failed,1,900 pending**, all150 actions pending.
  The pinned battle file had44 more pending cases than the0.1.35 recorded snapshot.
- Existing effect/keyframe/lifecycle conformance and all previous field ARM targets
  pass. No expected fixture outputs were modified.
- `git diff --check`: success. Final source change review found no blocking issue
  for the executed Map0→101 path; the suggested far/texture assertions were added.
- Narration snapshot inspected at833/Map101; it still shows the inspection backdrop,
  not a rendered destination. The command output confirms map generation2.

Logs: [Release/retail](map-transition-build.txt), [CTest](map-transition-ctest.txt),
[live ownership trace](map-transition-story.txt), [preview](map-transition-preview.txt),
[conformance](map-transition-conformance.txt).

The [ARM report](field-map-lifecycle-arm.json) distinguishes64 fully native
InitPlayer scalar/controller replays from isolated lifecycle call-order probes.
Those probes prescribe child services; they do not establish whole-InitInit ARM
parity. GetAnimeRect executes against actual far-parent bytes. LoadMapInfo executes
with prescribed ROM/allocation helpers and records actual LoadFar arguments2,0.
All probes require a clean NULL guard.

- Original ARM binary SHA256: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
- New ARM fixture SHA256: `3a7dd0f97556ea0e022fac60976616793bd69fa37e331f1f58dfbda4e4c5ae36`.

## Pinned FFOracle inputs

These are the exact tested bytes, not a claim about the concurrently changing
sibling tree. Both generated import manifests match this eight-file snapshot.
The snapshot is retained at ignored `build/map-transition-oracle-source`; the
[saved manifest](map-transition-oracle-manifest.json) records hashes, not copies
of the fixture contents. Do not replace it with current upstream files when
reproducing this checkpoint unless every hash matches.

| Fixture | SHA256 |
|---|---|
| action_oracle_vectors.json | `f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228` |
| battle_oracle_vectors.json | `110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae` |
| bsc_vm_vectors.json | `5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4` |
| command_oracle_vectors.json | `33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61` |
| effect_keyframe_vectors.json | `45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387` |
| effect_lifecycle_vectors.json | `ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284` |
| job_oracle_vectors.json | `bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f` |
| shop_oracle_vectors.json | `dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7` |

## Reproduction

From FFSeraph in PowerShell (existing original assets and pinned snapshot required):

```powershell
./build.ps1 -Retail -OraclePython 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map101-0.1.36.png --tick 834 --confirm-tick 533 --key-tick 700 --key-tick 800
./build/Release/seraph_oracle_tests.exe build/oracle
git diff --check
```

To regenerate isolated ARM evidence with the existing harness/dependencies:

```powershell
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B tools/export_map_lifecycle_arm.py
```

## Changed files and next work

Runtime/build: `CMakeLists.txt`, `build.ps1`, `src/main.cpp`,
`src/field_story.{h,cpp}`, `src/field_actors.{h,cpp}`,
`src/field_resources.{h,cpp}`, `src/field_runtime.{h,cpp}`,
`src/effect_runtime.{h,cpp}`, `src/image_assets.{h,cpp}`, `src/narration_preview.cpp`.
Tests/evidence: `tests/field_map_lifecycle_tests.cpp`,
`tests/fixtures/field_map_lifecycle_arm.txt`, `tools/export_map_lifecycle_arm.py`,
`reports/field-map-lifecycle-arm.json`, this report and the six linked logs/manifest.
Documentation: `HANDOFF.md`, `README.md`, `CHANGELOG.md`, `docs/PROGRESS.md`,
`docs/CONFORMANCE.md`, `docs/FIELD_MAP_CHANGE.md`, `docs/FIELD_MAP_IMAGES.md`,
`docs/FIELD_MAP_SELECT.md`, `docs/FIELD_MAP_LIFECYCLE.md`.

Next unsupported boundary is ordinary Astra implementation: opcode0x21 targeting
actor6's visibility. Original source already supplies the bit0x400 operation.
Keep this service pending for the next task; also connect the earlier control-only
logical visibility service to persistent actor/palette state when completing that
ownership bridge. An extra proposed visibility synchronization edit was rejected
by automatic approval review as potentially crossing the requested stopping
boundary; it was not applied. No new semantic question is required for Opus.
Opus's effect contract remains reused; battle result/EndBattle work stays separate.
