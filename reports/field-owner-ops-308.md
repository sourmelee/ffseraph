# Event ops 0x0d, 0x14, 0x16, 0x28, 0x40, 0x54, 0x55, 0x6f and 0xaa, 0.1.308

FFArchitect's event-coverage census found nine retail opcodes that FFSeraph
0.1.307 did not dispatch (248 packets in 1.2.0). The owner approved
handlers for all nine. FieldMachine now dispatches 89 opcodes.
`ffseraph --field-capabilities` lists four of the nine as `pending_owners`.
Each of these four runs its command, wait and mode request. The story then
stops when the field mode machine calls the owner FFSeraph does not yet have.

| op | name | behaviour | stops at | evidence |
|---|---|---|---|---|
| 0x0d | LearnForgetAbility | bit 1 selects the bag's ability table (GameClass+0x214f4 + bag·0x10), followed by SetJobStatus for every member record. Otherwise it changes member +0x9c, then runs InitMemberAbilitySlot(m, false) and SetJobStatus(m, false). Bit 0 learns or forgets. Abilities ≥ 128 do nothing. | — | HIGH: `.so` c:139628, 157841, 160825, 160923; 22 exact ARM `prog` records; 3 records that write past the owned tables are refused |
| 0x14 | SetPartyFormation | InitEntryPartyMember, then one entry bit per id 0..23. Larger ids only print. | — | HIGH: c:139829, 120467, 120483; 31 ARM `party` records |
| 0x16 | OpenPartyMenu | wait kind 0x14 with next mode 0x30001 and the extra flag; byte 1 is unread | `MenuClass::MenuInit(7)`, the party-select menu | HIGH: c:139841; 13 ARM `dialog` records |
| 0x28 | UpdatePaletteChange | `UpdatePaletteChange(0, kind, selection)` visits each selected slot 44..511: running changes pause, others restart. There is no wait. | — | MEDIUM-HIGH: c:140362, 123666; Mobile `method_384(0)`; no ARM vector |
| 0x40 | RandomJump | block = entry `GameClass::Rand(n)`. `Rand(0)` consumes no draw and reads entry 0. | — | HIGH: c:140610; 26 ARM `vmop` records with RNG use |
| 0x54 | WaitBattle | SetNextMode(0x100000), with no wait. MoveEvent's scene-change check drops the popped record. | the field end mode 0x100000 | HIGH for the frame: c:140681; 11 ARM `dialog` records. The record drop follows FFOracle `scheduler.py` |
| 0x55 | MovePlayer | It reads 5 words via ReadScriptVariableParamsOfShort and sets FC+0xdc10 = map. It then calls `SetCharaPosition(player, layer, x, y, dir)`, which sets z = 0, does not clamp and validates the direction table. It waits for kind 0x14 with mode 0x30006 and the extra flag. | `GameClass::StartSaveScene(5)` | HIGH: c:140685, 114469; scheduler side FFOracle `scheduler_ops.py` (ARM) |
| 0x6f | MargePartyData | bag 0's gil is the 32-bit sum of the three wallets, capped at 99 999 999; the other two wallets become 0. MargeItem merges bags 1 and 2 into bag 0 (0..99; type 0x19 is dropped) and sorts all three bags. Bags 1 and 2's magic and ability tables are ORed into bag 0's, then cleared. The bag in use becomes 0. | — | HIGH: c:141059; 55 ARM `pdata` records (synthetic sort-order tables) |
| 0xaa | OpenSpecialMenu | wait kind 0x14 with next mode 0x30007 and the extra flag | `MenuClass::MenuInit(0x10)` | HIGH: c:141395; 18 ARM `dialog` records |

`c:` lines refer to `Decomp/FFV_FFD_compare/libjniproxy.so_new.c`. The ARM
records are FFOracle 0.13.0 fixtures (commit `35d1207`), the same pin as the
other event-oracle transports. `prog` and `pdata` are imported separately into
`build/progression-oracle`, and the frozen seventeen-family transport is
unchanged.

## Owners and persistence

* The entry bits live in `BattlePersistentState::entryMembers`. Native saves
  carry them in a required `ENTR` chunk, written only when the entry list is
  not empty. Older saves load unchanged. A build older than 0.1.308 reports
  that a save with `ENTR` needs a newer FFSeraph.
* Checkpoint fingerprints gain `ScriptAbility308` (the shared ability tables
  after op 0x0d) and `PartyEntry308` (non-empty entry bits). Neither marker
  exists before these ops run, so earlier fingerprints are unchanged.
* SortItem takes the sort-order table as a parameter. FFSeraph passes the retail
  table, and the ARM replay passes the synthetic tables. The row computation is
  now 32-bit, as in the original. It was a C++ `int` subtraction and can now
  wrap for extreme sort-mode words.
* MovePlayer validates the direction before any mutation. A member id ≥ 24 or
  a bag ≥ 3 in op 0x0d is refused. The original writes past the owned tables
  there, and no retail script does.

## Validation

Linux GCC 13, Release build of every target:

| test | result |
|---|---|
| `field_owner_ops` (decode, owners, dispatch, `SetCharaPosition`, `ENTR` round trip) | passed |
| `field_owner_ops_arm_contracts` | 22 exact + 3 refused 0x0d, 55 0x6f, 26 0x40 and 42 0x16/0xaa/0x54 records passed |
| `field_party_join_contracts` | 113 0x18 and 31 0x14 records passed |
| `field_capability_manifest` | 89 dispatched; the nine former stoppers are included |
| full CTest without retail data | 188 of 190 passed. `effect_contracts` needs the sibling `libjniproxy.so`, and `battle_presentation_movement` needs other FFOracle commits. Both are environment limits |

The retail story, replay and native-save suites still need the Windows checkout
with the extracted Android data. No archived replay or report names a boundary
at any of these nine opcodes.
