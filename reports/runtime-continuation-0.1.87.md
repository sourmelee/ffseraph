# FFSeraph 0.1.87 — automatic Counter miss and Map 301 continuation

Validated 2026-10-19. This checkpoint closes the user's reported PlayMissEfc
stop and the already underway disabled-map-layer implementation. It preserves
both real execution paths and records their different next boundaries.

## Repository and authority

- Starting HEAD: `c2890fbb78de3e9b44b2c8f83ebcc5a148f3dabf`, version 0.1.86.
  The 0.1.87 work was in progress when the user reported Counter; this checkpoint
  finishes that existing work rather than discarding it or piling up versions.
- Ending HEAD: the commit containing this report, titled
  `Render automatic Counter misses and advance the Map 301 motor`.
  Resolve with `git log -1 --format=%H -- reports/runtime-continuation-0.1.87.md`.
  The delivery message supplies its hash; a commit cannot embed its own hash.
- Gameplay: FFOracle 0.13.0, `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
- Presentation: FFOracle 0.19.0, `c0cc6681b255aace4c8695688b418df374d21897`.
- No new FFOracle intake, vector promotion or expected-output change. FFOracle
  and FFSmith were not edited. The disabled-layer exporter imports only a helper
  extracted from the pinned commit, never the concurrent sibling working tree.

## Automatic Counter: reported failure and actual reproduction

The user's saved stop was Tick 8429 / Map 300 / formation 150, game mode 4,
`DamageActionExec requires PlayMissEfc`, with the automatic Counter top message.
The saved state had RNG consumption 178 and actor turn counts 2/4. Its diagnostic
was preserved locally as `build/counter-user-stop.txt` before preview captures.

The native scalar damage phase already requested a miss when appropriate;
the live runtime lacked its presentation provider. This change connects the
original PlayMissEfc behavior, without changing attack results or random draws:

- Play retail bank 0/entry 1, using the missed actor as borrowed base, no target,
  variant -1, priority 7 and the actor's current weapon value.
- Borrow startup texture 2; select x=8, y=176+16*languageRow, width=56, height=16.
  Original language rows are `{0,1,2,3,4,-1}`; English uses y=192.
- Center at (-28,-8), retain original keyframe transforms/colors, flip precedence
  and Y clamp. Existing damage digits keep their 15x15 default rectangle.
- The damage owner applies notCheckPlaying and any original half-duration wait.
  Normal evaluation releases the effect controller and its one animation after
  30 ticks; borrowed actor and texture owners survive. No temporary image is loaded.
- Missing language/texture/actor or exhausted required pools remain explicit
  boundaries before ownership mutation, rather than invisible successful effects.

Authority: pinned original `PlayMissEfc` (decompile line 85792), custom image draw
in `MtxAnmCtrl::Draw` (37077), language table at ELF offset 0x3187b0, actual retail
effect/animation data, and frozen presentation documentation. The twelve frozen
dmgexec records contain no PlayMissEfc hook: these are **source-derived native
tests**, not portable-vector promotion or a new whole-action verification claim.

The regression starts New Game, uses the usual opening confirmations, then six
ordinary menu confirmations at **4488,4510,4686,4708,4862,4884**. No actor, HP,
RNG, battle-script or scene state is injected. It proves:

| Observation | Actual result |
| --- | --- |
| First battle begins | Completed frame 4274, Map 300, formation 150 |
| Automatic Counter miss | Completed frame 4912, battle clock 627, RNG 178 |
| Actors at miss | Sol HP 40, enemy HP 19; turn counts 2/4 |
| Display ownership | Real enemy object, English 56x16 rectangle, borrowed texture 2 |
| Rendering | Read-only; battle words and RNG unchanged |
| Completion | Frame 4941, 30 evaluations including creation frame; owners released |
| Continued combat | Frame 4951, RNG 230, next BSC instruction retained |

The reproduction has the same RNG/turn pattern as the user's stop. Its absolute
frame differs because dialogue and menu timing differ. This is a deterministic
reproduction of the same automatic-miss path, not a replay of every user input.

Exact retained next battle boundary:

```text
frame 4951 / Map 300 / game mode 4 / formation 150
BSC PC 6895 / opcode 0x07 / owner 5 / selected 5
packet 0705800101: bank 5, key 0x8001 (signed -32767), mode 1
```

This instruction clears BC+0x6e7b, controlling victory fanfare/party victory
motion. The flag remains 1 at the stop; the preceding packet at 6890 has already
set result bit 0x100. The next packet at 6900 is F0. Tests assert the real cursor,
incomplete trace record, raw bytes, flag/result and unchanged state on retry.
Saved frame PC is not substituted for the local cursor. The Counter input path
**has not yet completed battle return**. This is ordinary implementation covered
by frozen `battle_scripts.md` and `bsc_exec.py`, plus original BSC_GetFlag/SetFlag;
there is no new Opus question.

## Established story route: disabled layer and destination state

The separate first field/battle/field regression retains all earlier assertions:
actual selected Attack, scripted ending, EndBattle writeback, scene ownership
release, real Map 300 reload with fresh event roots, FullHeal, Diana/Glaive joins
and the pending Map 301 request. No lifecycle is replaced by a synthetic scene.

Starting boundary was **frame 7937 / Map 301**, in the actor motor after common
280/block 2/payload 18619/opcode 0x57 returned. Disabled tile planes now select
chip 0 from the real chip owner instead of failing the terrain guard. Their tile
storage is ignored; independent effect-plane precedence remains intact. The
existing motor runs, including its elapsed and animation updates. Wrapping,
attribute planes and unsupported layer transitions retain their guards.

New evidence: 120 lookup records and 96 full motor records, **704 original ARM
calls, zero helper stubs, zero NULL accesses**. The native replay compares all
50 actor words, destination, active result and animation fields for the motor
records. Seven grouped tests additionally cover ownership/guards and retail Map
301. Layer-changing lookup records do not claim layer-transition motor support.
The prior 576 motor fixture is unchanged. A repeat export was byte-identical.

Exact retained next field boundary:

```text
frame 7977 / Map 301 / generation 11
event 1 / block 2 / payload 232 / opcode 0x76 / packet 76000000
ShowHelpDialog(0,0,false), still unexecuted
```

The real pending request `301,0,0,0,1,0` loaded Map 301 at 7936. Requested direction
1 remains, rather than header default 0. Destination is the actual 2x2 blank map,
four disabled planes, decoded chip image 2/palette 0 and player event 125/slot 0,
layer 0/cell (0,0), image 0, control member 0 with real animation bindings.
Party remains **[0,6,-1,7,-1,-1,-1,-1]**. Sol HP 71/MP 21, result 0x200 and RNG
144 survive. No destination NPCs are fabricated. Retry preserves the boundary.

ShowHelpDialog is already described by frozen field dialog contracts: actual
help-menu ownership/presentation, mode 0x30004 and wait kind 0x14 are the next
field task. It must not be acknowledged as a no-op. This too is ordinary native
implementation, not new original-engine research.

## Validation and counts

| Check | Result |
| --- | --- |
| Release build | Passed; `build/runtime-compile-final-0.1.87.log` |
| Complete CTest | **89/89 passed**, zero failures, 157.80 seconds; `build/runtime-ctest-0.1.87.log` |
| Focused effects and damage | Five grouped contracts in each executable, including new miss cases |
| Disabled planes | Seven grouped tests, 120 ARM cells, 96 full ARM motor chains, zero failures |
| Actual New Game regressions | Both Counter continuation and established field/battle/field route pass |
| Existing retail checks | 327 core, 302 field, 62 walking, 792 collision, 553 actor checks; zero failures |
| Frozen input verification | All 82 prior files, five separate party-manifest entries and six ARM/source/helper/exporter/fixture hashes match |
| Visual checks | Inspected `build/runtime-counter-miss-0.1.87.png` at 4920, showing MISS!! during ongoing battle; `build/runtime-map301-0.1.87.png` at the 7977 retained help boundary |
| Whitespace | `git diff --check` passed |

The Map 301 capture is black because the actual destination is a blank transition
map and help presentation is still unsupported. The capture is not a claim of
full-game pixel parity. Final CTest detail is retained in
`build/runtime-ctest-detail-0.1.87.log`; it includes both precise live traces.

Frozen inventories are unchanged: native **2635/0/1402**, field **1033/0/3172**
across 18 transports, 350 separately reported effects, presentation **200/0/400**.
All 150 whole-action vectors and all 200 field_op records remain pending. The
113 previously passing party records retain their exact scope. Test groups,
ARM calls, vector records and overlapping suites are not added into a unique
total or a full-game completion percentage.

## Reproduction

From the FFSeraph directory, with the existing configured Release toolchain:

```powershell
& ./build/player-compile.ps1
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_battle_miss_story_tests.exe ../Android/proper_obb
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
./build/Release/seraph_disabled_layer_tests.exe ../Android/proper_obb tests/fixtures/field_disabled_layer_arm.txt
python -B tools/verify_field_return_inputs.py
git diff --check
```

The build helper is a local ignored convenience for the installed Visual Studio
environment; standard `cmake --build build --config Release` is equivalent when
the child environment has no duplicate Path/PATH entries. The ARM exporter
reproduction is documented in [FIELD_DISABLED_LAYER](../docs/FIELD_DISABLED_LAYER.md).

Opening confirmations shared by both real-story tests:
533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200.
Counter adds the six menu presses listed above. The established route instead
uses Attack 4500/cancel 4504/reselect 4508/target 4512, then confirmations every
120 frames from 5400 through 7920. Desktop capture uses direct Attack 4500 and
target 4512; it reaches the same field boundary.

## Files and exact hashes

Runtime: `src/battle_effects.cpp/.h`, `src/field_story.cpp`, `src/field_walk.cpp`.
Version/targets: `CMakeLists.txt`, `src/main.cpp`, `src/narration_preview.cpp`.
Tests: battle effects/damage/end-story, new battle miss-story and disabled-layer
tests, plus `tests/fixtures/field_disabled_layer_arm.txt` and its exporter.
Documentation: HANDOFF, CHANGELOG, README, PROGRESS, CONFORMANCE, ROADMAP,
NARRATION, BATTLE_RETURN, FIELD_MOTOR, new BATTLE_MISS/FIELD_DISABLED_LAYER,
this report, ARM manifest, artifact hashes and Desktop commit text.

All 82 prior input files reverify against [field-return-fixtures.json](field-return-fixtures.json).
The five entries in [party-join-intake.json](party-join-intake.json) also reverify.
[field-disabled-layer-arm.json](field-disabled-layer-arm.json) pins the new fixture,
frozen helper, original binary, decompile and exporter. Artifact hashes are in
[runtime-continuation-0.1.87-hashes.json](runtime-continuation-0.1.87-hashes.json).

| Input | SHA-256 |
| --- | --- |
| Prior input manifest | `4bf18b0cc0b371dbc1dc585457e3d1f5f2cc932416875bb03d6bb4191cc41b75` |
| Party JSON | `654099e329a986cc07e43075f668a57c1833d3decc36934df5928e258c48c812` |
| Party FOV | `319455e6fc9d46fa98f08e9c6d4bb903fb679af5cf17679bafd0a4a660ede8f3` |
| New disabled-layer ARM fixture | `d04e6da9c7570e8ccdd6095f8c26e374d348621eb56897626e41e3afc653b05b` |
| Existing motor ARM fixture | `7359a4fe3af5b48369daacbdca55674c0e9455d14fac9b4a94d5ffb98ef7e863` |
| Original binary | `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e` |

## Remaining limits

The recommended next small milestone is the reached bank-5 flag mutation, then
continue this actual Counter route. Help-dialog ownership is the other immediate
candidate on the established post-battle path. Neither needs broad Opus research.
An exploratory no-Attack schedule also reaches the existing
`BattleSceneEnd requires remaining effect texture-binding finalization` boundary
(frame 5186/RNG 140); this checkpoint does not claim every input-dependent ending
is implemented. Repeat encounter rearming, broader combat/results/progression,
free field control, full HUD/audio and save/continue remain on the roadmap.
