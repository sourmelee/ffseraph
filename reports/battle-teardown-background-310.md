# Battle teardown, Chaos Elgo's background ops and the battle manifest, 0.1.310

Owner-approved 2026-12-09. `c:` lines refer to `Decomp/FFV_FFD_compare/libjniproxy.so_new.c`.

## Effects still bound when a battle ends (the 0.1.307 Shango stop)

0.1.307 stopped after Shango's Voltage Cross with "BattleSceneEnd requires remaining effect
texture-binding finalization". The original has no such check:

* `BattleClass::ReleaseEffectWork` (c:63410) visits every MtxEfcCtrl pool slot and calls
  `MtxEfcCtrl::Finalize` on each one still in use, then reinitializes the pool.
* `MtxEfcCtrl::Finalize` (c:40029) returns each owned texture reference with
  `MtxTextureManager::FreeReferenceWork`, and finalizes a nested controller only while it is
  still in use.

`BattleEffects::releaseRemainingBindings` now does the same before the pools are reset: every
binding still present (protected waiting effects, background effects or ordinary ones) returns
its texture references once, nested children first. Confidence MEDIUM-HIGH (decompile; the
pool reset itself was already implemented). A session saved at the old stop replays its
failed tick with the stop retained, then continues without it (`battleEffectTeardownLegacyBoundary`).

Not run here: the Shango continuation itself needs the Windows checkout and
`build/campaign-file2/v307/shango-android/stopped-session.ffsave`.

## LOAD_BG (0x34) and BG_EFFECT (0x36)

Only Chaos Elgo's script (monster 578, formation 12:13) uses them: LOAD_BG `btlbg19_0/1/2` and
one BG_EFFECT (slot 0, kind 3, entry 232).

* LOAD_BG (c:74685): `ReadResourceImageForICP("btlbg{a}_{b}.dat", texture 12)`, then BC+0x15c
  and BC+0x154 (8 bytes) = 0, the battlefield element. The key words BC+0x7dc8 / +0x7dcc are
  unchanged; the battle draws the script's texture 12.
* BG_EFFECT (c:74831): mode 0 calls `SetBtlBgEffect(slot, DAT_004187c8[kind], entry, variant)`
  with the table {1,…,6}; other modes free the slot (the inlined `FreeBtlBgEffect`).
* `SetBtlBgEffect` (c:85324): frees the slot's effect, then `EffectPlay(bank, entry, no base,
  no target, variant, draw order slot ? 7 : 0, no weapon)`, clears byte 0x19 (the effect
  manager no longer runs it), sets byte 0x1c (protected) and stores it at BC+0x28 + 8·slot.
* `BattleMain` (c:64690) runs `MtxEfcCtrl::Exec` on slots 0 and 1 directly. `Exec` (c:39952)
  evaluates and advances the clock; with no event control it records no sound or flash.

FFSeraph accepts slots 0 and 1 (the two BattleMain runs; BattleSceneInit clears BC+0x28 / +0x30)
and refuses others. Confidence MEDIUM-HIGH (decompile; FFOracle's `ai` vectors cover the state
effects).

## Battle capability manifest

`ffseraph --battle-capabilities` prints `ffseraph.battle-capabilities/1`: the opcodes
`ScriptMachine::step` interprets (probed with every hook trapped: 66 bytes, every retail opcode)
and the admitted bank-1 action scripts. FFArchitect's battle-script viewer reads it.

## World Map arithmetic (ARM)

FFOracle 0.43.18's `tools/worldmap_oracle.py` ran `ExecWorldMap` on the original code. The
centring uses two fused multiply-adds; `FieldWorldMap::center` and `point` now use `std::fma`.
20 of the ARM vectors are replayed in `field_owner_ops`. The field end (`ModeEnd`) is
ARM-verified too and already matched.

## Validation

Linux GCC 13, Release build of every target:

| test | result |
|---|---|
| `battle_weapon_atlas_contracts` (incl. teardown releasing protected, nested and ordinary bindings) | passed |
| `battle_main_tail_contracts` (background slots 0 then 1, bad handle refused) | passed |
| `battle_script_runtime_contracts` (LOAD_BG / BG_EFFECT, bad kind, missing owner) | passed |
| `battle_capability_manifest` | 66 opcodes; the six without an interpreter case have no retail use |
| `field_owner_ops` (World Map ARM vectors) | passed |
| full CTest without retail data | 189 of 191 passed; `effect_contracts` and `battle_presentation_movement` are environment limits |

Still to run on Windows with the Android data: the retail story and replay suites, the Shango
continuation from the stopped session, and Chaos Elgo's battle when the story reaches it.
