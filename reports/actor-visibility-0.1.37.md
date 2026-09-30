# Live actor visibility — 2026-09-30

FFSeraph0.1.37 advances the real opening through Map101 actor6 visibility and
retains the next unsupported instruction. Map101 was genuinely entered through
the pending map request; the runtime did not start a synthetic destination scene.

## Repository state and scope

- Starting HEAD: `c3b9b7788effbbd744b69b33189a2ec87cb0104f` (`Character-image cleanup`).
- Ending HEAD: `c3b9b7788effbbd744b69b33189a2ec87cb0104f`.
- The0.1.36 source/docs/report diff was still uncommitted at the start of this
  continuation. It is preserved, with an ignored local snapshot at
  `build/checkpoint-0.1.36.zip`. This increment is limited to visibility and its
  evidence. The user commits with GitHub Desktop; no commit or push was made.
- All103 preexisting reports and fixtures in that snapshot remain byte-identical.
  The earlier0.1.36 report keeps its historical stopping boundary and results.
- FFOracle and FFSmith were not edited. The eight0.1.36 fixture inputs were reused
  without a live upstream intake; all expected outputs and150 pending actions
  remain unchanged. No AI/fusion/win fixture imports or battle implementation.

## Executed path and retained boundary

Inputs at533/700/800 still produce the frame831 request from common0x104/block35/
payload2362/opcode0x41: **101,0,1,1,0,0**. The live host consumes it at832,
releasing Map0 and entering Map101. Requested direction0 survives header default1.

At833, Map101 event0 sets flags10/11, then event10/block0/payload3423/opcode0x21
executes operands6,0. Actor6 is hidden by clearing only flag0x400. The earlier
control-actor visibility packets also update the persistent actor and palette
target instead of only the logical scene flag.

The exact next boundary is **frame833 / Map101 / event10 / block1 / payload3427 /
opcode0x20**, bytes `201000060000000002`. This elevation instruction is unexecuted;
actor6 elevation remains0, and no destination frame tail has run. Repeated ticking
retains the PC, frame and actor record. The live regression and narration preview
independently reach the same boundary with the shared runtime.

The next packet requests elevation2 tiles using update-mask0x10. It does not request
direction2. Original source supplies this operation, so it is ordinary Astra
implementation work. No new semantic question is needed for Opus. Battle
result/EndBattle research remains with Opus and is outside this checkpoint.

## Ownership and initialization retained

ReleaseProcess/InitInit implementation is unchanged from0.1.36. It releases empty
script-button slots, map geometry/attributes/encounters, event roots and local
dispatch ownership,64 actor animation bindings, three far controllers, background
controller, screen filter, message/sentence storage and remaining map allocations
including scroll. Scene/banks/resource/actor-registry owners survive. Actor scalar
records remain until LoadMap/InitChara; chip caches, shadows and global resource
parents survive release. Effect references remain until InitEffect.

InitInit preserves the existing44–107 character-image cleanup, disposes referenced
resource slots111–126, then initializes message/selection, minimap, far/background,
scroll info, filter, message/select/sentence, effects, shake and shadows in source
order. The verified MapSelect bank reset runs after those phases and before
destination LoadMap. Detailed phase ordering and evidence limits remain in
[FIELD_MAP_LIFECYCLE.md](../docs/FIELD_MAP_LIFECYCLE.md) and the
[0.1.36 report](map-transition-0.1.36.md); no whole-InitInit ARM parity is claimed.

New visibility implementation resolves a literal unsigned-byte actor ID across
64 slots, selecting the first match. Missing actors complete without mutation,
as in the original diagnostic-return path. A match changes only word18 bit0x400,
then synchronizes the existing palette target. Image-info ownership, textures,
palette controllers, animation, appearance, action, position and RNG are preserved.
Hosts without an actor registry retain NPC requests instead of inventing actors.

## Destination state proven

- Map101 has11 local events, eight real character events, and26 common events;
  its installed event loop has37 entries and nine populated actor slots.
- Player125/slot0/member0 is at layer0, tile1,1, pixel48,48, direction/look0,
  state3, animation parent1/sequence1, image-info3/image1, flags3139.
- NPC IDs1–6,8,9 remain attached. Actor6/slot6 is now hidden, flags18442 (`0x480a`),
  state2, elevation0, animation parent11/sequence4 and image-info1/image77 with
  one owner. It retains appearance bit0x4000 and its decoded texture/animation.
- IDs1–5 remain hidden. Actor8 has flags19456, actor9 has flags19488. Image-info0
  retains six owners with an invalid texture because fldchr0 is absent; no pixels
  are fabricated. Nonzero character images77/10/1 remain decoded.
- Nine character animation bindings,65 shadow bindings, far parent2 and four
  decoded resource images1–4 in texture slots111–114 remain owned. Each resource
  image has palette0 and one reference. Four map/scroll layers and256 chip
  attributes remain present; chip texture caching survives the transition.
- Explicit PC seed0x53455241 has made two nonzero RNG draws. No Android process
  RNG-stream parity claim. Preview still displays its inspection backdrop; this
  is logical entry and ownership proof, not a rendered/playable destination.

## Validation

- Release build passed with no compiler warnings/errors.
- **18/18 CTest targets passed, zero failures.**
- **67 actor-visibility cases passed:**64 original ARM records plus3 local cases
  for shared image/palette ownership, appearance refresh and unowned hosts.
- **68 lifecycle cases passed:** the previous64 InitPlayer ARM cases plus4 local
  cases, including the live opening now extended through visibility.
- Retail suites:327 reconstruction,302 field,62 walking,792 collision and553
  actor checks, each with zero failures. Existing ARM and effect targets pass.
- FFOracle conformance: **2,137 passed,0 failed,1,900 pending**; all150 whole
  actions remain pending. Eight snapshot/import hashes match the frozen manifest.
- `git diff --check` passed. Independent source/test review found no actionable
  issue. No aggregate unique-test count is inferred from overlapping suites.
- Narration snapshot inspected at833/Map101/generation2 and retained opcode0x20.

Logs: [Release/retail](actor-visibility-build.txt), [CTest](actor-visibility-ctest.txt),
[visibility](actor-visibility-tests.txt), [live trace](actor-visibility-story.txt),
[preview](actor-visibility-preview.txt), [conformance](actor-visibility-conformance.txt).

The [ARM exporter report](field-actor-visibility-arm.json) pins native MoveScript,
GetCharaOfEventID and SetCharaFlags. Only missing-ID diagnostic logging is stubbed.
Every case requires a clean NULL guard and checks all64 original actor records
for unexpected writes. C++ compares all records and the live palette/control
mirrors. This proves the isolated visibility contract, not a full actor frame.

## Exact tested hashes

- Original ARM binary: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
- Visibility ARM fixture: `90bb7e842bac4f29bd932f9280745efa76a9888b13cbaa6817a01cdf60da4c81`.
- Preserved lifecycle ARM fixture: `3a7dd0f97556ea0e022fac60976616793bd69fa37e331f1f58dfbda4e4c5ae36`.
- Actual Map101 chunk: `9c2dad4c68c308e7a8fa9a45646c135e0d8fac2842634189eb07d598df0798cb`.

The eight FFOracle hashes below match both snapshot files and generated import
manifests. [Verification record](actor-visibility-fixtures.json). These are pinned
tested inputs, not a claim about the concurrently changing sibling tree.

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

From FFSeraph in PowerShell, with original assets and the pinned snapshot present:

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_actor_visibility_tests.exe tests/fixtures/field_actor_visibility_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map101-0.1.37.png --tick 834 --confirm-tick 533 --key-tick 700 --key-tick 800
./build/Release/seraph_oracle_tests.exe build/oracle
git diff --check
```

Regenerate the isolated ARM fixture with the existing local dependencies/harness:

```powershell
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B tools/export_actor_visibility_arm.py
```

## Files changed in this continuation

Runtime/build: `src/field_actors.h`, `src/field_actors.cpp`, `src/field_runtime.cpp`,
`src/main.cpp`, `CMakeLists.txt`.

Tests/evidence: `tests/field_actor_visibility_tests.cpp`,
`tests/fixtures/field_actor_visibility_arm.txt`, `tests/field_map_lifecycle_tests.cpp`,
`tools/export_actor_visibility_arm.py`, `reports/field-actor-visibility-arm.json`,
this report, the six linked logs, `reports/actor-visibility-fixtures.json` and
`reports/commit-0.1.37.txt`.

Documentation: `HANDOFF.md`, `CHANGELOG.md`, `README.md`, `docs/PROGRESS.md`,
`docs/CONFORMANCE.md`, `docs/FIELD_MAP_LIFECYCLE.md`, `docs/FIELD_MAP_CHANGE.md`,
`docs/FIELD_MAP_IMAGES.md`, `docs/FIELD_MAP_SELECT.md`, `docs/FIELD_ACTOR_VISIBILITY.md`.

All other existing0.1.36 changes remain preserved. Their full file list is in the
previous report. The [GitHub Desktop commit text](commit-0.1.37.txt) describes the
combined uncommitted0.1.36/0.1.37 diff.
