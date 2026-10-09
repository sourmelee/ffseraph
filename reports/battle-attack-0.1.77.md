# FFSeraph0.1.77: execute the real enemy swing

2026-10-09. Starting HEAD535d31dcda635a30ebfc7c16986cd7876de85b19.
Ending HEAD is the commit containing this report; recover it with
`git log -1 --format=%H -- reports/battle-attack-0.1.77.md`.
No FFOracle/FFSmith edits, new moving-tree intake or push.

The actual opening advances4357→4369 on Map300 in formation150. Enemy48/actor5
pushes Attack1, rebuilds its target to Sol0, computes pendingHP=-8, plays retail
motion2/4 and impact4/2, and releases their temporary resources. Parent18 remains
pending at step1. Retain precisely before DamageActionExec; Sol HP71/MP21 and enemy
HP43/MP5 are unchanged. This milestone executes the swing, not the complete action.

The pending hit identifies actor5/command1, result0x19, hitflags0x101, RNG5. The
original enemy script stays atPC6827, next packet0b01000000 (SELECT party0), last
executed opcode64, with38 completed instructions. The old0.1.76 next-opcode52
description was incorrect; this is verified against the actual pinned bsc.dat. Same
Map300/generation9,21 members,33 field events, actor objects31/30 and fixed images
14/19. Main84 frames,85 gates,11 scheduler passes; clocks19/1, object executions85.
The inherited no-death flags and formation1000 monitor still control this encounter.

## Implementation and evidence

[Detailed native scope and ownership](../docs/BATTLE_ATTACK.md).
Source/ARM evidence is pinned in [the manifest](battle-attack-fixtures.json).
Gameplay remains FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
No vector file or expected output changed. Native physical replay promotes136
previously pending records. All150 whole-action vectors remain pending.

Changed native systems: action stack/dispatcher and target rebuild; physical
resolution; object movement timing; effect resource bindings and shared references;
per-layer actor writes; effect manager timing/queries; battle effect raster;
real-story wiring and preview status. Focused action/physical/effect/live tests
and existing lifecycle/render regressions cover this corridor. Exact file list is
the commit diff, including current handoff/progress/changelog/conformance/roadmap.

## Validation

Final Release build passed all70 CTest targets (276.13 seconds). Retail suites:
327 core,302 field,62 walking,792 collision and553 actor checks, all zero failures.
Measured native fixture inventory:2635 passed/0 failed/1402 pending; field inventory
920/0/3085 with17 lossless transports. Effects remain their separate350-vector suite.
No manually aggregated unique test total is claimed. `git diff --check` passed.

The live test confirms13 read-only battle renders,9 displayed swing frames,
unchanged RNG during presentation, released temporary references and preserved
actor owners. It also asserts the actual next BSC packet and simultaneous primary
and secondary sound reservations. Final snapshot visually inspected at retained4369.

Final build log: `build/battle-attack-build-final.log`, SHA256
`2e7f442a19d923a63066e98c0d30035e68cad7dc5df74f418f9f7e22cebbe8c2`.
Release narration executable SHA256
`bbf75b6cb9998025e79d689ce87722afd31c32be999cb4fc2937e456c2dcf494`.
Final screenshot `build/battle-attack-final.png`, SHA256
`81e3b730fd7e69c81f043c605e88297b65ab409c5b8aa62991494ff34cb0ef2e`.

The first complete run passed68/70 targets. Two stale checkpoint assertions still
expected the4357 boundary and pre-effect animation state. They were updated from
the measured live state and source (including flip8 identity). Independent source
review also found the missing normal-return current-actor clear; it was repaired
with a focused callback/return regression. No fixture expectations were changed.
The effect sound uses the independent ReserveSE2 owner; unsupported multi-image
weapon bindings are rejected before resource allocation.
The approval service's usage limit interrupted the planned rerun on Oct8; no
command from that failed request executed. Validation resumed on Oct9.

## Reproduction

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/battle-attack-build-final.log
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B -X utf8 tools/export_battle_attack_proof.py
git -c core.safecrlf=false diff --check
```

Actual preview inputs: confirm533; keys700,800,1360,2000,2200,3000,3200,3600,
3800,4000,4200. Captures at4360/4364 show the wind-up/strike; tick5000 retains4369.
Use the narration executable with `--snapshot` and `--tick` plus these inputs.
No synthetic destination or independent battle scene is used.

Next: apply the queued damage and finish the original action, then make the actual
encounter controllable. Those three goals remain authorized; no renewed choice
is needed. The next boundary is ordinary native implementation, not a new Opus
semantic question. Battle completion/field return are not yet claimed.
