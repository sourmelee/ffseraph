# FFSeraph0.1.83 — committed FFOracle presentation intake

2026-10-13. Starting HEAD **6ccec36c06ba6501f2bdd3e6ada357cf9f9d67a3** (0.1.82),
clean. Ending HEAD is the local commit containing this report:
`git log -1 --format=%H -- reports/battle-presentation-0.1.83.md`. No push.

## Newer FFOracle evaluation and decision

Read the actual clean FFOracle0.19.0 checkpoint
**c0cc6681b255aace4c8695688b418df374d21897**, compared with frozen0.13.0
**35d1207868f7ef3b072d0d529b5b08a56b4bdb96**. The user selected first-encounter
and field-return relevance over unrelated gameplay intake.

| New development | Decision |
| --- | --- |
| 0.17.0 Android battle presentation:600 ARM vectors/executable spec | Substantial and directly relevant; freeze and consume movement200, retain400 pending. Correct movement/effect rounding and raw-facing semantics. |
| 0.19.0 equipment rules and248 ARM vectors | Useful later for equipment/menus; no dependency for this scripted return, deferred. |
| 0.13.1–0.16.x Mobile runtime/art ports and0.18.0 workbench tooling | No new first-cycle gameplay dependency; no opportunistic intake. |
| Field runtime, event-VM/battle-core handoffs and all field fixtures | No changes from0.13.0; current return plan remains valid. |

The scoped unfreeze introduces a new committed presentation authority. Existing
gameplay inputs and expected outputs remain unchanged. No moving dirty tree was
consumed; no FFOracle/FFSmith file was edited. A later read-only observation saw
Python8082e17ff7649a45c39df2abcc6f80ed3425705b and
Enginee861dae070b0747ed1175668d4d5731dd0eefc14, both clean. These later heads are
metadata only and are not this milestone's tested authority.

## Implementation and evidence

[Native scope](../docs/BATTLE_PRESENTATION_INTAKE.md).

- Share original MovePos and object Exec between live forward/home movement,
  the actual object manager and the new replay. Signed conversion, movement
  lock, automatic/explicit duration, instantaneous jumps, animation/facing,
  drawn-position lag, completion delay and execution counters preserve the
  contract. Interpolation now uses the original fused float32 arithmetic.
- Preserve complete FFOracle object-frame expectations through FOV1. All200
  movement records are executed natively; no Python gameplay model runs in the
  engine or supplies native outputs. The replay checks return values and every
  byte of each0x1b8-byte object snapshot. The input adapter projects source colour
  into FFSeraph's packed colour owner and preserves unmodified unrepresented bytes.
- Fuse effect-bound actor animation time. The focused test checks the nonzero
  result of float32(1/3)×3−1, which separate rounding incorrectly turns into zero.
- Pass raw object-facing values through drawing. Values8/9 and values outside
  1..7 preserve identity. Axes1..3 are supported; quarter-turns4..7 explicitly
  stop until their renderer exists. No unsupported transform is silently masked.

FFOracle's pinned `battle_presentation.md`, `presentation.py` and oracle runner
are the new evidence; original source SHA-256 remains
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
No new ARM execution or independent semantic research is claimed.

## Actual opening and retained ownership

**Starting and ending boundary:5302 / Map300 / generation9**, after EndBattle /
PaletteSync, before same-frame ChangeMainFunc → BattleSceneEnd → FieldSceneInit.
No new field opcode was implemented or acknowledged. Last field instruction
remains4238/common257/block11/payload406/opcode0x50,
operands150,0,0,2,31,18,2. The original BSC F0 ending at108119 remains the cause
of phase6/result0x200; neither victory nor HP was forced.

Regression input schedule:533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200;
Attack4500, cancel4504, Attack4508, confirm target4512, then no more commands.
Sol's selected attack still completes4564 before the original scripted ending.

The exact retained state is game4/request3/requestFlag0; BattleScene0/0;
persistent SolHP10/MP21/status0, enemy48HP23, RNG144. Main1017/gates1017,
scene counter1028, scheduler715passes.21 persistent members,7 local/33 total
field events and1 suspended root remain; scene objects31/30, menus and BSC survive
for BattleSceneEnd. Images12..511 and actor template controllers remain released;
global texture2 survives. Retry and drawing do not repeat ending writes.

**Field re-entry has not occurred.** Next remains same-frame scene ownership
teardown/field controls, then0x10003 reload. Rebuild roots from persistent state;
do not resume the old battle-calling script. This is ordinary native integration
against unchanged contracts, not an Opus research blocker.

## Fixture inventory and hashes

New presentation JSON SHA-256:
`91c529ca061f469fa199861b876cc35b68c0962fdebbf80be3c82a780e0b5cf5`.
Lossless FOV1 SHA-256:
`5f2b91c6bb9a3e65376960d54fdea84d21637c9b5c7d02fea8cf2b963dd0d20f`.
[All six new source/contract/fixture hashes](battle-presentation-intake.json).

Presentation inventory **200 passing /0 failures /400 pending**; waiting poses200
and bound-object200 remain pending. The focused effect-clock/render tests do not
promote those families. Existing inventories remain native2635/0/1402,
field920/0/3085 across17 transports and350 separate effects. All150 whole-action
records remain pending. No unproven aggregate assertion total is claimed.

All eight older JSON hashes, inherited model hashes, three import manifests and
retail inputs were verified against [the prior manifest](battle-end-fixtures.json).
No existing expectation was changed. Frozen sources come from exact Git objects,
and cached input/manifest mismatches fail before replacement.

## Validation and reproduction

Release build and all **83 CTest targets pass**, zero failures (314.05 seconds).
Retail regressions pass:327 core,302 field,62 walking,792 collision and553 actor
checks. The new native presentation suite reports200/0/400. Existing field/native
inventory tests pass unchanged. No compiler warnings were reported.
`git diff --check`, prior frozen-input verification and the new transport hash
check pass. The first four affected targets also passed before the full run.

The actual opening test recorded:

```text
BOUNDARY frame=5302 map=300 generation=9 why=Battle ended; retained before ChangeMainFunc / BattleSceneEnd / FieldSceneInit
STATE game=4/3 flag=0 scene=0/0 requested_at=5302 HP=10/23 persistent=10/21 status=0 RNG=144 main=1017 gates=1017 scene_count=1028 passes=715 effects=0 bindings=0 objects=2
```

| Artifact | SHA-256 |
| --- | --- |
| `build/Release/ffseraph_narration.exe` | `0123b9c31030ffaf322e3301d032ddf1ceb12eb15bc61a1c91e36fe662963d32` |
| `build/Release/ffseraph.exe` | `19e6ddcec1708b9c600c2a52ce5bf8fe4a467c314c89322c9a21dc5be9424e76` |
| `build/presentation-validation.log` | `b09a5661a3ac62d29fda13a1c5907958df3621148a98a393fa9b5ea867cb4d29` |
| `build/presentation-attack.png` | `5eaf7625bbed4c16b20437d5a6ded0a2b9a2308ff756b052976ecd2af488dc34` |
| `build/presentation-ending-trace.log` | `a04b07cbf500397d82a6e7e33e4143b0e64e68cfeedf6345281ec5c582658301` |
| `reports/battle-presentation-intake.json` | `1e05f803644778543a247cdc2778d3598524d5143486c34947bc29fcb66dc30a` |

From FFSeraph, using the configured Python interpreter:

```powershell
python -B tools/freeze_battle_presentation.py
.\build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
git diff --check
```

The new CTest target is `battle_presentation_movement`. Existing
`battle_end_live_story` checks the actual opening/attack/ending and exact boundary.
The attack screenshot uses opening confirmations through4200 plus4500/4512
(without the cancel/reselect exercise), tick4540. It was visually inspected;
this is desktop presentation evidence, not Android pixel parity.

## Files changed

- Native behavior: `src/battle_startup.cpp`, `src/battle_startup.h`,
  `src/battle_effects.cpp`, `src/battle_render.cpp`, `src/battle_render.h`.
- Tests/intake: `tests/battle_presentation_move_tests.cpp`,
  `tests/battle_effects_tests.cpp`, `tests/battle_render_tests.cpp`,
  `tools/freeze_battle_presentation.py`, `reports/battle-presentation-intake.json`.
- Build/version: `CMakeLists.txt`, `src/main.cpp`, `src/narration_preview.cpp`.
- Current documentation: `HANDOFF.md`, `README.md`, `CHANGELOG.md`,
  `docs/PROGRESS.md`, `docs/CONFORMANCE.md`, `docs/NARRATION.md`, `docs/ROADMAP.md`,
  `docs/BATTLE_PRESENTATION_INTAKE.md`, this report and `reports/commit-0.1.83.txt`.
