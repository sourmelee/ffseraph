# Original field camera — 0.1.25

Current0.1.46: the real Map1 event pass executes map flags, actor19 offsetX16,
camera selection, teleport66,80 and14 upward commands. Retain2255/common280/
block6/payload18693/opcode0x3d before item418 stock lookup; the2255 tail has not
run. [Camera offsets](FIELD_CAMERA_OFFSETS.md) and
[validation](../reports/camera-offset-0.1.46.md) give exact evidence and hashes.

Updated 2026-09-27. The walking preview now uses the original camera-position
calculation instead of a provisional map-edge clamp. Reopen `Walk Preview.cmd`;
asset placement and controls are unchanged.

Map501's raw camera flag permits movement past its edges. At Sol's default center
(208,336), its640x384 view starts at(-112,144), keeping him centered. Outside the
map, layer0 uses chip32 from its original metadata; higher layers are transparent.
This can expose a large dark region near the doorway. It is the loaded map's
configuration before any story events change its flags.

## Recovered behavior

`src/field_camera.cpp` implements the integer logical viewport branch of
GetScrollPosX/Y. Each layer has separate horizontal/vertical scroll factors.
Factor16 follows normally; other nonzero factors scale the final offset with
signed division by16. Factor0 freezes at the map's center. With edge clamping
enabled, small maps center with a negative offset; larger maps clamp to their
range. The original rounds viewport size down to whole32-pixel tiles before
calculating that range, which matters for viewports such as641 pixels.

The target is the selected look character's pixel center. Map flag0x1000 permits
its additional character offset to affect tracking. The preview has one explicit
Sol actor with zero offsets; it does not yet implement event-driven look-target
changes, virtual camera actors or their lifetimes.

The module also reconstructs one layer's MoveScroll contract: copy base and
presented history, advance auto-scroll phase in4096 units per pixel, subtract
enabled map shake, then apply phase and signed remainder. Both phase axes update
when either speed is nonzero. Negative remainders retain their sign; ASR12 floors
negative phase, unlike truncating integer division. Actors use base camera
positions while map chips use presented positions. These auto-scroll/shake
calculations are tested in isolation and are not yet wired into the preview or
field event runtime. Ordinary following uses the recovered base positions.

Signed arithmetic that would overflow the supported original32-bit domain stops
explicitly. Map wrapping, world-map3D projection, interpolated presentation,
shake generation and script control remain outside this checkpoint.

## Source evidence

Primary source: `../Decomp/Functions/libjniproxy_c.c` and the user's original
arm64-v8a libjniproxy.so, SHA256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
ELF addresses below; Ghidra labels add0x100000.

| Routine | ELF VA | Contract |
|---|---|---|
| GetCharaOfLook | 0x3b67c8 | selected actor index at FieldClass+9d78 |
| GetScrollPosX | 0x3c8adc | horizontal tracking, clamp and factor |
| GetScrollPosY | 0x3c8c58 | corresponding vertical calculation |
| MoveScroll | 0x3c9078 | history, fixed-point phase and shake ordering |
| LoadMapInfo | 0x3bb028 | clamp flag, outside chip and layer factors |
| DrawChara | 0x3bfebc | actor placement relative to base camera |

Map dimensions live at dc18/dc1c; clamp at dc32, follow-offset at dc34. The clamp
byte is serialized at afterSpawn+17; outside chip is a signedBE16 at chunk+12.
Runtime layers have0x28 stride and factors at+8/+c, distinct from wrap flags.
Scroll records have0x30 stride: base, previous base, speed, phase, previous
presented, presented (each an XY pair). Shake enable is da78&1; offsets da88/da8c.

The constructor stores float640 and384 at FieldClass+c/+10 (packed constant
0x43c0000044200000). DrawMapField sets fc14/fc18 to half the viewport for a centered
orthographic projection. This half-viewport subtraction is canceled by projection
to screen coordinates; native top-left placement is world minus camera.

Player-input research also checked MoveCharaControl(0x3b77f8) and
SetCharaCommand(0x3b71dc). Keyboard's call at0x3b7c34 passes false, causing restoration
of the actor's saved normal speed. InitPlayer speed3 therefore resolves to6 ticks
in this fixture. The global special-duration5 path is not the normal keyboard
path. Full controller gates, direction arbitration/RNG, occupancy and move-end
trigger0x13 remain unported; the preview still supplies explicit cardinal commands.

## Verification and reproduction

FFOracle d0f752d (`../Python/tools/arm_harness.py`) is reused read-only to run the
original camera routines on synthetic single-layer objects. With fixed seed
20260927, the exporter produces512 axis cases (each checked through both X and Y)
and256 complete scroll-state cases. There are1,792 direct routine calls; required
helpers execute natively in the test harness and no stubbed calls are accepted.
The fixture contains only synthetic inputs/results, no original code or assets.

Normal builds replay all768 cases directly in native C++, without requiring ARM
emulation, the Android binary or Python at runtime. Another19 local edge/guard
checks plus one inventory assertion bring the camera executable to788 checks.

From FFSeraph:

```powershell
./build.ps1 -Retail
./build/Release/seraph_camera_tests.exe tests/fixtures/field_camera_arm.txt
./build/Release/ffseraph_walk.exe ../Android/proper_obb --snapshot build/diagnostics/field-camera.png --scene build/diagnostics/field-walk-scene.png
python -B tools/compare_walk_oracle.py
```

Optional regeneration of the original-code reference fixture requires the supplied
Android library, FFOracle and test-only Unicorn/pyelftools. This machine has those
dependencies in ignored `build/arm-oracle-deps`. They are never linked into FFSeraph:

```powershell
python -m pip install --target build/arm-oracle-deps unicorn==2.1.4 pyelftools==0.33
python -B tools/export_camera_arm_vectors.py
```

Reports: `reports/field-camera-arm.json` records binary/fixture hashes and call
counts; `field-camera-checks.txt` records native replay. The initial camera-adjusted
scene matches all245,760 RGBA pixels of FFOracle's independent map compositor plus
the original ANM idle frame. Spawn, upper-wall and clock-area snapshots were
visually inspected; live desktop input and monitor flicker were not captured.

All six CTest targets pass, alongside653 other reconstruction checks,2,137 native
BSC cases and11 presentation checks. FFOracle/FFSmith are unchanged; five imported
upstream fixture hashes still match. No NPCs, map exits or menus are added here.
The real opening still stops at effect0x25/frame659 pending original effect playback.
