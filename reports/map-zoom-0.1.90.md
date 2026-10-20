# FFSeraph 0.1.90 — native map zoom and live continuation

Validated 2026-10-20. Starting clean HEAD:
`9c6c2c68705c3134ea5b983d5317f4e51092a0a8` (0.1.89). The user asked to continue;
the previously recommended map-zoom milestone was selected. The ending commit
is the one containing this report, titled
`Execute native map zoom and continue the Map 1 story`.
Resolve with `git log -1 --format=%H -- reports/map-zoom-0.1.90.md`.

## Authority, source and inputs

Gameplay remains FFOracle 0.13.0/`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`;
presentation remains 0.19.0/`c0cc6681b255aace4c8695688b418df374d21897`.
No newer FFOracle model/checkpoint, moving sibling tree or FFSmith work is consumed
or modified. No original expected output or whole-vector family is changed.

Source authority: original InitMapZoomInfo (decompile 112856), SetMapZoom
(113028), MoveMapZoom (112940), IsMapZoomActive (110973), MoveMapProcess and
Set3DMode (101465), plus the frozen screen.py/frame.py/scheduler contract.
[Input manifest](map-zoom-fixtures.json) records exact hashes. All 82 prior input
files, five party-manifest entries, 15 Help input entries and new zoom evidence
verify. The unchanged producer JSON is compared byte-for-byte with its exact
0.13.0 committed Git blob before transport; its hash is
`4e92f9ff57f088aef831dc74f7cba4a363af669037fd96bf1fc4e144ddbe8671`.
The separate lossless FOV hash is
`77c0ee24d69a631558e1807a5d19b42b0a42f45080e170096241af5ea4db7de2`.

## Implementation and limits

[FIELD_MAP_ZOOM](../docs/FIELD_MAP_ZOOM.md) documents precise scope.
Opcode 0x72 owns the existing five field words and optional non-consuming wait
kind 0x15/trigger 0x21. Native setters, signed clamp, immediate/negative durations,
wrapped incremental tween arithmetic, active queries, trigger capacity and
overflow diagnostics follow original semantics. The live producer runs after
palette execution only in current 3D field mode; 2D and Help suspend it.
Generic acknowledgment and missing ownership are refused.

The desktop view reads Set3DMode's inverse zoom scalar through a separate flat
PC adapter. Existing unscaled inspection outputs remain unchanged. Full 3D
perspective/oblique/fog, separate far planes, Android filtering and GL parity
remain presentation seams. Native integer/VM parity does not imply those visuals
are verified. This milestone does not broaden timed oblique or other owners.

## Real story: supported zoom, next reference retained

Both existing input schedules and earlier combat/return/reload/heal/join/Help
checkpoints remain asserted. Original packet `7240000000` executes at 7852 on
the Counter route and 8212 on the established route. It writes current/from/to
3072/3072/3072 and count/frames 0/0. No wait or completion trigger is invented.
This target equals the original default; skipping the stores would still be wrong.

The same event pass continues through common 261's flags, bank writes, repeated
original calls and its original fade request. A later event reaches this new
unsupported boundary in the SAME simulation frame:

```text
Counter frame 7852 / established frame 8212
Map 1 / generation 12 / common event 281 / block 2 / payload 18943
opcode 0x3d
bytes 3d010204001f0004000000040207018900000000000000000004
Field reference target 4 requires an unimplemented service at event 281 block 2 offset 18943
```

The left operand resolves work variable 31 to member 0, type 4/index 4: signed
equipment slot 4 from the persistent member record. It remains unsupported and
unread; no comparison result or subsequent branch is guessed. The frozen
GetReferenceChara contract already describes this owner; this is an ordinary
next implementation candidate, not a new Opus semantic blocker.

The actual Map 1 request remains `1,0,66,84,1,0`, with real chip/image/animation
owners and player event 125/layer 0/cell (66,84), direction 1. Party is
`[0,6,-1,7,-1,-1,-1,-1]`, Sol HP 71/MP 21. Counter result/RNG remain 0x100/230;
established result/RNG remain 0x200/144. Retry preserves frame, every member,
party, battle words, RNG and lifecycle; no field reinitialization is replayed.

The view transition remains deferred, current 0/requested 1. The new original
12-frame fade has state/next 1/1, black colour 0x000000ff and progress/duration
12/12. The frame tail has not advanced it. The desktop capture is therefore
black under that real overlay. Final regressions verify a nonblack actual Map 1
raster underneath, no premature zoom/view commit and the full black fade output.
Do not bypass this boundary or tick the fade to make the capture look different.

## Validation

| Check | Result |
| --- | --- |
| Release build | Passed; `build/zoom-compile-final-0.1.90.log` |
| Complete CTest | **91/91 passed**, zero failures, 134.96 seconds; `build/zoom-ctest-0.1.90.log` |
| Final zoom/both routes with explicit pending-fade checks | **3/3 passed**, zero failures, 9.89 seconds; `build/zoom-final-focused-0.1.90.log` |
| Original ARM zoom records | **512 passed**: setter 256 / producer 256, 512 active queries, zero NULL accesses |
| Existing producer zoom-word projections | **300 records / 4,129 frames pass**, expected JSON unchanged; full family pending |
| Native ownership/wait/gating/raster groups | Passed: malformed/missing owners, zero/negative/timed duration, generic completion guard, non-consuming wait, 2D/3D/Help gating, hand-computed raster sampling |
| Both real story routes | Earlier checkpoints retained; exact zoom and new reference packets asserted; party/result/RNG/retry preserved |
| Existing retail suites | 327 core / 302 field / 62 walking / 792 collision / 553 actor checks pass within CTest |
| Frozen inputs | 82 prior files, five party entries, 15 Help entries and all new evidence hashes match |
| Desktop capture | `build/zoom-map1-0.1.90.png`, visually inspected at the real pending fade/reference boundary |
| Whitespace | `git diff --check` passed |

Full CTest details are preserved in `build/zoom-ctest-detail-0.1.90.log`;
final focused details are preserved separately. The 512 new ARM records compare
the complete 22-word selection image, complete trigger queue/count, overflow
diagnostic count and active result. GetBuffToWord and MATH helpers run natively;
only diagnostic printf is prescribed. Hashes, helper pin and the exact scope
are in [field-zoom-arm.json](field-zoom-arm.json).

The producer replay compares only five zoom words at each recorded frame. It
does not replay other producer state, choice state, hooks, return values or the
whole field frame. Its separate transport is not added to the registered
18-family whole-vector inventory. Registered native **2635/0/1402**, field
**1033/0/3172**, 350 separate effects, presentation **200/0/400** and all 150
whole actions pending remain unchanged. The full producer family remains pending.
Do not sum overlapping local groups or projections into a unique aggregate.

## Reproduction

With the configured Release/Windows SDK environment:

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_zoom_tests.exe tests/fixtures/field_zoom_arm.txt build/zoom-oracle/field_producers_vectors.fov ../Android/proper_obb
./build/Release/seraph_battle_miss_story_tests.exe ../Android/proper_obb
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
git diff --check
```

`tools/export_field_zoom_arm.py` reproduces original ARM evidence using the
existing frozen 0.13.0 helper snapshot and local dependency folder, never sibling
imports. Fixture SHA-256:
`a00a903a8ad87eb1d7de360e513f36c5919c66ffa050bc14665653058a05e8e1`.
`tools/prepare_field_zoom_vectors.py` makes only the lossless projection transport
from the already-frozen JSON; CMake invokes it when that transport is absent.

The Counter capture uses opening inputs
533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200, battle confirms
4488,4510,4686,4708,4862,4884, then confirmations every 120 ticks from 5040.
It requests 8000 ticks and retains the real 7852 reference boundary. The other
route retains its prior Attack/cancel input schedule. No HP/RNG/script/scene
injection drives either regression.

[Input hashes](map-zoom-fixtures.json), [artifact hashes](map-zoom-0.1.90-hashes.json),
[GitHub Desktop commit description](commit-0.1.90.txt).
Next: present persistent member/equipment references and other reasonable targets
for user choice before another implementation milestone. Never push.
