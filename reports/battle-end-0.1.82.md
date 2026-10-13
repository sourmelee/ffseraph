# FFSeraph0.1.82 — live scripted battle ending

2026-10-13. Starting HEAD **70897478c5ffbb45d190b0ee766553ffaf9cb77f** (0.1.81).
Ending HEAD is the local commit containing this report:
`git log -1 --format=%H -- reports/battle-end-0.1.82.md`. No push.

## Result and exact boundary

The actual New Game opening crosses **5285/Map300 before BattleScaduleEnd**,
executes the original ending fade and invokes EndBattle. It saves Sol's actual
**10 HP/21 MP**, releases embedded actor templates and battle images, preserves
result0x200 and requests field mode3. Enemy48 remains HP23; RNG remains144.
No KO victory, reward, recovery or synthetic encounter was introduced.

Retain **frame5302 / Map300 / generation9 / game4 / phase6 / formation150**,
after EndBattle and PaletteSync, before **ChangeMainFunc / BattleSceneEnd /
FieldSceneInit** in the same frame. Game current/requested4/3, requestFlag0;
BattleScene current/requested0/0. **Field re-entry has not happened.**

Main1017 completed/gates1017/scene counter1028, scheduler715 passes.
BSC cursor108121,6111 instructions,615 popped frames, no live frame.
Last field source remains4238/common257/block11/payload406/opcode0x50,
operands150,0,0,2,31,18,2. There is no new unsupported event packet; the retained
boundary is the next lifecycle callee after the original BSC F0 at108119.

## Measured live trace

Inputs: opening confirmations533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,
4200; Attack4500, cancel4504, Attack4508, confirm enemy4512. No input after4512.

| Tick | Observed state |
| --- | --- |
| 5285 | Completed prior player-action prefix; phase6/step0, HP10/23, RNG144. |
| 5286 | End step0 has set15-tick fade and wait0x20; same-frame screen tail leaves remaining14, alpha17. |
| 5300 | Remaining0, alpha255, fade-active bit still set. |
| 5301 | Next screen tail clears fade-active bit; wait0x20 remains until its next poll. |
| 5302 before scene caller | Wait clears, end step1 requests scene4; scheduler715 passes. |
| 5302 retained partial frame | Scene4 invokes EndBattle, party writeback completes, images dispose, mode3 is requested, palette sync runs. No extra frame/tail/draw preparation occurs. |

The two actor object IDs31/30 (portable handles32/31), their object animation
bindings, battle widgets/lists and one-reference BSC buffer survive for
BattleSceneEnd. Enemy actor template controllers are released. Zero live battle
effects/bindings remain. All texture/palette slots12..511 are disposed; global
system-number texture2 survives.21 persistent members,7 local/33 total field
events and1 suspended field root remain. Retry/drawing cannot repeat cleanup.

The preview draws the original screen-B fade after menus/messages; phase6 hides
the command menu by the original drawing condition. At the retained stop it
shows the completed opaque layer without accessing freed images. This is not
evidence of a loaded field scene or a fully implemented battle HUD.

## Native ownership and source evidence

[Full source ordering and remaining work](../docs/BATTLE_END.md).
Original EndBattle order is preserved: start flags → bottom message → party
writeback → two embedded controllers per present actor →500 palette resets/
image disposals → scene/return-mode words → BGM reservation → category5 release
→ ModeChange. The existing ARM-verified recovery kernel is reused with actual
native member handles; other persistent words and actor combat stats survive.

The reached category5 allocation inventory is empty after bottom-message
release, with no formation override. This is supported by the original allocator
calls, not a generic teardown no-op. BSC/animation parent buffers are category1,
effects9, image-binding arrays10, image data11, and widgets use C++ allocation.
Those owners retain their distinct later release points. Unknown bottom-message
or formation-override owners stop explicitly.

The independently tested manager release kernel follows physical slot order:
particles → effects → objects, preserving unrelated animation nodes and field
metadata. Actual object payloads require their owner's callback. This kernel
has **not yet been called on the live return path**; whole BattleSceneEnd and
FieldSceneInit remain unfinished. There is no new Opus question.

Original source SHA-256:
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
Pinned function slices include BattleScaduleEnd, EndBattle, ReleaseEffectWork,
controller/texture release, ScreenEffectDraw/GetColor, allocator calls and
GameClass::run/ChangeMainFunc/ModeChange. The original frame order is
MainFunc → PaletteSync → ChangeMainFunc. No new ARM run is claimed.

## Frozen inputs and conformance

Authority: **FFOracle0.13.0 /35d1207868f7ef3b072d0d529b5b08a56b4bdb96**.
The existing frozen battle-core contract is checked byte-for-byte against that
commit; inherited model hashes, all three import manifests and retail inputs
are verified by `tools/export_battle_end_proof.py`.
[Complete manifest](battle-end-fixtures.json).

| Tested JSON file | SHA-256 |
| --- | --- |
| action_oracle_vectors | f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228 |
| battle_oracle_vectors | 110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae |
| bsc_vm_vectors | 5fdd2f50a5589b358afbc63b059d37783fbbcc85443a39d8ed0dfc837a0107c4 |
| command_oracle_vectors | 33ad4dfcc65be8cea05f9aee88da4d87cb2e3b5717bbc4606bbe8d355af1bc61 |
| effect_keyframe_vectors | 45b29366767470f60b221485c37b79e3b9ab93fbd1d6de63072bd00c9c003387 |
| effect_lifecycle_vectors | ada7d9a44f788020d1a4d8c2030f598a1d5087176950dc2274bb6dc305aa3284 |
| job_oracle_vectors | bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f |
| shop_oracle_vectors | dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7 |

No new vector imports, changed expected outputs or family promotions.
Native2635 passing/0 failures/1402 pending; field920/0/3085 across17 transports;
350 separate effects. All150 whole-action vectors remain pending. Focused test
groups and live-corridor assertions are not added into a unique aggregate count.

Newer sibling work advanced during this milestone. Initial read-only heads were
Python2c21b2df40c052e063a52f3c9bf018e272f27daf and
Engine47b54cfa744f31d71919a0e0ec0014cd29e6634f. The manifest's later snapshot
records Pythonc0cc6681b255aace4c8695688b418df374d21897 and
Engine8293dbaba79d631bcd1eb2bf645e6d06d8927d5c, both clean. These are observed
metadata only: neither sibling was edited or consumed as gameplay authority.

## Validation

Release build and all **82 CTest targets pass**, zero failures. The final complete
run took152.69 seconds with four workers. Retail regressions:327 core,302 field,
62 walking,792 collision and553 actor checks, all zero failures. Frozen input
verification and `git diff --check` pass. No compiler warnings were reported in
the final Release build log.

The first full run exposed one incorrect expectation in the new live test:
ReserveBGM(0,false) leaves the backend-dependent restart flag unknown when no
audio backend reports playback. The test was corrected to assert that existing
native behavior, rebuilt and passed individually; the final full82-target run
then passed. This did not change any FFOracle expected output.

The new targets prove four grouped ending/writeback/resource contracts, four
grouped manager-release contracts and one actual New Game ending corridor.
The prior player-action test retains its completed5285 prefix. The Windows
preview was captured and visually inspected at5292 (mid-fade) and5302 (retained
opaque ending and precise next-step message). No released images are drawn.

Final local artifacts (not committed):

| Artifact | SHA-256 |
| --- | --- |
| build/Release/ffseraph_narration.exe | d876758bdf90c928f6a0b719175271563e5de09ec434f42669df386246b89d82 |
| build/Release/ffseraph.exe | f534a28b5f5af2d7e460846e231624f147b34c18d5d3c0c4e4431987e01fa2af |
| build/battle-end-final-ctest.log | 86ca97a495a7a6374170aa42d02506f4500ad9ff977bfaa2bd52d1f03141fc29 |
| build/battle-end-recheck.log | d963081093ec2b1185afa3b17964bf561fe1720f5a56b48383b6e2d7c93d4d62 |
| build/battle-end-fade.png | 132a1086d7877176c2acd0d462e73c258d24bc06fc4dfa09f3d30016114b6b8e |
| build/battle-end-stop.png | 5ba6c6270fd5ebb554200afcf7bb6a59f256f3205022405948c0e0865f0385d2 |
| build/battle-end-stop.log | bcd62b9fde65dbc1233c403e2d91a08405f2ed67481f197b215faed8bc7bb744 |

Committed input manifest SHA-256:
`b78cf54628e44dc58e96fd154a65d6457f593940cfb8bf61a59a6aba4ff014aa`.

## Changed files

- `src/battle_end.h/.cpp`: live phase6, persistent-member adapter, embedded raw
  controller release and resumable EndBattle lifecycle.
- `src/battle_scheduler_start.h/.cpp`, `src/field_story.h/.cpp`: original scheduler
  and scene4 integration; retain before same-frame mode change.
- `src/battle_models.h/.cpp`, `src/field_resources.h/.cpp`: distinct animation
  payload release and exact battle image/palette disposal range.
- `src/effect_runtime.h/.cpp`: separate manager release contract for the next step.
- `src/battle_screen.h/.cpp`, `src/battle_render.cpp`, `src/narration_preview.cpp`:
  source color interpolation/packing, correct phase menu visibility, safe ending
  display and updated version/status.
- `tests/battle_end_tests.cpp`, `tests/battle_release_managers_tests.cpp`,
  `tests/battle_end_story_tests.cpp`: focused and actual-opening regressions.
- `tests/battle_player_action_story_tests.cpp`,
  `tests/battle_scheduler_start_tests.cpp`: preserve completed prior prefixes
  while moving phase6 to its real supported path.
- `CMakeLists.txt`, `src/main.cpp`: three new test targets and0.1.82 labels.
- `README.md`, `HANDOFF.md`, `CHANGELOG.md`, `docs/PROGRESS.md`, `docs/ROADMAP.md`,
  `docs/CONFORMANCE.md`, `docs/NARRATION.md`, `docs/FIELD_BATTLE_HANDOVER.md`,
  `docs/BATTLE_END.md`: current state, scope, ownership and next milestone.
- This report, `reports/battle-end-fixtures.json`, `reports/commit-0.1.82.txt`,
  `tools/export_battle_end_proof.py`: reproducible evidence and Desktop comment.

## Reproduction and next task

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
python -B tools/export_battle_end_proof.py
git diff --check
```

Use the configured Python runtime when `python` is not on PATH. Build outputs
and screenshots remain local/ignored. The interactive launcher is unchanged.
Snapshots use the opening confirmations above, Attack4500/target4512 without the
cancel detour, and reach the same ending; the live test separately checks cancel.

Next ordinary implementation: complete same-frame ChangeMainFunc teardown and
field-control initialization, then the already-specified0x10003 reload. Preserve
the map request/actors/persistent state; rebuild all field event roots and clear
the reload trigger queue. **No old battle-calling field script survives.**
General victories/rewards, positive Fusion, broader commands, full HUD/audio,
save/continue and later game routes remain outside this checkpoint.
