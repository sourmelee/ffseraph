# Drake completed in 0.1.247

Starting commit `fc8bb15`.

## Original failing boundary

After 0.1.246 both asset sets stopped in Formation 50 (Map 405) at
frame 396168, state `5969060871874264970`, 74674 RNG draws:

    BattleScene retained Native BattleScriptExec retained pc=9766 opcode=61
    owner=5 selected=5: Opcode 61 has not been reconstructed

PC 9766 (`0x2626` in bank-0 script 80) is `3d 09`: `JOIN_PARTY 9`
(Barbara). The party has four members; actor slot 4 is absent.

## Root cause

Opcode `0x3D` had no decoder case or owner.

## Implementation

- `battle_script.cpp`: case `0x3d`, two bytes, service `joinParty`.
- `joinBattleScriptParty` (`battle_script_runtime.cpp`): the search for a
  present duplicate, the first absent party slot, the member counter,
  `ResetChrAction`, `+0x638`, `SetPlayerBasePos` and the callee order of
  `BattleScriptExec` case 0x3d (libjniproxy_c.c 69669).
- `FieldStoryRuntime`: `FieldClass::SetPartyMember(int, int)` through the
  existing party table, `SetBtlPlayerParam` through the InitBtl member
  sequence (object, numbers, model, palette, tail), and the entrance:
  drawn from base x + 272, `MoveBasePos(actor, 12, true)`.
- The decoder roster gains the joined actor inside the step; `sync`
  matches actors by slot instead of index.
- A replay archived at the opcode-61 stop validates with the service off
  (`battleScriptJoinLegacyBoundary`).

## Verification

- Decompiled case 0x3d, `ResetChrAction`, `SetPlayerBasePos`,
  `MoveBasePos` and `FieldClass::SetPartyMember` read directly;
  FFOracle `bsc_exec._join_party` gives the same order.
- `battle_script_runtime_contracts`: 28 groups pass. The new group checks
  the callee order, the counter, `ResetChrAction` bytes, the two-byte
  length, zero RNG draws, the following `SELECT`, the two no-op cases,
  an out-of-image record address, the archived boundary and bank 1.
- `title_checkpoint_contracts` passes (checkpoint runtime range).

**Not done:** no original ARM image of case 0x3d was compared in
FFSeraph; no rendered frame of Barbara's entrance was compared with the
original; the Windows build and full CTest set were not run.

## New campaign boundary

`build/scenario2-244/cave-405.ffsave-entry-405.ffsave`, route driver
`build/drake-245/route.cpp`, arguments `<assets> <entry> -1 -1 <out> 3000`.
Android and Mobile logs are identical:

    start frame 394156 map 405 13,11
    formation 50 entered 394580
    formation 50 returned 396297
    frame 396479 map 405 mode 3 fingerprint 8763402852715527353 rng 74675
    STOP Jump destination needs native moving/turning queue evaluation
    (last field source: event 7 block 25 offset 6081)

Independent recovery route, as in 0.1.246.

## Remaining uncertainty

- Battle edition 0 is assumed for `SetPlayerBasePos` and the join base y,
  as InitBtl does today.
- The joining member record is whatever the save holds for character 9;
  FFOracle lists the retail source of that record as an open question.
