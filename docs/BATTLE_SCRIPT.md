# Battle reconstruction ledger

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
| GetBuffToWord | 61028 | big-endian word; signedness unresolved in C export |
| InitBattleScript | 61932 | 32 frames, stride 0x2c; clear flags/variables |
| StartBattleScript | 67981 | bank/record offsets, mode-specific entry, owner/selection |
| BattleScriptExec | 68793 | instruction decoder, continuation, yields |
| BSC_GetFlag / SetFlag | 91118 / 91229 | flag banks |
| BSC_GetValue / SetValue | 91352 / 91432 | value banks |
| BSC_SearchCharacter | 91612 | owner, party, enemy and target-list lookup |
| BSC_GetParamValue | 92849 | next actor-state dependency |

Supporting source: `../../Mobile/Decompiled_Java_Classes/class_20.java:6875`
(`method_1036`) explicitly sign-extends a big-endian word. That supports a
signed-reader hypothesis but is not Android assembly verification.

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
already-decoded format. Prologue bank 0 / formation 150 is no-escape, script
1000, enemy 48. The native probe checks this against original bytes.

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

The 128-byte/128-word limits derive from the 0x280-byte clear starting at
0x874c and the variable base 0x87cc. They are conservative bounds for this subset.

## Instruction subset

| Opcode | Implemented behavior | Limits |
|---|---|---|
| 00 / FF | finish mode-100 frame | other modes have unrecovered ATB/death effects |
| 01 | operand-relative branch | high-bit offsets blocked pending signedness proof |
| 02 | max(waitAmount, operand), pending bit 2, yield | external scheduler required |
| 07 | set/clear/toggle flag | battle bank 2 only |
| 08 | assignment/arithmetic/min/max/abs | immediate reads and battle variables only |
| 09/01 | signed comparisons | true skips 2-byte branch; false is operand-relative |
| 09/04 | active character presence | explicit roster required, kinds 0/1/2 only |
| 0B | select character | same lookup limits |
| 51 | advance four bytes | matches the original handler's observed no-op |
| 52 | pending bit 4, yield | scheduler required |

Arithmetic uses explicit 32-bit wrap for add/subtract/multiply. Division and
remainder follow the decompiled zero-divisor path (zero result). Abs(INT_MIN)
is blocked. Synthetic checks establish these reconstructed contracts, not
instruction-level or original-runtime equivalence.

Audio/message/render commands, actor parameters, target selection, RNG calls,
nested frames and the scheduler are NOT implemented. They produce explicit
unsupported diagnostics. No fabricated actor stats, time units or random stream.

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
4. PC 108065: blocked on value type 2, key 9.

MEDIUM: this is a deliberately constrained test scenario. It does not recover
the prologue's actual state, execute the complete script or validate combat.

## Newly narrowed RNG question

GetRand calls imported `srand`/`rand`, with a lazy clock-derived seed.
GameClass::Rand (145320) masks the result with 0x7fffffff and takes modulo n,
returning zero for n=0. The export incorrectly declares GetRand as void despite
consumers taking its result. Before implementing it, verify the binary return
convention and the matching Android C library algorithm. Windows `std::rand`
is not evidence of an equivalent stream. No RNG implementation was added.
