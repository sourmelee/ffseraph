# Native battle actor services (0.1.60)

Current0.1.64 also creates real enemy48 on actor5/object30, fixedSPD11, HP43/MP5,
image532/character20/sub2, texture19 and center156,140 from raw140,116. Original
equipment/count and native controller ownership execute; retain before
InitBtlStatus. [Enemy ownership](BATTLE_ENEMY_SETUP.md). Numeric leaves remain valid.

Historical0.1.63 completes actual Sol actor0/member0/object31 with image13/palette0/
sub0/texture14, embedded animation, neutral palette and real equipment tail.
Actor628/834=1,838=FFFFFFFF, hands20/0/types2/0, caller count1; the same object
remains invisible until appearance. Retain before SetBtlEnemyParam for enemy48.
[Player ownership](BATTLE_PLAYER_MODELS.md), [validation](../reports/battle-player-0.1.63.md).

Historical0.1.62 prepares actual Sol actor0/member0/object31 during
[InitBtl](BATTLE_INIT.md), with original numeric stats and enabled commands.
It stops before SetBtlPlayerModel, retaining the incomplete player count and
equipment tail. Other actors remain absent. The numeric leaves below are reused.

Historical 0.1.61 completes the remaining [native scene ownership](BATTLE_SCENE.md)
and retains before the first BattleScene frame / InitBtl. The 0.1.60 actor
contracts and prefix below remain valid; their live boundary is historical.

The 0.1.60 opening executes the numeric actor/queue prefix of
`BattleSceneInit` on its existing BattleClass image. It stops at the next
original call, `InitEffectWork(0x23)`, before scene resource/window setup and
before `InitBtl`. This is a partial lifecycle implementation, not a playable
battle or a claim that present party/enemy actors have been created live.

## Authority and scope

Authority stays FFOracle 0.13.0 / `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`:
the battle-core handoff, battle_resolution sections 2, 4 and 8.19, and frozen
actor/derive/status/magic/physical modules. Seven committed source files are
extracted into an additive FFSeraph snapshot; the sibling working tree is
excluded. [Exact pins](../reports/battle-actors-source-manifest.json).

`battle_actors.h/.cpp` implements these numeric services:

- `BTLACT::Init`: preserve bytes outside the exact frozen ranges, including
  identity/member fields, action aliases and animation blocks. Clip the defaults
  at +0x504 and +0x630 so +0x507 and +0x633 remain untouched.
- `SetMemberStatus`: signed level and resistance fields, adjusted stats, maxima,
  equipment totals and status masks. The member binding is a portable persistent
  member handle; no host or ARM pointer is serialized.
- `SetBtlEquipParam`: original hand order and early return, dominant unarmed hand,
  weapon types and dual-armed byte. Invalid/missing item owners stop explicitly.
- Enemy numeric derivation: actual monster fields, signed masks and model-sub
  byte, HP/MP, factors, innate flags, and exactly one speed draw when max > min.
  Formation position, model allocation and timed-status application are separate
  ordered services and are not acknowledged here.
- Player numeric derivation, split before the ability/model/palette calls and
  after those calls: vitals, factors, row/status, critical-state bit, poison timer,
  appearance tail and hand setup. Callers must provide those middle services;
  the split does not silently execute or bypass them.
- `CalcMyTimer`, `GetCharacterParam` and `SetUseWeaponParam`: original integer
  widths, masked hand selection, boost/side modifiers and signed hand totals.

These services reuse the existing persistent member/table image owners. They
do not create a probe party, implement actions or use FFSmith battle formulas.

## Live scene entry

The verified source range ends immediately before line 61441's
`InitEffectWork(this, 0x23)`. It installs return mode 3, clears the original wait,
menu/command queue heads and pointer tables, partially resets all 13 actor
images and sets their slot identities 0–12. It clears only the source-owned
party/target/list/window ranges. Original Mtx animation blocks remain a separate
presentation seam; no battle model/animation is currently bound to them.
[Source-range pins](../reports/battle-actors-init-source-manifest.json).

The host applies this prefix once when the actual requested game mode 4 is
applied. The retained exception prevents a second reset or field tick on retry.
Formation 150 / script 1000 / monster 48, encounter/start flags 10/26, Auto off,
all 21 member owners and Map 300's field/event/resource ownership survive.
All actor `present` bytes remain zero: `InitBtlPlayerParam` and monster creation
have not yet run. The frame stays 4274 while the engine has advanced inside
scene entry. The last serviced field source remains common 257 / block 11 /
payload 406 / opcode 0x50, executed at frame 4238.

## Evidence and limits

Eight existing `cparam` and eight `weapon` original ARM records now pass natively.
Their expected outputs and all import manifests remain unchanged. These 16 are
counted once in battle conformance: **2,345 passing, zero failures, 1,692 pending**.
All 150 action vectors remain pending. Field stays 920 / 0 / 3,085 with 17
lossless transports. No new FFOracle vector family is imported.

396 separately counted complete-image model/source cases exercise partial reset,
member copying, hand modes, enemy RNG, player numeric composition, boosted
queries and four randomized SceneInit prefix images. They are reproducible
FFOracle model projections, not new ARM execution or whole-InitBtl vectors.
The scene prefix is source composition. The player model's three isolated
ability/model/palette calls remain isolated in those cases, matching its scope.

A separate grouped retail/guard case derives from the actual Sol member and
monster 48 definition: Sol level 3, HP 71, MP 21, ATK 12, item 20; enemy level 2,
HP 43 and MP 5. This is numeric evidence and is not a live actor-creation claim.
The real opening separately proves scene-entry ordering and retained retries.

Next: implement `InitEffectWork(0x23)` and remaining original BattleSceneInit
resource/window ownership, then InitBtl's party/enemy/model/status/script/ATB
dependencies in contract order. This is ordinary implementation; no new Opus
semantic question has appeared. Battle return must still rebuild field events
through `init_reload`; no old script may survive it.

[Reproduction and validation](../reports/battle-actors-0.1.60.md).
