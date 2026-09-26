# Actor life parameters and end-phase proof

Current0.1.19 reconciliation: FFOracle0.10.0 now specifies complete actor
derivation, status and death/result behavior. The native code below remains a
bounded life-stat/end-phase probe; its old "unrecovered" notes do not describe
the upstream knowledge frontier. Use BTLACT+0x5c=EVA and+0x60=MDEF from FFOracle
battle_resolution.md, preserving its verified loader chain. Complete native
actors and kernel integration are still pending. See
[FFORACLE_RECONCILIATION.md](FFORACLE_RECONCILIATION.md). Historical proof follows.

Snapshot 2026-09-19, FFSeraph 0.1.1. HIGH means source/binary supported with
tested contracts. Fixture results are MEDIUM evidence of integration; they are
not a runtime comparison with the original Android game.

## Binary provenance and the address correction

Read-only original input:
`../../Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so`

SHA-256: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The copy under `Decomp/FF-DIMENSIONS-v1.6.6-Modded` has the same hash. The
`ffd_dev` copy differs and was not used for the proof.

The Ghidra export is rebased: **decompiler address = ELF VA + 0x100000**.
ELF program headers must still be used to map VA to file offset. Named dynamic
symbols independently confirm these addresses:

| Symbol | ELF VA | Decompiler address |
|---|---:|---:|
| GetBuffToWord | 0x382114 | 0x482114 |
| BattleScriptExec | 0x38c4d8 | 0x48c4d8 |
| SetBtlEnemyParam | 0x39b198 | 0x49b198 |
| BSC_GetParamValue | 0x3ab5d4 | 0x4ab5d4 |

Negative result: reading the binary at the unadjusted decompiler table address
0x4186cc reads unrelated instructions, not the parameter table. That approach
was discarded before implementing the mapping. The real table VA is 0x3186cc.

`tools/audit_binary.py` validates the hash and named symbols, maps ELF LOAD
segments, checks instruction bytes and dumps all 113 parameter targets into
`reports/binary-audit.json`. It also saves selected disassembly and compares the
monster decode with the existing Toolkit parser, without writing Python caches.
The native game harness does not load the Android binary.

## Signed word reader — HIGH, resolved

At ELF VA 0x382114 the function performs:

```text
add   x8, x0, w1, sxtw
ldrsb w9, [x8]
ldrb  w0, [x8, #1]
bfi   w0, w9, #8, #24
ret
```

The high byte is signed and fills bits 8..31. Thus FFFF is -1 and relative
branches may go backward. The earlier CONCAT11 ambiguity is resolved. FFSeraph
uses explicit signed conversion and checked offset arithmetic; a backward branch
before the buffer is an error. Hook entry modes still need implementation.

## Parameter mapping — HIGH

The dispatch at ELF 0x3ab628 reads an unsigned byte from table 0x3186cc and jumps
to `0x3ab644 + entry*4`. Key 9 has entry 0x1d, selecting 0x3ab6b8.

| Parameter | BTLACT storage/operation | Implemented |
|---:|---|---|
| 2 | +0x28 level | yes |
| 3 | +0x2c max HP | yes |
| 4 | +0x34 max MP | yes |
| 5 | +0x30 current HP | yes |
| 6 | +0x38 current MP | yes |
| 7 | max HP - current HP | yes, 32-bit wrap |
| 8 | max MP - current MP | yes, 32-bit wrap |
| 9 | signed32(current HP * 100) / max HP | yes |
| 10 | signed32(current MP * 100) / max MP | yes |

The percentage calculation uses 32-bit `mul` followed by `sdiv` (0x3ab6c8 and
0x3ab6cc). Zero denominator returns zero on this ARM instruction. Intermediate
overflow must wrap before signed division, rather than using a widened product.
Other parameters remain blocked even though their dispatch targets are recorded.
An identity-only actor does not acquire zero/default HP: missing vitals throw
an explicit unsupported exception.

## Enemy initialization subset — HIGH for these fields

`GameClass::LoadMonsterData`, Functions export line 134724, reads the section at
LE pointer boot_data+0x24. Each active ID is a byte-length name followed by a
64-byte body. FF sentinels preserve missing IDs. Body byte 0 is level; BE32 at
body+2 is HP; BE32 at +42 is initial status bits.

`SetBtlEnemyParam`, line 79679:

- Actor +0x28 = level.
- Actor +0x2c/+0x30 = max/current HP from monster data.
- Actor +0x34/+0x38 = HP/8, truncating toward zero.
- Formation enemy flag bit 0 sets current HP to zero. The actor stays active;
  the original separately sets hidden/death/model flags not yet reconstructed.
- The trailing initial-status application is unimplemented. Records with any of
  its low 18 status bits set are blocked rather than assumed harmless.

`SetBtlEquipParam` was inspected: it initializes equipment/attack-hand fields,
not these HP/MP values. This subset does not claim to initialize full BTLACT,
perform status application, or account for damage sustained during the battle.

The Toolkit independently decodes 645 records and monster 48 as level 2 / HP 43.
Native initialization gives MP=5. All of these values come from the original
file and routines, not from hardcoded prologue stats.

## Retail threshold tests

Original formation 150 -> script 1000 -> mode-100 entry PC 108018. Every scenario
below explicitly excludes the player party and competing queued actions.

| Enemy HP | Integer percentage | Result |
|---:|---:|---|
| 43 (original spawn value) | 100 | six instructions; frame finishes at FF, PC108120 |
| 13 (explicit test override) | 30 | strict less-than test fails; frame finishes |
| 12 (explicit test override) | 27 | control bit 8 set; F0 requests phase 6 |

Damaged branch: PC108065 comparison -> 108080 flag write -> 108085 F0.
F0 writes the four words at +0x6dfc..+0x6e08 to `{6,0,0,0}` and preserves
continuation PC108086. BattleScadule case 6 (Functions line 64246) calls
BattleScaduleEnd. It is NOT the loss handler (case 4).

## Isolated end-sequence driver

The full BattleScadule first services damage, action queues and script priority.
FFSeraph has not reconstructed those systems. The test driver explicitly assumes
no other queued actions and an initially idle fade. It finishes the outstanding
script continuation **before** dispatching phase 6, matching this ordering.

Recovered primitives:

- `BattleScaduleEnd` (72221): substate 0 sets the fade unless control bit 11 is
  set, then advances to substate 1. Substate 1 requests scene 4 at +0x6dec.
- Fade initialization: flags low nibble becomes 3; raw words at +0xac..+0xb8
  become `{255,255,0,255}`; remaining and total count are 15; wait bit 0x20 set.
- `IsBtlWait` (63238): timer bit 2 decrements and still waits when its counter
  starts positive; the following poll clears an exhausted wait. Fade bit 0x20
  stays pending while fade flags & 0x11 is nonzero.
- `BattleMain` (62884) polls waits and runs scheduling before updating fade
  counters. A zero fade counter clears its active bit on the next update.

The isolated test therefore reaches scene 4 on update 17, with count 15. This
is an invocation count, not a claim about real-time milliseconds or frame rate.
Control bit 11 bypasses the fade; the phase still needs its two substates.

Scene 4 calls `EndBattle` in the original BattleScene dispatcher. Cleanup,
rewards, save-state synchronization, resource release and field return are not
implemented here. The harness stops with exit code 5 at that boundary.

## Verification and next work

71 native checks pass (54 synthetic, 17 retail). Build has no compiler warnings;
MSVC `/EHsc` is enabled explicitly. Original assembly assertions and Toolkit
cross-check pass separately. Reports capture full-health, low-health,
no-roster, and end-sequence traces. The user independently ran the preceding
0.1.0 executable and obtained its documented results.

Next reconstruct EndBattle's persistent-state effects and the real prologue
party/actor initialization, then the action/frame scheduler. Do not promote an
enemy-only fixture completing a frame into a claim of full battle fidelity.
