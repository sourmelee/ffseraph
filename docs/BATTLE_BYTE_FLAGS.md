# Native battle-script byte flags — 0.1.88

The automatic Counter input route reaches retail packet `0705800101` at frame
4951 / Map 300 / BSC PC 6895, owner and selected actor 5. It requests FLAG bank
5, key 0x8001 (decoded signed -32767), mode 1. The original operation clears
BC+0x6e7b before the following F0 requests phase 6. This is covered by the frozen
FFOracle battle handoff; no new original-engine research was needed.

## Physical owners and read/write behavior

| Canonical key | Battle byte | Role |
| --- | --- | --- |
| 0x8000 | +0x6e0c | Existing battle control byte |
| 0x8001 | +0x6e7b | Victory fanfare / party victory motion enable |
| 0x8002 | +0x6e7c | Existing battle control byte |
| 0x8003 | +0x6e7d | Damage display force-wait byte |

The VM state now holds an optional array of four raw bytes. Each native script
entry/resume reads the actual physical owners; synchronization writes only a
changed byte at its exact offset. Unrelated neighboring bytes, actor state,
the result word at +0x7dec and script-frame protocol remain untouched.
The flags are global and do not require a selected actor.

Reads normalize any nonzero byte to true. FLAG set, clear, toggle and the
original unknown-mode rewrite all store canonical 0/1, so rewriting raw 0x80
as true changes it to 1. IF_FLAG decides its branch from the old truth value,
then performs any requested clear even when the condition fails.

The original has different key tests on read and write. GET recognizes high
nibble 0x8000; SET recognizes bit 15 and the low twelve-bit index. Therefore
0x9000 through 0xf003 aliases with index 0..3 read false but still write their
corresponding byte. This quirk is preserved, including its effect on toggle
and rewrite. Indices outside the four implemented owners and missing VM byte
ownership remain explicit boundaries. This is not blanket bank-5 support.

## Evidence

Authority: original `BSC_GetFlag` (decompile line 91118), `BSC_SetFlag` (91229),
and frozen FFOracle 0.13.0 `docs/formats/battle_scripts.md` (bank-5 table and
FLAG opcode), with `ffd/battle/bsc_exec.py` at commit
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96` as supporting executable specification.
Consumers at original lines 71669/71722 establish the victory presentation role.
No newer FFOracle work or expected outputs are consumed. The native source and
live integration tests are separate from full portable-vector conformance.

The actual surrounding script is:

```text
6890  0705100800  set result bit 0x100
6895  0705800101  clear BC+0x6e7b
6900  f0          request phase 6; save continuation 6901
6901  ff          later frame completion
```

F0 retains the original frame until the scheduler completes it. Neither the
flag operation nor the host declares victory, substitutes actors, rerolls combat
or jumps to a new scene. The same automatic Counter regression advances through
the pending bytes using only its existing real menu-input schedule.

Validation, exact live ending state, frozen hashes and remaining implementation
scope are recorded in [the checkpoint report](../reports/battle-byte-flags-0.1.88.md).
