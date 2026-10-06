# Native battle scene ownership (0.1.61)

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

Historical0.1.67 preserves these owners and installs native background12 through
the original disposal/load order. Field-element reset and actual absent
formation init-hook gate execute before retaining4274/Map300 before
AppearBtlCharacter. [Current scope](BATTLE_BACKGROUND.md).

Historical0.1.66 preserves these owners and executes initiative/caller debt in
original order. Retain4274/Map300 before native background load; escape59/debt1,
no RNG. [Initiative scope](BATTLE_INITIATIVE.md). Earlier boundaries below are historical.

Historical0.1.65 prepares a labelled battle art preview using these retained owners
without executing any further initializer phase. UI-owned background pixels
do not install texture12 early. Both live objects remain hidden; B switches to
the captured field scene. [Rendering scope](BATTLE_RENDER.md).

Historical0.1.64 preserves completed scene/player ownership and creates actual
enemy48/object30 from the same pool. Native two-controller/image/equipment
owners finish before InitBtlStatus at4274/Map300. [Enemy ownership](BATTLE_ENEMY_SETUP.md).
The captured field stage remains retained;0.1.65 optionally displays a read-only
battle art view. Original appearance/gameplay drawing remains pending.

Historical0.1.63 preserves this completed scene ownership and finishes Sol's real
model/palette/equipment setup, retaining4274/Map300 before SetBtlEnemyParam.
[Player ownership](BATTLE_PLAYER_MODELS.md), [validation](../reports/battle-player-0.1.63.md).
Earlier live boundaries below are historical; their scene contracts remain valid.

Historical0.1.62 preserves this completed scene ownership and advances the live
initializer through Sol's numeric/command setup, retaining before
SetBtlPlayerModel. [InitBtl scope](BATTLE_INIT.md),
[current validation](../reports/battle-init-0.1.62.md). The0.1.61 boundary below
is historical; its scene ownership contract remains valid.

The real New Game opening now finishes `BattleSceneInit` on its retained
BattleClass and persistent members. It stops before the first `BattleScene`
frame / `InitBtl`: frame **4274**, Map **300**, generation **9**, game mode **4**.
No party/enemy BTLACT is present yet. This is native scene setup, not a playable
battle, completed InitBtl or whole-scene ARM verification.

## Ordered ownership

The existing actor/queue prefix from 0.1.60 executes once and is preserved.
The continuation performs these original phases in order:

1. `InitEffectWork(35)`: release shared textures **35–511** (inclusive, upper
   bound clamped to the 512-slot manager). Drop their native image payloads and
   reset texture colors/reference counts. Preserve texture slots 0–34 and all
   separate PaletteCtrl work. Keep the old field registry keys, image-info
   associations and reference metadata until field release/reload.
2. Reinitialize the same animation/object/effect/particle allocator ownership,
   with capacities **1024/32/256/512**. Restore the original descending free-list
   order. Drop native controller payloads and effect texture references; do not
   reset field effect records or borrowed field-actor associations as part of
   this call. Native controller structures are presentation representations,
   not byte-exact Mtx controller images.
3. Reset command IDs, enable arrays and sublist work at their exact source
   spans, retaining unrelated words and the pending formation request.
4. Acquire the actual reference-counted **bsc.dat** buffer, initialize all 32
   battle script records, battle flag bytes and hook work. `Get` adds no
   reference; only the last `Release` drops the bytes. No script runs here.
5. Initialize scene/input/screen scalar work, preserving Auto, encounter/start
   flags, return mode, formation/background/palette/BGM, and pending script ID.
6. Reset persistent last-command sentinels when **GC+0x1a158 != 1**. This is
   the command-memory setting; New Game initializes it to 0. It is unrelated
   to the FFL/FF5 edition. For each of four remembered target cells, nonzero
   type resets its target; type 4 also clears its payload. Preserve identities,
   names, stats, equipment, knowledge and the existing member allocations.
7. Validate the positive formation script's signed word at record+8. A negative
   value disables the script. Actual script **1000**, record **108010**, PC
   **108018**, begins `0904` and survives; it is loaded, not executed.
8. Create the native main widget, four-button slide list and auxiliary Auto Mode
   button. Load the actual English system labels in original call order:
   **471 AUTO**, **469 PAUSE**, **470 ESCAPE**, then raw **502 Auto Mode**.
   Retain list ID 100, rectangle (586,275,160,109), motion step 24 / target −100,
   the Auto-selected flag and source button rectangles/defaults. Attach the list
   and inactive/invisible auxiliary button to the widget.
9. Create and initialize six native sublists and six subwidgets. Bind their
   explicit portable handles into BattleClass, clear final scene words and
   finish setup. Host/ARM pointers are never serialized.

Menu objects and controller payloads use the battle-core contract's native
presentation seam. Their rendering/touch/command-selection behavior is a later
integration task; creation does not supply input or acknowledge battle commands.
The live system labels are plain text. A different formatted label stops
explicitly until the corresponding parser is supplied.

## Field stage and live provenance

Before releasing shared textures, the host captures one read-only raster of the
actual Map 300 owners. The stopped preview displays that retained image.
Field event roots, map data, four actor records, animation data, 65 shadow
bindings and persistent ownership remain attached; released field texture
payloads are genuinely absent. The captured image is presentation only and
does not create a replacement field scene, advance a tick or retain GPU/image
resources which the original released. Repeated drawing/retry leaves all
scene/menu/script/persistent state unchanged.

The last field request remains frame 4238 / common 257 / block 11 / payload
406 / opcode 0x50, bytes `5001000001000101000201000301000401000501000600`,
resolved operands [150,0,0,2,31,18,2]. Formation 150 / monster 48, encounter/start
flags 10/26, Auto off, return mode 3 / return map 300, wallets [300,0], party
member 0 / Sol level 3 / HP 71 / MP 21 / ATK 12 / Counter 5 remain unchanged.
All 21 persistent member owners and actual 640/512/645 item/magic/monster tables
survive. No battle outcome or field return is claimed.

## Authority and verification limits

Frozen FFOracle **0.13.0 / 35d1207868f7ef3b072d0d529b5b08a56b4bdb96** remains
authority: battle-core lifecycle stages 2–3, canonical battle_resolution §8.18
and its presentation seam. No newer sibling expectation or new vector family
is consumed. Source details use the existing pinned original decompile; exact
function/range and retail script hashes are in the
[scene manifest](../reports/battle-scene-source-manifest.json).

32 randomized complete BattleClass images compare the native numeric continuation
with **331 direct stores extracted from the original source**. Five separate
grouped source/ownership checks cover texture selectivity, allocator lifetime/
order, command-memory/typed resets, scalar preservation and actual script/UI
ownership. The existing real opening regression proves installation and retry.
These are source/native tests, not new ARM executions or unique gameplay vector
passes. Battle stays **2,345 passing / zero failures / 1,692 pending**; all
150 actions pending. Field stays **920 / 0 / 3,085**, 17 lossless transports.

Next: implement the frozen InitBtl dependencies on these owners: real party/enemy
derivation, ability/model/status ownership, script execution, initiative and ATB.
This is ordinary native implementation. No new Opus semantic blocker has
appeared. Eventual field return must run init_reload and rebuild all scripts.

[Reproduction and validation](../reports/battle-scene-0.1.61.md).
