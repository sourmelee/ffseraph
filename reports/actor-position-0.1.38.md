# Live actor position — 2026-09-30

This milestone implements the original position service on the actual opening
route. It preserves the existing transition and actor/resource ownership.

## Repository and live boundaries

Starting HEAD was `1055c0d82b8e0fe085a15f4d0acef6a866ea8703`, with a clean tree.
The user had committed0.1.36/0.1.37 as `Enter Map 101 through the live lifecycle
and add actor visibility`. Implementation and validation ran on that HEAD; the
resulting checkpoint commit is reported in the conversation after validation.
No FFOracle/FFSmith files were edited and no new upstream inputs were imported.

Starting boundary: frame833, Map101 event10/block1/payload3427/opcode0x20,
packet `201000060000000002`. Actor6 visibility had already executed. The packet
requests elevation2 tiles, using update-mask0x10.

Ending boundary: **frame833, Map101 event10/block2/payload3437/opcode0x1b**,
packet `1b0008`, before selecting actor8 as the look/camera target. The position
instruction has executed; the destination frame tail has not. The retained PC,
frame and actor state are checked on repeated ticking.

Inputs533/700/800 still produce the real request101,0,1,1,0,0 at831. Frame832 runs
ReleaseProcess, required InitInit phases, verified MapSelect reset and destination
LoadMap in their established order. Requested direction0 survives header default1.
The same scene/banks/actor/resource owners survive, with explicit old-root teardown.
No synthetic destination scene is used. Release/init implementation is unchanged;
its precise phases and evidence limits remain in the
[lifecycle contract](../docs/FIELD_MAP_LIFECYCLE.md) and
[0.1.36 report](map-transition-0.1.36.md). No whole-InitInit ARM parity is claimed.

## Native implementation and evidence

Opcode0x20 resolves six unsigned-byte operands or signed32 work-bank2 values.
Five update bits select layer/x/y/direction/elevation. Work aliases32–255 preserve
their verified semantics. Lookup takes the first literal actor ID match, including
indirect-1 matching an unused slot.

The helper always clamps x/y, recenters pixels, recomputes tile coordinates and
packed origin, stores pixel elevation and refreshes direction/facing. Unless
flag0x100 locks look, previousLook receives old look and look receives facing.
Arithmetic wraps at32 bits; preserved old elevation divides by32 toward zero.
All other actor words, resources, images, palettes and controllers survive.

The VM retains the request until persistent actors and actual map geometry are
available. Generic acknowledgement refuses0x20. Missing IDs are an original NULL
dereference, so FFSeraph retains an explicit unsupported boundary before mutation.
Nonpositive dimensions and out-of-table directions also refuse atomically; these
guards are not claims about successful original invalid-input behavior.

Source: MoveScript126156, GetCharaOfEventID102503, SetCharaPosition102847,
CompressPosition120489 in `Decomp/Functions/libjniproxy_c.c`. The
[ARM report](field-actor-position-arm.json) contains256 valid cases with no helper
stubs: all32 update masks crossed with literal/all/single indirection. Cases cover
unsigned high bytes, work aliases, signed extremes, clamping, recentering, wrapping,
elevation truncation, look lock, duplicate IDs and target-1. Valid cases require
clean NULL guards and unchanged unrelated actor/controller/work/game/result bytes.
Only argument scratch and the selected actor record may change. A separate
missing-ID NULL probe is diagnostic evidence and is not a passing case.

## State proven and next work

Actor6 remains hidden with flags18442 (`0x480a`), state2, layer0, tile0,21,
pixels16,688, z64, origin136448 (`0x21500`) and direction/facing3. Image-info1/
image77 retains one owner and animation parent11/sequence4 remains installed.
Player125/member0 stays at layer0, tile1,1, requested direction0. The real nine
actors,37 event entries, nine character animation bindings,65 shadows, far parent2,
four map/scroll layers and resource images1–4 remain owned. Image0 retains six
owners with an invalid texture because its asset is absent. No actor/pixels are
fabricated. The explicit PC RNG has two nonzero draws; Android stream parity is
not claimed. Preview still shows an inspection backdrop.

Next0x1b is ordinary Astra implementation from available source. It does not
require a new Opus research question. Opus owns scheduler/trigger/boot2–3/timer/
reference/reload verification; stop at a precise dependency if those semantics
are required. Elevated-actor motor, camera integration and rendered destination
remain outside this position contract. The primary mission continues toward the
first genuine battle request. Battle contracts are consumed only if that field
route becomes blocked; no battle work is included here.

## Validation

- Release build passed without compiler warnings/errors;19/19 CTest targets pass.
- 260 position cases pass (256 ARM records plus4 local ownership/failure/integration/
  malformed-packet cases). The separate missing-ID NULL probe is not counted.
- 68 lifecycle cases pass, including the extended real opening. Existing visibility,
  field, motor, camera, effect and all other current CTest targets pass.
- Retail checks:327 reconstruction,302 field,62 walking,792 collision,553 actor;
  each reports zero failures. No aggregate unique-test count is inferred.
- Pinned FFOracle conformance:2,137 passing,0 failures,1,900 pending;150 actions
  pending. All eight source/import hashes match the frozen manifest.
- `git diff --check` passes. Source review found no actionable issue. The live
  test and narration preview agree on833/Map101/generation2/offset3437/opcode0x1b.

Logs: [build/retail](actor-position-build.txt), [CTest](actor-position-ctest.txt),
[position](actor-position-tests.txt), [live trace](actor-position-story.txt),
[preview](actor-position-preview.txt), [conformance](actor-position-conformance.txt).
[Hash verification](actor-position-fixtures.json).

## Pinned inputs

- Original binary: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
- Position fixture: `1f38322be2c135662a39b171b7586685efa3665556a6a4552e16d12b0bc6bd62`.
- Visibility fixture: `90bb7e842bac4f29bd932f9280745efa76a9888b13cbaa6817a01cdf60da4c81`.
- Lifecycle fixture: `3a7dd0f97556ea0e022fac60976616793bd69fa37e331f1f58dfbda4e4c5ae36`.
- Map101 chunk: `9c2dad4c68c308e7a8fa9a45646c135e0d8fac2842634189eb07d598df0798cb`.

The eight FFOracle files remain frozen at `build/map-transition-oracle-source`.
Full SHA256s are in [the pinned manifest](map-transition-oracle-manifest.json).
The source and both generated import manifests must match those hashes. These
are tested frozen inputs, not a claim about the newer sibling tree. No expected
output changes, AI/fusion/win intake or battle implementation;150 actions remain
pending.

## Reproduction

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_actor_position_tests.exe tests/fixtures/field_actor_position_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map101-0.1.38.png --tick 834 --confirm-tick 533 --key-tick 700 --key-tick 800
./build/Release/seraph_oracle_tests.exe build/oracle
git diff --check
```

Regenerate the new ARM fixture using existing local dependencies/read-only harness:

```powershell
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B tools/export_actor_position_arm.py
```

## Changed files

Runtime/build: `CMakeLists.txt`, `src/main.cpp`, `src/field_actors.{h,cpp}`,
`src/field_runtime.{h,cpp}`, `src/field_story.cpp`.
Tests: `tests/field_actor_position_tests.cpp`, `tests/fixtures/field_actor_position_arm.txt`,
`tools/export_actor_position_arm.py`, `tests/field_map_lifecycle_tests.cpp`,
`tests/field_actor_visibility_tests.cpp` (independent0xff stopping sentinel).
Docs: `HANDOFF.md`, `CHANGELOG.md`, `README.md`, `docs/PROGRESS.md`,
`docs/CONFORMANCE.md`, `docs/FIELD_RUNTIME.md`, `docs/FIELD_ACTOR_POSITION.md`,
`docs/FIELD_ACTOR_VISIBILITY.md`, `docs/FIELD_MAP_LIFECYCLE.md`,
`docs/FIELD_MAP_CHANGE.md`, `docs/FIELD_MAP_IMAGES.md`, `docs/FIELD_MAP_SELECT.md`.
Evidence: this report, `reports/field-actor-position-arm.json`, checkpoint logs,
fixture verification and GitHub Desktop commit text. Historical fixtures and
reports remain unchanged.
