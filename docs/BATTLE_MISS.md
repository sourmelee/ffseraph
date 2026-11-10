# Miss display during automatic Counter — 0.1.87

The user reported an automatic Counter stopping at Tick8429/Map300. The saved
diagnostic identified `DamageActionExec requires PlayMissEfc`, with game mode4,
battle RNG178 and the Counter top message. The native damage commit already knew
when to request a miss; the live host had no miss-effect provider.

## Original presentation ownership

The new provider calls EffectPlay(bank0,entry1), using the missed actor as base,
no target, variant-1, priority7 and the actor's current weapon value. The retail
effect lasts30 ticks and owns one category0 animation beside its event layer.
It borrows the existing global texture2 and actor object. It does not load a new
font image, apply damage, change hit probabilities or reroll the result.

PlayMissEfc selects a custom rectangle at x8, y176+16*languageRows[language],
width56/height16. The six original rows are {0,1,2,3,4,-1}; English is language1,
row192. Drawing centers the rectangle at(-28,-8), preserving the original EFD
transform/color. Damage digits retain their prior15x15 size and offset.

Flip precedence remains actor byte83c, then object reverse clears bit0, then
battle flag7de8 bit2 forces bit0. The base Y anchor is clamped with
min(267-objectHeight/2,max(16,y)). The scalar damage owner subsequently marks the
controller notCheckPlaying and requests any original half-duration wait. Normal
effect evaluation and auto-release remove its controller/animation after30ticks,
while preserving the borrowed actor and global texture. No gameplay action is
acknowledged merely to bypass display work.

## Evidence and checks

Authority is the pinned original PlayMissEfc (decompile85792), custom image draw
(MtxAnmCtrl::Draw37077), and the language table at ELF0x3187b0. The original binary
hash remains4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e.
Frozen FFOracle0.19.0 presentation docs also identify bank0/entry1; the gameplay
contract stays0.13.0. No new FFOracle vectors or expected outputs are consumed.
The12 frozen dmgexec records contain no PlayMissEfc hook, so these checks are
source-derived native tests, not a new portable-vector conformance claim.

Focused tests cover six locales, flip precedence, clamped anchors, visible
read-only rendering, lifetime, borrowed ownership, missing-input and pool-capacity preflight,
original callback/commit order, unchanged HP/MP and wait flags. The live regression
starts from New Game and uses ordinary battle-menu input to exercise automatic
Counter. Exact inputs, observed state and remaining boundaries are recorded in
[the checkpoint report](../reports/runtime-continuation-0.1.87.md).

With ordinary menu confirmations at 4488, 4510, 4686, 4708, 4862 and 4884,
the actual opening produces an automatic Counter miss at completed frame 4912
(Map 300, battle clock 627, RNG 178, HP 40/19, turns 2/4). The miss releases at
4941 after 30 evaluations including its creation frame. Combat continues to
4951, retaining BSC PC 6895/opcode 0x07, packet `0705800101`: bank 5/key 0x8001,
mode 1. Its original BC+0x6e7b clear is the next ordinary implementation task.
This input path has not yet returned to field. The separate established story
regression still proves the first field/battle/field cycle and reaches Map 301.

## Stun word (0.1.209)

`PlayStanEfc` (`libjniproxy.so_new.c`:95069) is `PlayMissEfc` with three
constants changed: effect bank 0 entry 2, texture2 cell x = 80.0 and width =
72.0 (height 16 and the language row are the same). `BattleEffects::stun`
shares the miss code path. `DamageActionExec` (c:77498) plays it when result
flags `+0xbc & 0x60000000 == 0x40000000`, with the controller's elapsed set to
minus the number duration, as before. Confidence: HIGH for the constants
(decompile, test on the retail effect asset); the live path has not been
observed yet. Save states that stopped at "DamageActionExec requires
PlayStanEfc" keep that boundary on replay.
