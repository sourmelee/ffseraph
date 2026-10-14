# FFSeraph 0.1.84 — first live field → battle → field cycle

Validated 2026-10-14. The actual New Game opening now returns from its first
scripted encounter, reloads Map 300 through the original pending request, and
runs fresh post-battle events. This is the same story execution and persistent
party, not an independently constructed destination scene.

## Repository and authority

- Starting HEAD: `9070e0664d400d7a1aea34662c85d3dc1e01c8a5`, clean, including the
  user's `.gitignore` checkpoint atop 0.1.83. That file was preserved.
- Ending checkpoint: the commit containing this report, titled
  `Complete the first live field-to-battle-to-field cycle`. Obtain its full HEAD
  with `git log -1 --format=%H -- reports/field-return-0.1.84.md`; a commit cannot
  embed its own hash. The final delivery also records that hash.
- Gameplay: frozen FFOracle 0.13.0,
  `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
- Presentation: frozen FFOracle 0.19.0,
  `c0cc6681b255aace4c8695688b418df374d21897`.
- No new vectors imported, expected outputs edited, or vector families promoted.
  FFOracle and FFSmith were not edited. Newer sibling state was not consumed.
- [Exact input manifest](field-return-fixtures.json): **82 distinct frozen files**,
  verified against the preceding intake manifests. The original decompilation
  is included. No new whole-function ARM execution is claimed.

## Live boundary and progression

The starting retained boundary was frame **5302 / Map 300 / generation 9**,
after EndBattle and PaletteSync, before same-frame ChangeMainFunc ownership
teardown and FieldSceneInit. The last field battle request originated at frame
4238, common event 257, block 11, payload 406, opcode `0x50`.

| Frame | Proven live operation |
| --- | --- |
| 4273 | Corrected departure ordering: field tail/PaletteSync, both effect-sound stops, FieldSceneEnd, BattleSceneInit, game mode commit. InitBtl still begins at 4274. |
| 4564 | The player's selected Attack has completed through the existing native path. |
| 5302 | Original scripted ending continues through BattleSceneEnd, actual field controls/primitive allocation, and game mode 4 → 3. No extra BattleScene state-0 tick. |
| 5303 | ModeBattlePause `0x40100` advances to `0x41000`. |
| 5304 | ModeBattlePause creates the actual request `300,-1,0,0,0,1`, requesting mode `0x10003`. |
| 5305 | UpdateMode runs InitInit before UpdateSoftkey; ModeInit runs the reload bank reset and loads the pending request. Map generation becomes 10. |
| 5306 entry | Rebuilt Map 300 has 7 local / 33 total events, zero roots or waits, and an empty trigger queue. |
| 5306 execution | Fresh boot conditions run events 3, 5 and 6, stopping at **event 6 / block 5 / payload 5146 / opcode `0x13` / bytes `13ff`**. |

`13ff` requests FullHeal for every party slot. It remains unexecuted and
unacknowledged. Retrying preserves the same boundary and state. No pre-battle
event script survives or resumes after reload.

The reproducible inputs are dialogue confirmation at frames
533, 700, 800, 1360, 2000, 2200, 3000, 3200, 3600, 3800, 4000 and 4200; Attack
at 4500, cancel at 4504, Attack at 4508, and target confirmation at 4512.
The test reaches the return without further input before its retained boundary.

## Ownership and initialization implemented

The detailed implementation scope is in [BATTLE_RETURN](../docs/BATTLE_RETURN.md).

Field departure executes ReleaseScriptButton before widget finalization.
ReleaseOfEnd releases the eight primitive owners, existing ReleaseProcess
ownership, completed field-effect prepared resources, and FieldImageDispose.
The latter disposes slots 43, 108/109, 44–107, referenced resources 111–126,
and 110; invalidates chip cache keys and character image ownership; and clears
actor flag `0x8000` while preserving unrelated actor words. Old event roots,
map data, bindings and scene resources release. Persistent actors, command
buffers, party, banks and map overrides survive.

BattleSceneEnd calls EndBottomMessage, releases actual effect/object manager
payloads with their model finalizers, releases the BSC buffer, clears the
party-override alias, saves Auto selection, finalizes/deletes the main widget,
finalizes six subwidgets in ascending order and destroys their array in reverse,
then releases six sublists in ascending order and destroys them in reverse.
Borrowed lists receive both original release calls. Raw BC menu/object aliases
are preserved where the source leaves them dangling; their native owners are
actually destroyed. Unknown attached owners retain explicit boundaries.

FieldSceneInit constructs the main widget, slide pad, localized system-message
buttons 32 and 443, secondary widget, and eight real `MtxPrimitive(4,1,3276)`
owners. Each primitive has 9,828 float position cells and 6,552 float UV cells,
zero draw counts, white color, and no normal/color arrays. Allocation category 8
is restored after the original scalar stores. Desktop font measurement is
injected; headless tests supply explicit metrics.

The reached InitInit uses the existing ReleaseProcess, character/resource image
disposal, message/selection, minimap, far layer, background animation, scroll,
screen filter, sentence, effect, shake and shadow phases in established order.
This milestone places it at UpdateMode's original position before UpdateSoftkey.
It does not claim new whole-InitInit ARM verification or rewrite the already
verified MapSelect reset. Reload has its separate reset: only work 0–31 clears;
flag banks, persistent pages, aliases 32–511 and selectors survive.

Destination LoadMap rereads the actual Map 300 resources and events, skips
InitChara/InitPlayer/look replacement, reloads character images onto retained
actors, uses persistent member appearance, installs fresh animation/control
ownership and event records, clears the complete trigger queue (including the
battle-end trigger), and accumulates observer bits. Current encounter ratio,
current/battle BGM and current map-name flag survive while header copies update.
Initial scroll uses the retained look actor, offsets and map options. ModeInit
records reload kind 3 and resets the reached fade/BGM fade/menu state.

Original source was checked at BattleSceneEnd, FieldSceneInit, FieldSceneEnd,
ReleaseOfEnd, FieldImageDispose, LoadMap, UpdateMode, InitInit, ModeInit,
ResetSystemMenuButtonState, LoadMapInfo, LoadChipImage, LoadCharaImage,
ReloadEventDataOfChara, InitScroll and GameClass::ChangeMainFunc, alongside the
frozen event-VM/battle-core handoffs and field reload model.

## State proven at the retained boundary

- Persistent Sol: **HP 10 / MP 21 / status 0**; 21 persistent member records.
- Battle result remains **`0x200`**, enemy 48 retains HP 23, battle RNG use remains
  144. The formation's scripted end did not become a forced KO, victory,
  reward distribution or recovery.
- Player: event ID **125**, layer **0**, cell **(13,24)**, requested direction
  **1**, image slot **0**, look actor slot **0**.
- Rebuilt generation 10 has one fresh root retained at event 6 after boot
  execution. The reload-entry assertion independently proves zero old roots.
- The desktop capture shows the real returned forest map and actors. Its footer
  reports the field return and unfinished next story step. This was visually
  inspected; pixel parity with the original game is not claimed.

## Validation

| Check | Result |
| --- | --- |
| Release build | Passed, final compile log `build/field-return-compile5.log` |
| Complete CTest suite | **85 / 85 passed, zero failures**, 157.06 seconds; `build/field-return-ctest-final.log` |
| New battle-return contracts | 5 grouped source-derived tests passed |
| New field-scene ownership contracts | 4 grouped source-derived tests passed |
| Actual opening round trip | Passed; exact boundary/state/retry assertions in `battle_end_story_tests.cpp` |
| Existing map lifecycle target | Passed after updating obsolete deferred-departure assertions; final complete suite includes it |
| Retail data checks | 327 core, 302 field, 62 walking, 792 collision and 553 actor checks; zero failures in each |
| Frozen inputs | 82 distinct files verified; no expectation changes |
| Diff whitespace check | `git diff --check` passed |
| Desktop capture | Returned Map 300 visible, retained frame 5306 inspected |

The first full run had one failure: an older lifecycle regression expected the
game-mode request and old event trace to survive until the following frame.
Source-verified same-frame departure now releases those owners. The regression
was updated to require mode 4, completed scene initialization, no old roots,
preserved unrelated actor words, and retained encounter provenance. The focused
retest and subsequent complete 85-target run passed. No runtime bypass was added.

Portable inventories are unchanged: native **2,635 passing / 0 failures /
1,402 pending**; field **920 / 0 / 3,085** across 17 transports; 350 separately
reported effect cases; presentation **200 / 0 / 400**. All 150 whole-action
vectors and the full field_reload family remain pending. Grouped tests, retail
checks and portable vectors are not added into an invented unique total.

## Reproduction

From the FFSeraph directory, using the already frozen input directories:

```powershell
python -B tools/verify_field_return_inputs.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
git diff --check
```

The final validation used the bundled Python runtime. `build.ps1` is the complete
build/test/retail route; the separate CTest line reproduces the final parallel
suite. The report's final retail runs were executed separately after correcting
the obsolete regression. The initial build log is retained as
`build/field-return-validation.log` rather than overwritten as a false green run.

Desktop capture (the direct Attack/target input path reaches the same boundary):

```powershell
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/field-return-preview.png --tick 5400 --key-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800 --key-tick 4000 --key-tick 4200 --key-tick 4500 --key-tick 4512
```

## SHA-256 evidence

All 82 input hashes are in the linked manifest; selected authority and output
hashes are repeated here for quick identification.

| File | SHA-256 |
| --- | --- |
| Original `libjniproxy_c.c` | `9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12` |
| Event-VM contract | `a2ccad6334722142dd99200382bb9a1fe77566a5d28cb51b6bc8c788c858a9b8` |
| Battle-core contract | `212e9d2043644a4080c5ea019b2fe2b1f7e7dd75d37ed3afc9484ff83c1e4d4e` |
| `field_reload_vectors.json` | `f3787ce9e362cf165eeadf361791a424b27c634b9d80be5ca7b9c841717c31df` |
| Frozen `map_load.py` | `ee363dbb9beea0103ec33a07fabf0a10056237bdacddac169407d82e1e9ebae0` |
| `action_oracle_vectors.json` | `f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228` |
| `battle_presentation_vectors.json` | `91c529ca061f469fa199861b876cc35b68c0962fdebbf80be3c82a780e0b5cf5` |
| `reports/field-return-fixtures.json` | `4bf18b0cc0b371dbc1dc585457e3d1f5f2cc932416875bb03d6bb4191cc41b75` |
| `build/Release/ffseraph.exe` | `6dba487148f09b296ed6451cfbcdebd4916f1176034539a359b6e8fd142377c8` |
| `build/Release/ffseraph_narration.exe` | `25ca598bdde779102c7a8ce451838027783a78753171fdef858b804b16aaf0a9` |
| `build/field-return-preview.png` | `0cd95568f0ec52b175056b66d281cb3f10e154eb146bf89556c4a197f2f9b814` |
| `build/field-return-story-final.log` | `06a62b5e8e401842e24630721951f2ccf27bac99cf748e462f46328c1bc69678` |
| `build/field-return-ctest-final.log` | `8bddc64b99327e0902be83065b60f4b74c1a7ac9933b6f5216ce74ed2da4b6b4` |

## Changed files

- Build/version/UI: `CMakeLists.txt`, `src/main.cpp`, `src/narration_preview.cpp`.
- New concrete owners: `src/battle_return.{h,cpp}`,
  `src/field_scene_ownership.{h,cpp}`.
- Integration: `src/field_story.{h,cpp}`, `src/field_story_render.cpp`,
  `src/field_actors.{h,cpp}`, `src/field_battle.h`,
  `src/field_effect_player.{h,cpp}`, `src/field_modes.{h,cpp}`,
  `src/field_resources.{h,cpp}`, `src/field_runtime.{h,cpp}`.
- Tests: `tests/battle_return_tests.cpp`, `tests/field_scene_ownership_tests.cpp`,
  `tests/battle_end_story_tests.cpp`, `tests/battle_controls_story_tests.cpp`,
  `tests/battle_menu_story_tests.cpp`, `tests/battle_player_action_story_tests.cpp`,
  `tests/field_map_lifecycle_tests.cpp`.
- Current documentation: `HANDOFF.md`, `CHANGELOG.md`, `README.md`,
  `docs/BATTLE_RETURN.md`, `docs/BATTLE_END.md`, `docs/CONFORMANCE.md`,
  `docs/FIELD_MAP_LIFECYCLE.md`, `docs/NARRATION.md`, `docs/PROGRESS.md`,
  `docs/ROADMAP.md`.
- Evidence: this report, `reports/field-return-fixtures.json`,
  `reports/commit-0.1.84.txt`, `tools/verify_field_return_inputs.py`.

## Next boundary and limitations

Implement **FullHeal `0x13`** against the frozen `ffd/field/party_ops.py` and
existing `field_op` evidence, then advance this same post-battle root. This is
ordinary FFSeraph implementation, not an unresolved Opus semantic question.

This milestone proves the first scripted round trip. Repeat battle entry is
explicitly guarded until native continuation owners are rearmed. General
outcomes/rewards, live field-effect payloads at scene exit, map-name drawing and
input, event-start gating/autosave execution, free field control, full menus,
audio and save/continue remain outside this verified slice. The current
`noEventStart` and `autoSavePending` fields represent reset state only.
