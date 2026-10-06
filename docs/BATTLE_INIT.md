# Native InitBtl prefix and player commands (0.1.62)

Current0.1.70 completes InitBtl on the real formation150 request at4274.
Retain **frame4275 / Map300 / generation9 / game4 before the next BattleScene
caller adopts state1 and starts fade-in**; current/requested0/1. Caller entry is source62647;
the next state1 mutation begins62667.
ReserveBGM31,false, exact tail stores, balanced allocation tags and standalone
then object managers execute in order. Actual object order31,30; embedded phases
and execution counters1,1; template phase0; stationary positions/facing and all
persistent/field/resource owners survive, no RNG. Object byte18 is release
ownership, not visibility: autoRelease=false/active=true/model draw=true.
This corrects earlier hidden-object/reveal wording. State0 scene drawing is
white; labelled setup inspection remains separate. Five grouped source/native
contracts do not promote vectors or claim whole-InitBtl ARM verification.
Battle2,443/0/1,594; field920/0/3,085; all150 actions pending. Frozen35d1207,
no new family/expectation. Next ordinary task is ten-frame scene fade-in then
BattleMain/formation monitoring; no new Opus blocker. Audio/combat/return pending.
[Current scope](BATTLE_STARTUP.md), [validation](../reports/battle-startup-0.1.70.md).
Earlier boundaries and hidden-object interpretation below are historical.

Historical0.1.69 executes original enemy rows and initial turn timing on the same
real encounter, after appearance. Sol SPD12/base12/gauge0 of1440; enemy48
SPD11/front row/gauge1568 of1568. Start26 is a sneak attack, no RNG.
Retain4274/Map300/game4 before ReserveBGM, source62864. All actor/resource/
field owners, hidden objects, phase0 and wait5/flags6 survive. Rendering/retry
remain stationary.38 existing isolated ARM timing records pass unchanged;
four grouped row/expiry/resume contracts are separate. Battle2,443/0/1,594,
field920/0/3,085; all150 whole actions pending. BGM/tail/Exec/reveal/combat/
field return follow; no new Opus question. Frozen gameplay remains35d1207.
[Current scope](BATTLE_TIMING.md), [validation](../reports/battle-timing-0.1.69.md).
Earlier boundaries below are historical.

Historical0.1.68 executes original character placement and startup wait on the same
real encounter. Sol home/current400,80/facing1 and enemy48 at156,140/facing0,
stack depths-1, wait5/flags6, no RNG. Both scene objects remain hidden until later
reveal. Retain4274/Map300 before CheckEnemyPosition.
[Current scope](BATTLE_APPEARANCE.md), [validation](../reports/battle-appearance-0.1.68.md).
Earlier boundaries below are historical.

Historical0.1.67 executes native background12, the twelve-byte field-element reset
and actual script1000's absent init-hook gate after initiative/debt. Retain4274/
Map300 before AppearBtlCharacter. No init frame/main body is started.
[Current scope](BATTLE_BACKGROUND.md). Earlier boundaries below are historical.

Historical0.1.66 executes InitBtlStatus then caller ambush debt after the completed
enemy setup, retaining4274/Map300 before native background load. Escape59/debt1,
no RNG; later phase/script/appearance/ATB remain pending. [Scope](BATTLE_INITIATIVE.md).

Historical0.1.64 creates actual enemy48/actor5/object30 through the original enemy
call after the party, using real image/animation/position/equipment ownership.
Retain4274/Map300 before InitBtlStatus. [Enemy ownership](BATTLE_ENEMY_SETUP.md),
[validation](../reports/battle-enemy-0.1.64.md). Earlier boundaries below are historical.

Historical0.1.63 completes the real Sol model/status/equipment tail and caller
count through the same initializer. It retains4274/Map300 before SetBtlEnemyParam,
actor5/enemy48. [Current player ownership](BATTLE_PLAYER_MODELS.md),
[validation](../reports/battle-player-0.1.63.md). The0.1.62 live boundary below
is historical; its prefix and command contracts remain valid.

The actual opening now executes InitBtl's work reset and enters
InitBtlPlayerParam through the existing formation150 request. It prepares
Sol's first battle actor, then stops **before SetBtlPlayerModel** at scheduled
frame4274 / Map300 / generation9 / game mode4. Last field packet remains
frame4238 / common257 / block11 / payload406 / opcode50:
`5001000001000101000201000301000401000501000600`, operands
`150,0,0,2,31,18,2`. No enemy creation, complete InitBtl, combat or field return
is claimed. Interactive confirmation timing changes the frame number.

## Frozen authority

FFOracle0.13.0 commit `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` remains
the authority. The existing frozen battle-core contract, canonical
battle_resolution.md sections10/8.16 and commands.py/progression.py models
define the implementation. No new vector file or moving sibling expectation
was imported. Thirty existing ARM `btlability` cases and thirty
`CreateMemberSelectAbilityList` cases are now native. Expected bytes are unchanged.

[Source manifest](../reports/battle-init-source-manifest.json) hashes original
InitBtl, InitBtlPlayerParam, SetBtlPlayerParam, SetBtlPlayerAbility,
CreateMemberSelectAbilityList and SetJobStatus. The existing decompile pin is
`9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12`.
Isolated ARM command/list results are distinct from source-derived initializer
and native ownership checks; whole InitBtl has not been ARM-verified.

## Ordered implementation

1. Preserve completed BattleSceneInit and its resource/UI/script owners.
2. Reset scene/tick counters, partially reset all13 actors again, clear target
   work, enemy-turn/escape work, wait/control work and screen offsets.
3. Read persistent speed settings. New Game defaults2/2 produce time90 and
   message32 from the original six-entry tables. No RNG draw occurs.
4. Clear player-completion count7dfc; partially reset the actual five party
   slots. Preserve slot indices and holes. Formation150 has no party override.
5. Read the first occupied persistent party slot0, member0. Allocate object31
   from the same scene pool; its portable handle32 is stored at actor+648.
   The native owner is present/active with visibility cleared, matching the
   original object flag0x100 before model setup.
6. Install member/side/present fields and Dimensions baseY80. Refresh
   SetJobStatus(false)'s real equipment/passive/magic chain on the same member
   owner; transfer numeric stats/vitals/row/status/critical flag; build commands.
7. Retain before the original SetBtlPlayerModel call. No player-completion
   count increment, palette call, poison timer or equipment tail is executed.

The live Sol record retains Jobless/level3, HP71, MP21, ATK12, hit100, actual
equipment20/0/0/315/0 and Counter5. Actor0 has commands1/2/3/4 enabled with -1
terminators. Other actor present bytes remain0. Actor+628/+834 are0;
hand item IDs remain-1; completion count remains0. The shared object pool owns
exactly31, leaving31 free objects. Animation/effect/particle pools remain full.
The same21 persistent member owners, monster48 definition, field event root,
map actors and captured Map300 stage remain retained. Retry cannot mutate setup.

## Command and selection quirks

The GameClass scratch list clears all128 cells and its count. It scans learned
IDs3..127 using the member named by +30 and the current shared bag side, rejects
hidden flags12, and replaces the first lower-priority matching category in
place. Replacement occurs before command-only filtering: a replacement with
command0 can displace an earlier command. Equal/lower priority entries can
remain separate. No sorting or modern deduplication is introduced.

Normal actor commands preserve duplicate IDs; each occurrence sets the shared
enable byte from that member slot's seal bit, so the last occurrence wins.
Signed command IDs retain their original alias when inside the actor image;
an out-of-owner write is an explicit unsupported hazard.

Memorandom rebuilds the command-only pool on first entry, draws at most4
choices using the unchanged pool size, retries consumed cells and marks them
-1. Cached choices and bit29 prevent rerolls. Duplicate command IDs remain.
Defend/Change are appended and enabled, while actor+2b0 excludes those two
commands. The production battle RNG uses the live runtime's existing seeded
GetRand provider; fixture zero extension remains test-only. This is PC RNG
provenance, not Android seed parity.

## Remaining boundaries

SetBtlPlayerModel / ReadBtlPlayerModel and SetStatusPal are the next ordinary
native presentation services from original source. Then finish the player
numeric tail and count, remaining party/enemy creation, initiative/escape,
background/script1000 execution, appearance/start ATB and BGM reservation in
original order. No Opus semantic blocker has been identified. Battle-return
init_reload must rebuild event scripts; no old script may survive.

[Reproducible validation](../reports/battle-init-0.1.62.md),
[fixture audit](../reports/battle-init-fixtures.json).
