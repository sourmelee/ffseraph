# Live camera and map-view checkpoint — 2026-10-01

Starting HEAD: `8b14b6b07a1a2e15fa61a5bef8b72b9955f2a4da`, clean after the0.1.38
position checkpoint. Validation runs on that HEAD; the resulting checkpoint
commit is reported in the conversation. No FFOracle/FFSmith edits or upstream
fixture intake occurred. No battle behavior was implemented.

## Live path and implemented instructions

The starting boundary was frame833/Map101/event10/block2/payload3437/opcode0x1b,
packet `1b0008`. The actual pending map request still brings the opening into
Map101 at832; no independent destination fixture is used.

Implemented source-backed operations:

1. 0x1b selects actor8's slot7 as the camera/look target. Control actor125 and
   trigger ownership remain unchanged. Lookup is literal, first-match, allows
   indirect-1, and leaves selection unchanged if the actor is absent.
2. 0x43 executes the actual zero-duration angle change70, using the existing
   selection work. The wait byte does not start a wait because elapsed0 is not
   less than duration0. Nonzero durations retain an explicit timing boundary.
3. 0x64 executes the live selector0x40/value0, clearing native flag0x200 and dc33.
   Raw flags and serialized mirrors are separate owners. Other defined selector
   bits remain unsupported before mutation; unused high selector bits are ignored.

The already-supported0x2a then starts a60-tick fade without waiting. The ending
boundary is **frame833/Map101/event10/block6/payload3464/opcode0x68**, packet
`680804000e0000000000000000000000000000`. The actor command packet has not executed;
there is no destination frame tail. Repeated ticks retain the PC/frame/state.

## Proven state and ownership

Look target is slot7/actor8; player125/member0 remains the control and range-trigger
actor at layer0/tile1,1/direction0. Existing oblique work is current70, previous40,
target70, elapsed0, duration0. Map flags remain0 and dc33=false; clamp/dc32 and
serialized reference mirrors retain their original values. Fade duration60 is
scheduled in mode1, with progress60 and state/nextState1 at the retained boundary.

Actor6 remains hidden, z64, origin0x21500, with image77 and animation parent11/
sequence4. All nine actors,37 event entries, image/animation ownership,65 shadows,
far parent2 and actual resource images1–4 remain installed. Missing image0 still
retains six owners with an invalid texture. The same scene and registries survived
the Map0 release/init/reset/load lifecycle; those implementations are unchanged.
See the [lifecycle report](map-transition-0.1.36.md) for exact teardown/init phases.
This checkpoint does not claim a rendered/playable destination or full actor frame.

## Original evidence

[FIELD_VIEW_COMMANDS.md](../docs/FIELD_VIEW_COMMANDS.md) records source locations
and supported scope. The [ARM report](field-view-arm.json) records192 native cases:
64 camera selection,64 immediate oblique,64 map option. All execute real MoveScript
and helpers without stubs, require clean NULL guards, and preserve unrelated actor/
field words and script wait results outside documented scratch/output. Tests cover
missing/duplicate/indirect IDs, high bytes and ignored mask bits, inverted clamp
bounds, owner preservation, unsupported timing/flags and truncated packets.

## Validation

- Release build passes without compiler warnings/errors;20/20 CTest targets pass.
- 196 view cases pass:192 ARM records and4 local contracts;68 lifecycle cases pass.
- Retail:327 reconstruction,302 field,62 walking,792 collision,553 actor checks,
  all zero failures. No combined unique-test count is inferred.
- Pinned FFOracle:2,137 passing,0 failures,1,900 pending;150 actions pending.
  All eight frozen source/import hashes match. `git diff --check` passes.
- Live test and narration preview agree on833/Map101/generation2/offset3464/0x68.
  An initial new live assertion expected fade progress0; the existing mode1 fade
  contract initializes it to duration60. The assertion was corrected to verify
  progress60 and state/nextState1 before any frame tail. No fixture was changed.

Logs: [build](field-view-build.txt), [CTest](field-view-ctest.txt),
[view cases](field-view-tests.txt), [live trace](field-view-story.txt),
[preview](field-view-preview.txt), [conformance](field-view-conformance.txt),
[hash verification](field-view-fixtures.json).

## Inputs and next work

- Original ARM SHA256: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
- New view fixture SHA256: `0b8128eb99db5a46b8b4ae0b4408d49a6cbc8431d77d8f9dd73f898ce34e01bb`.
- The same eight FFOracle files at `build/map-transition-oracle-source` are pinned
  by [the full SHA256 manifest](map-transition-oracle-manifest.json). No expected
  outputs change; all150 actions remain pending. Newer sibling state is separate.

Next0x68 is ordinary Astra actor-command implementation. A read-only audit found
`Python/docs/development/contract_ffseraph_event_vm.md` and three field vector
families as an untracked delivery at observed FFOracle HEAD609437c. They have not
been imported here. Freeze the relevant contract/vector bytes by hash before
using their scheduler/action-wait rules; do not independently reverse-engineer
Opus's scheduler/reference/reload responsibilities. The primary mission continues
along the real field route toward its first battle request.

## Reproduction

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_view_tests.exe tests/fixtures/field_view_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map101-0.1.39.png --tick 834 --confirm-tick 533 --key-tick 700 --key-tick 800
./build/Release/seraph_oracle_tests.exe build/oracle
git diff --check
```

Native regeneration uses the existing Python runtime with `-B tools/export_field_view_arm.py`.
Changed runtime files: CMakeLists, main, field_view.{h,cpp}, field_runtime.{h,cpp},
field_story.{h,cpp}, field_walk.h. Tests: new field_view suite/fixture/exporter,
updated live lifecycle and position-suite stopping sentinel. Documentation:
handoff/progress/changelog/readme/conformance and current field/map/view boundaries.
Evidence: this report, field-view ARM report, checkpoint logs, fixture verification
and GitHub Desktop commit text. Earlier reports and native fixtures stay historical.
