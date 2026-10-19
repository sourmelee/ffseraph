# Disabled tile-plane lookup and actor motor — 0.1.87

The live opening now advances through Map 301's disabled tile planes using the
original chip-zero lookup. The previous stop at frame 7937 was an overly narrow
native terrain guard. Removing that restriction preserves the real map data,
chip ownership and actor-motor execution; it does not substitute an empty scene
or invent passability.

The [milestone report](../reports/runtime-continuation-0.1.87.md) records complete
validation and the other changes in 0.1.87. This document covers only disabled
tile-plane lookup and the resulting field-story continuation.

## Native behavior

For an in-bounds cell on a disabled tile plane, `fieldCellCollision` resolves
chip ID 0 from the existing decoded chip attribute owner. It does not read the
disabled plane's tile storage, even when stale tile IDs remain present. Its
direction flags come from that real chip record. The existing effect lookup
continues to use the chip's effect bits unless an independently present effect
plane supplies a nonzero mapped effect. An effect index whose mapping is zero
retains the chip effects.

This matters for both destination lookup and the current-cell query inside
`MoveCharaAction`. Idle and walking actors continue through their existing
elapsed-time, movement, direction and animation-clock logic. Neither a disabled
plane nor an invisible actor is permission to skip that logic.

Missing chip ownership, invalid layer indices, wrapping and attribute planes
remain explicit failures. A chip or effect that requests a different layer
also retains the existing motor boundary before actor/controller mutation.
Out-of-bounds behavior is unchanged. This work does not add a general terrain,
jump or layer-transition implementation.

## Original evidence

The source functions in the pinned
`../Decomp/Functions/libjniproxy_c.c` establish the fallback and precedence:

- `GetFloorAttributeOfPosition`, line 104134: independently obtains effect-plane
  flags and chip effects, using chip 0 for a disabled tile plane and a nonzero
  effect override when present.
- `GetLayerOfPosition`, line 104743: uses the same lookup, then tests the layer
  selection bits in original priority order: `0x4`, `0x8`, `0x800`.
- `GetChipAttributeInfoOfPosition`, line 106249, and `GetChipIDOfPosition`, line
  107032: a disabled tile plane selects chip 0 without dereferencing its tiles.

The new exporter, `tools/export_disabled_layer_arm_vectors.py`, executes those
original routines and the established destination/motor chain. The separate
fixture `tests/fixtures/field_disabled_layer_arm.txt` contains:

| Records | Evidence |
| --- | --- |
| 120 cell records | Three input layer indices; NULL or deliberately different tile storage; chip-zero directions/effects; independent effect-plane enablement; zero/nonzero effect mappings; returned chip, attribute record, floor flags and selected layer |
| 96 motor records | Disabled 2×2 and 8×8 maps; complete 50-word actor output, saved-origin destination, running result, animation sequence, float32 phase and rate; 32 records include original keyboard command setup |

The **704 direct original ARM calls** execute with **zero helper stubs and zero
NULL accesses**. Layer-changing effects are measured in the direct lookup rows;
those rows do not claim a native motor implementation for the resulting change.
The native replay verifies the retained boundary for such cases.

The helper is extracted with `git show` from frozen FFOracle commit
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96` into the ignored local directory
`build/disabled-layer-arm-source`. The current FFOracle working tree is not
imported. Hashes and exact routine counts are recorded in
[the ARM report](../reports/field-disabled-layer-arm.json):

| Input or output | SHA-256 |
| --- | --- |
| Original ARM64 library | `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e` |
| Frozen `arm_harness.py` | `8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104` |
| Original decompile | `9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12` |
| New disabled-layer fixture | `d04e6da9c7570e8ccdd6095f8c26e374d348621eb56897626e41e3afc653b05b` |
| Unchanged earlier 576 motor vectors | `7359a4fe3af5b48369daacbdca55674c0e9455d14fac9b4a94d5ffb98ef7e863` |

A second original-ARM export reproduced the fixture and report byte-for-byte.
No FFOracle vector expectation or existing motor fixture was changed.

## Native validation and live provenance

`tests/field_disabled_layer_tests.cpp` passes **seven focused groups**, the 120
cell comparisons and all 96 complete motor chains. The focused groups cover
chip-zero fallback, stale tile storage, effect precedence, idle/animation gates,
walking and saved destinations, retained terrain guards, passability and the
actual retail Map 301 data. These are distinct test scopes, not an inflated
aggregate unique-test count.

Retail Map 301 is the existing map-pack record at pack 0, offset 132018, size 308.
It is 2×2 cells with four disabled tile planes and chip image 2. The real decoded
chip 0 has direction/attribute word `0x1000800f` and effect word 0. The runtime
preserves the disabled planes and uses that chip owner for the motor query.

The live regression starts from New Game and retains the original first battle,
field return, FullHeal and Diana/Glaive joins. Map 301 is reached through the
pending request `301,0,0,0,1,0`, loaded at frame 7936. At the previous frame 7937
motor boundary, player event 125 remains on layer 0, cell (0,0), and its elapsed
counter advances to 1. The actual field execution then reaches:

```text
frame       7977
map         301
generation  11
event       1
block       2
payload     232
opcode      0x76 (ShowHelpDialog)
packet      76000000
```

That instruction remains unexecuted and unacknowledged. The party remains
`[0,6,-1,7,-1,-1,-1,-1]`; Sol retains HP 71 / MP 21 / status 0. Battle result
`0x200` and the 144 battle RNG draws remain unchanged. Re-entering the retained
boundary does not replay the completed work.

The next field task is native `ShowHelpDialog` integration using the existing
handoff/source evidence. The disabled-layer lookup introduces no new Opus
research question.

## Reproduction

From the FFSeraph repository, with the existing local ARM dependencies available:

```powershell
python -B -X utf8 tools/export_disabled_layer_arm_vectors.py
./build/Release/seraph_disabled_layer_tests.exe ../Android/proper_obb tests/fixtures/field_disabled_layer_arm.txt
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
```

Use the compiler and complete validation commands in the
[0.1.87 report](../reports/runtime-continuation-0.1.87.md) for the full milestone.
