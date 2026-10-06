# Native battle background and formation initialization gate (0.1.67)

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

The actual opening now installs the requested background in shared texture12,
clears the original field-element words and checks formation script1000's
initialization hook. Retain **frame4274 / Map300 / generation9 / game4 before
AppearBtlCharacter**, source62861. Last field request remains4238/common257/
block11/payload406/opcode0x50, operands150,0,0,2,31,18,2. The same scene and
pending encounter survive; this is not an independent battle fixture.

## Ordered resource ownership

After InitBtlStatus and caller ambush debt, InitBtl calls
ReadResourceImageForICP("btlbg0_0.dat",12). The native image adapter resolves
that exact key to the existing converted btlbg0_0.png,650x398. It disposes the
previous texture12/image/palette state before loading the new payload. The
FieldResources owner now retains it and its exact image/palette key. No fallback
to another background palette is allowed. Empty or failed loads cannot create
valid ownership or execute the following initializer phases.

Only texture12 and its associated palette work are replaced. Character/enemy
images, other texture/palette slots, chips, registry keys and field actors remain
owned as before. The scene's texture range35–511 preserves an existing background;
an explicit range including12 releases its payload/key. The existing native
texture/reference abstraction is reused; host allocation categories and Android
filtering/GL pixels remain presentation seams. ICP metadata is retained when
present; converted PNG extents remain explicitly measured.

The renderer reads this installed native owner and its palette. Preview setup
snapshots do not load a second image; a stale UI pixel snapshot cannot substitute
for native texture12. B still switches to the retained Map300 field stage.
Both battle actors remain hidden; stationary inspection remains labelled.

## Field element and script gate

Only the twelve bytes BC+154..15f are cleared: element, power and remaining
turns. This occurs after background load and before formation-script lookup.
Positive formation script IDs read bank0's record **hook0**, a signed BE16.
Negative hooks mean no initialization script; nonnegative hooks point relative
to that record. The main body at record+8 is a separate later monitor.

Actual script1000 has record108010 and hooks(-1,-1,-1,-1); its main body begins
108018/opcode09. The original initializer therefore starts **zero script frames**.
BC+81c0 stays-1, sequence stays-1 and flags/variables/owner turn words are untouched.
The script buffer remains referenced once. This is an original absent hook, not
an unsupported instruction acknowledged or a main body run early. A nonnegative
hook remains an explicit boundary before native frame execution; its target
can be recovered by the helper without pretending it ran.

Lifecycle order is initiative → debt → background12 → field-element reset →
absent init hook, once only. Same Sol level3/HP71/MP21 and enemy48 level2/HP43/
MP5 owners, escape frames59/debt1/zero RNG, phase0, invisible objects, clock0,
field events/banks/wallets all survive. Retry preserves background owner/pixel
addresses and all previous owners. Appearance, CheckEnemyPosition, SetStartATB,
BGM, initializer tail, formation main monitor, combat and field return remain pending.

## Evidence

Gameplay remains pinned to FFOracle0.13.0/35d1207 and original source SHA
9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12.
Three grouped native resource/reset/hook/retail checks verify exact load order,
unrelated slots, failures, range release, twelve-byte-only reset, signed hook
targets and actual script/background data. They are not new ARM vectors.
The existing real lifecycle and renderer tests prove reconnection and retry.
No gameplay fixture or expected output changes. Battle2,405/0/1,632,
field920/0/3,085; all150 whole actions pending.

[Validation](../reports/battle-background-0.1.67.md),
[pins](../reports/battle-background-fixtures.json),
[separate Opus review](../reports/fforacle-review-0.16.2.md).
Next is ordinary native character appearance, then ATB/remaining initializer
in original order. No new Opus semantic blocker.
