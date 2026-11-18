# Battle reconstruction ledger

Current0.1.68 executes original character placement and startup wait on the same
real encounter. Sol home/current400,80/facing1 and enemy48 at156,140/facing0,
stack depths-1, wait5/flags6, no RNG. Both scene objects remain hidden until later
reveal. Retain4274/Map300 before CheckEnemyPosition.
[Current scope](BATTLE_APPEARANCE.md), [validation](../reports/battle-appearance-0.1.68.md).
Earlier boundaries below are historical.

Historical0.1.67 checks InitBtl's actual bank0/script1000 initialization hook0.
Record108010 has signed hook-1: zero frames start; main108018/op09 is deferred
to the later monitor. Positive init hooks remain explicit before native frame
execution. Retain4274/Map300 before AppearBtlCharacter.
[Current scope](BATTLE_BACKGROUND.md). Whole battle frame scheduling is pending.

Historical0.1.19 update (2026-09-26): all2,137 FFOracle BSC fixture contracts now
pass in the native VM; see [CONFORMANCE.md](CONFORMANCE.md). Corrected arithmetic,
flags/status tests, random ranges/action choice, selection and explicit services
supersede corresponding old limitations below. Hook entry, ATTACK, damage/apply,
full frame scheduling and lifecycle integration remain unimplemented natively.
Their specifications are largely recovered in FFOracle; do not rediscover them.
The dated ledger and "open" research notes below are historical; current
priorities are in [FFORACLE_RECONCILIATION.md](FFORACLE_RECONCILIATION.md).

Snapshot: 2026-09-19. HIGH = directly supported by inspected source and tested
contracts/data; MEDIUM = inferred or fixture-limited; OPEN = unresolved. No
runtime comparison against the Android game has been performed.

## Source identity

All line numbers below refer to `../../Decomp/Functions/libjniproxy_c.c`.
Do not reuse them for `libjniproxy.so_new.c`: that export has different lines.
Both exports contain decompiler artifacts and duplicate import/thunk definitions.
Select the substantive function body, not the trailing forwarding stub.

| Function | Line | Use |
|---|---:|---|
| GetRand | 59726 | lazily seeds and calls imported srand/rand |
| GetBuffToWord | 61028 | signed big-endian word, now binary-verified |
| InitBattleScript | 61932 | 32 frames, stride 0x2c; clear flags/variables |
| StartBattleScript | 67981 | bank/record offsets, mode-specific entry, owner/selection |
| BattleScriptExec | 68793 | instruction decoder, continuation, yields |
| BSC_GetFlag / SetFlag | 91118 / 91229 | flag banks |
| BSC_GetValue / SetValue | 91352 / 91432 | value banks |
| BSC_SearchCharacter | 91612 | owner, party, enemy and target-list lookup |
| BSC_GetParamValue | 92849 | parameters 2..10 recovered; remaining fields open |
| BattleMain / IsBtlWait | 62884 / 63238 | end-fade update and wait gates |
| BattleScaduleEnd | 72221 | phase 6 to cleanup scene 4 |

Supporting source: `../../Mobile/Decompiled_Java_Classes/class_20.java:6875`
(`method_1036`) explicitly sign-extends a big-endian word. On 2026-09-19 the
Android implementation was verified independently: `ldrsb` plus `bfi` at ELF VA
0x382114. HIGH: signed 16-bit reads and backward branches are now implemented.
The old high-bit blocker is retired. Hook-based entry modes are still unimplemented.

IMPORTANT: Ghidra addresses in these exports are **ELF VA + 0x100000** for the
verified Android binary. Treating a decompiler address as a raw file offset
reads unrelated bytes. `reports/binary-audit.json` pins the binary hash, named
symbol anchors and ELF segment mapping; see ACTOR_PARAMETERS.md.

## Container and entry lookup

HIGH, mode 100: `section = LE32(bsc + 4 + bank*4)`;
`record = section + BE32(bsc + section + scriptId*4)`; main entry `record+8`.
Four two-byte hooks precede the main body. Other modes use these hooks or actor
flags; FFSeraph currently exposes only the unconditional mode-100 entry.

MEDIUM, archive validation: this asset has a bank-count header and end offset;
the first relative record offset equals the record-table byte length. The
harness validates that convention and bounds all accesses. Original native
loaders did not necessarily do these checks. It is not a general format proof.

HIGH, formation linkage: Toolkit `ffd/formats/form_bin.py:32` provides the
already-decoded format. Prologue bank0/formation150 is Auto-off, script1000,
enemy48. Escape is forbidden by the live encounter operand6, rather than the
formation byte. [Native handover](FIELD_BATTLE_HANDOVER.md) checks original bytes.

## Recovered state subset

| Android location | Reconstructed concept | Scope |
|---|---|---|
| BattleClass+0x81b8 | BSC buffer | original file bytes |
| +0x81c0 | frame-stack top | full stack not implemented |
| +0x81cc + frame*0x2c | bank | lookup only |
| frame+0x04 | mode | only 100 supported |
| frame+0x08 | priority, gated by +0x8130 | scheduler not implemented |
| frame+0x0c / +0x10 | owner / selected actor index | fixture-controlled |
| frame+0x14 | continuation PC | `ScriptMachine::pc_` |
| +0x874c | 128 battle flag bytes | BSC flag bank 2 |
| +0x87cc | 128 battle variable words | BSC value bank 3 |
| +0x7df4 / +0x7df8 | pending wait bits / amount | requests only, no invented timing |
| +0x7dec | battle control bits | known initialization; flag bank 5 / 0x1xxx |
| +0x6dfc..+0x6e08 | phase/substate words | F0 writes 6,0,0,0 |
| +0x6dec | requested scene | phase 6 requests 4; cleanup remains open |

The 128-byte/128-word limits derive from the 0x280-byte clear starting at
0x874c and the variable base 0x87cc. They are conservative bounds for this subset.

## Instruction subset

| Opcode | Implemented behavior | Limits |
|---|---|---|
| 00 / FF | finish mode-100 frame | other modes have unrecovered ATB/death effects |
| 01 | signed operand-relative branch | bounds-checked; ARM reader verified |
| 02 | max(waitAmount, operand), pending bit 2, yield | external scheduler required |
| 07 | set/clear/toggle flag | bank 2 and bank 5 control bits (0x1xxx) |
| 08 | assignment/arithmetic/min/max/abs | immediate, variable, life-parameter reads; variable writes |
| 09/01 | signed comparisons | true skips 2-byte branch; false is operand-relative |
| 09/04 | active character presence | explicit roster required, kinds 0/1/2 only |
| 0B | select character | same lookup limits |
| 50 | MOVE: u8 mode, s16 x, s16 y, u8 frames, for the selected actor | needs the `scriptMove` service; ignored for selection >= 13 or mode > 3 (0.1.207) |
| 11 | BOTTOM_MSG_WAIT: pending bit 0x200, yield | BattleMain clears the bit once no bottom message is open (0.1.209) |
| 51 | advance four bytes | matches the original handler's observed no-op |
| 52 | pending bit 4, yield | scheduler required |
| F0 | request phase 6 with zeroed phase counters | not a victory; isolated end driver available |

Arithmetic uses explicit 32-bit wrap for add/subtract/multiply. Division and
remainder follow the decompiled zero-divisor path (zero result). Abs(INT_MIN)
is blocked. Synthetic checks establish these reconstructed contracts, not
instruction-level or original-runtime equivalence.

Audio/message/render commands, actor parameters outside 2..10, target selection,
RNG calls, nested frames and the full scheduler are NOT implemented. Timer and
end-fade waits are recovered as bounded primitives; object/effect/input waits
remain explicit blockers. No fabricated actor stats, wall-clock units or RNG.

## Retail trace and limits

Asset `Android/proper_obb/bsc.dat` SHA-256:
`2C6265F4B71421F0D5EE0A8DF45253EA88E4991A76EC73E02C9AF8C545C2E8B1`.
`proper_obb_new/bsc.dat` has the same hash in this workspace.

Mode-100 entry for script 1000: record 108010, PC 108018.
With no roster: stops immediately at actor lookup.
With explicitly empty player party and enemy 48 active in slot 5:

1. PC 108018: player 0 absent -> branch to 108052.
2. PC 108052: enemy 48 present -> fall through to 108060.
3. PC 108060: select enemy 48 -> slot 5, PC 108065.
4. PC 108065: HP% read. With native initial HP=43/43, branch to 108086.
5. PC 108086: player 0 absent -> 108120.
6. PC 108120: FF completes the mode-100 frame.

With explicitly overridden HP=12/43 (27%), step 4 falls through to 108080,
sets bank 5 key 0x1008, then F0 at 108085 requests phase 6. The continuation is
still 108086: it must run and finish before phase dispatch. The isolated driver
then implements BattleScaduleEnd and BattleMain's end-fade path. The fade has
original count 15; due to poll-before-update ordering, scene 4 is requested on
isolated update 17. Cleanup and field return remain blocked. Control bit 11 skips
the fade; this is a different bit from the script's control bit 8.

MEDIUM: this is a deliberately constrained test scenario. It does not recover
the prologue's actual party/state, execute its other paths or validate combat.

## Newly narrowed RNG question

GetRand calls imported `srand`/`rand`, with a lazy clock-derived seed.
GameClass::Rand (145320) masks the result with 0x7fffffff and takes modulo n,
returning zero for n=0. The export incorrectly declares GetRand as void despite
consumers taking its result. Before implementing it, verify the binary return
convention and the matching Android C library algorithm. Windows `std::rand`
is not evidence of an equivalent stream. No RNG implementation was added.

## Shared action scripts and ATK_CAST payloads (0.1.207)

`sharedBattleActionScripts` (`battle_script_runtime.h`) lists the bank-1 action
scripts that run on the shared physical, magic, formula and visual owners. A
script is listed only when every opcode it contains is implemented and every
ATK_CAST payload is owned. ATK_CAST (`0x6e` sub-operation 3) follows FFOracle
`formats/battle_scripts.md`: the payload id is written to the caster and each
target goes through the ordinary magic hit test and damage owner, so any spell
record a direct cast already owns is accepted. Other payloads keep the stop
"Script ATTACK magic requires its native damage payload owner". Evidence and
the remaining stops: `reports/player-abilities-milestone-207.md`.

From 0.1.208 a record outside every family is also accepted when it has the
plain payload shape: no effect or plain HP damage / healing (mode 1 or 2, no
drain), no special code, status mode 0 or 1, any timed statuses. Those go
through `scriptPayloadDamage`, a direct port of `SetMagicDamage` for that shape
(FFOracle `ffd/battle/magic.py`). `tests/fixtures/script_payload_arm.txt` holds
1554 original `SetActionMagicAttack` runs over the 37 retail payload records;
confidence HIGH. `SetActionMagicAttack` leaves the payload id in `+0x46c`, so
the parent cast's steps 100 / 101 run with it and read no record field
(MEDIUM, decompile). Status: `reports/player-abilities-milestone-208.md`.

From 0.1.209 `scriptPayloadDamage` is replaced by `generalMagicDamage`, the
whole of `SetMagicDamage` for kinds 0–2 (HP modes 1–4, drain, undead reversal,
MP damage with the ±999 clamp, status modes 1 / 2, all timed kinds). The 1554
payload images still match through it (HIGH). Special codes, kinds above 2 and
status modes above 2 keep the payload stop. Script 147 (Aim: Legs) is admitted:
its payload 390 was already in the fixture and its remaining stop, the stun
word, is owned (`docs/BATTLE_MISS.md`).

ATTACK sub-operations 1 (INT) and 2 (MND), 14 bytes: sub, heal flag, p3, power
indirection, s16 power, base indirection, s16 base, element, race, s16 status.
They set `+0xa8 / +0xac / +0xb0` and the attack status bits, run
`SetTargetNormalMagicAttack` over the resolved targets and reset them
(`applyBattleScriptNormalMagicAttack`; 312 original images in
`tests/fixtures/script_magic_arm.txt`, HIGH). Value bank 1 reads and writes
the selected actor's script words `+0x270 + 4k`, k < 16 (the next field,
`+0x2b0`, is the command count); HIGH for the mapping (FFOracle value-bank
table), the k < 16 bound is this engine's own guard.

## Bank-0 ATK_CAST (0.1.246)

Monster AI and formation scripts (bank 0) cast through the same
`applyBattleScriptMagicAttack` resolver as bank-1 action scripts
(`BattleScriptVisualServices::sceneCast`). The decoder is unchanged: nine
bytes, nothing when the selected slot is not an actor or the magic id is not
positive, no MP payment. Retail has 73 bank-0 sites over 15 payload records
(16, 20, 22, 34, 35, 39, 44, 72, 342, 386, 388, 410, 426, 436, 474).
`tests/fixtures/script_payload_bank0_arm.txt` holds 630 original
`SetActionMagicAttack` runs over those records and all match (HIGH;
`tools/export_script_payload_arm.py --bank0`). The other ATTACK
sub-operations stay explicit in bank 0 unless their own service is bound.
A replay archived at the old "Opcode 110" stop keeps that stop
(`battleScriptSceneCastLegacyBoundary`).

## JOIN_PARTY (0.1.247)

Opcode `0x3D`, two bytes: character id. `joinBattleScriptParty` follows
`BattleScriptExec` case 0x3d (libjniproxy_c.c 69669) and FFOracle
`bsc_exec._join_party`. Nothing happens when a present actor below the active
party count already has the id, or when no such actor slot is absent.
Otherwise, for the first absent slot: `FieldClass::SetPartyMember(actor +4,
id)`, `SetBtlPlayerParam`, `BC+0x7dfc += 1`, `ResetChrAction`, `+0x638 = 0`,
`SetChrWaitAnim`, `SetChrStatusNoDisp`, `SetPlayerBasePos`, the object's
reference point at the base position with its drawn position at base x + 272,
`MoveBasePos(actor, 12, true)` and `InitATBWait`. `SetBtlPlayerParam` is the
InitBtl member sequence for one slot and reads the joining character's own
persistent member record. The decoder's roster gains the newcomer in the same
step, so the following `SELECT party_chara` finds it. Bound for bank 0 only
(retail users: monster scripts 80, 220, 577). Decompile and FFOracle model
agree (HIGH for the call order); no original ARM image was compared for this
case in FFSeraph, and battle edition 0 is assumed for the base position as in
InitBtl (MEDIUM).

## SHOW / HIDE and EVENT_START (0.1.212)

`0xdc` / `0xdd` (one selector byte) set or clear the scene object's draw byte
(+0x8e) of the selected actor (0), the party (1), slots 5–12 (2), the current
targets (3) or all thirteen slots (other); absent actors are skipped
(`BattleScriptExec`, libjniproxy.so_new.c:76768). `0xfa` / `0xfc` run
`BSC_SetEventStartParam` with revive off: act bit 24 on / off, then
`SetChrWaitAnim`, which hides the status display while the bit is set
(c:103487; FFOracle `bsc_exec.set_event_start_param`). `0xfb` (revive) keeps
the stop "Opcode 251 has not been reconstructed". Confidence HIGH; the
selector-3 list is read as BC+0x7e9c (MEDIUM). Test: `story_ops_211_contracts`.
Archived stops at opcodes 220, 221, 250 and 252 replay to their recorded stop.

## Party ACTION (0.1.213)

`requestBattleScriptPartyUse` (`battle_script_physical.cpp`) ports the side-0
branch of `BSC_SetAction` (libjniproxy.so_new.c:101313) for types 1 (magic)
and 2 (item). It needs the live frame, a selected party actor whose parent
action is pending, the record, and an explicit target in the frame
(`+0x24` mode, `+0x28` slot). It writes the mode and handle for the actor's
pass (`+0x434 + 4·pass`, `+0x448 + 8·pass`, `+0x618`), clears and re-applies
the attack-modifier bits from `0x81c8` as the enemy branch does, stores the id
and type in `+0x46c` / `+0x468` / `+0x424 + 4·pass` and sets play action 2.
Confidence MEDIUM: decompile and contract tests, no ARM run. Type 0 id 1
(Attack) goes to the existing party attack owner (`requestBattleScriptPartyAttack`,
0.1.189); other ability ids and target mode −1 (default selection) stop.

Scripts 185, 192 and 848 are admitted to `sharedBattleActionScripts` (81
scripts). `scriptRecordEnd` ends the last record of a bank at its section end
instead of reading a record that does not exist; script 848 is that last
record (HIGH, FFOracle `ffd/bsc/container.py`).

## STATUS_BITS and back-attack flags (0.1.214)

Opcode `0x37` STATUS_BITS (7 bytes: u8 field, big-endian s32 mask, u8 mode) is
inline in `BattleScriptExec` (libjniproxy.so_new.c:74964). It reads the field
word of the selected actor (fields as IF STATUS: 0 `+0xb4`, 1 `+0xb8`, 2–5
`+0x70..+0x7c`, 6 `+0x84`, 7 `+0x1a4`, 8 `+0x1a8`, 9 `+0x94`), ORs the mask in
for mode 0, clears it for mode 1, writes any other mode back unchanged, and
continues. A field above 9 or no selected actor writes nothing. FFSeraph edits
the script's status snapshot, which is written back to the actor after the
step (HIGH). Without its owner it keeps the archived stop "Opcode 55 has not
been reconstructed".

Shared action scripts now get `+0x7de8` for bank-5 keys below 0x1000, as the
escape script already did. Bit 2 is the back attack; Midareyuki picks its
effect variants on it (HIGH, BattleInitiative owns the word).

ATK_CAST payloads with status mode 2 (removal) are accepted by
`scriptPayloadRecord`: payload 57 matches 42 original profiles (HIGH). Scripts
57, 100 and 196 are admitted (84 scripts).

## Row write (0.1.216)

A value write to actor parameter 50 (`param[row(+a0)] = v`) follows
`BSC_SetParamValue` case 0x32 (libjniproxy.so_new.c:102938): the row is
`v & 1` (a negative value counts as 0) and `SetPlayerBasePos` sets the base x
of a player (`+0x63c` = 400 / 412 + 12 × slot; enemies keep theirs). There is
no `MoveBasePos`, so the model moves at its next return home. HIGH for the
writes; MEDIUM for what is drawn before that move. Without its owner the write
keeps the archived stop "Native BSC actor parameter write 50 requires its
original handler". Scripts 169 (Battle Orders) and 176 (Misty Charge) are
admitted (87 scripts).
