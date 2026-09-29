# Prologue title effect — 2026-09-29

Continued the dirty FFSeraph79e749c checkout without reverting any prior work or
making commits. FFOracle files and original fixture expectations were untouched.
This uses Opus's existing effect evaluation/lifecycle contract, without repeating
that research. No battle actions implemented.

The retained packet at748/event4/block3/payload1212 is
`25 07 08 02 01 00 02 0140 00c8 02 0000 0000 05`.
English effect7/8 is a40-tick effect with one event layer and one direct-image
layer. The latter binds image3/5/0, crops (5,5,310,150), and displays the original
Prologue artwork with its evaluated opacity. It has no animation-controller
allocation. The asset source is `efcimg3_5_0.png` from the existing retail directory.

## Changes and executed route

The live player now lazily prepares7/8 as well as7/72. Preparation and command
validation precede live pool mutation. Resources are selected by the controller's
owned effect definition, so the new title cannot reuse the old logo's bindings.
Draw operations carry layer provenance separately from their unchanged graphics
arguments. Direct-image rendering handles integer crops/transforms, flips0..3,
white vertex RGB, original opacity and normal alpha blend. Other drawing modes
and effect bindings remain explicit unsupported boundaries.

With narration input533 and logo input700, the original script removes the logo
at737. The title allocates at748: record0, two objects, one effect controller,
no animation controllers, one additional texture reference (four retained total).
The same frame emits wait15's trigger; at749 the call returns and event1 reaches
its second key wait. Evaluated frame39 at787 has full opacity. Duration40 does
not remove the title; it remains until the script's later explicit removal.
Third input800 resumes event1 to **opcode0x34, block16, payload462**, where the
instruction remains unsupported and retained. Later title removal is not claimed.

Snapshot `--key-tick` is repeatable to prescribe both700 and800. Interactive input
remains user-driven. The prompt now applies to either title rather than always
referring to the logo.

## Validation

Release and all12 CTest targets pass. Retail field checks increase from290 to295:
allocation/trigger, wait release, full opacity and retained lifetime, visible held
title, and refusal of unknown resources before mutation. Existing teardown and
next-boundary checks now verify the extended route. Other suite counts are
unchanged from `key-wait-0.1.30.md`: **9,708 unique checks, zero failures**.
Raw outputs: `chapter-effect-build.txt`, `chapter-effect-conformance.txt`.
Battle inventory remains2,137 pass /0 fail /1,740 pending, including150 actions.
The concurrent upstream checkout now also has an untracked AI-action fixture;
it was not imported and is outside that existing six-file inventory.
All350 upstream effect records retain their expected values and graphics calls.

`chapter-effect-pixels.json` records exact RGBA agreement against FFOracle's
existing renderer at effect frames0,16,20,30,39,50: zero changed pixels in each
640x384 image. The comparison supplies the original screen position(320,200),
centred object coordinates(0,8), texture and one drawable layer. It uses the
unchanged reference model and is not an original GL framebuffer capture.
The previous logo pixel comparison is also rerun to cover the resource-binding
change; its documented float-versus-byte blending differences remain unchanged.

Snapshots under `build/diagnostics` show the partly revealed Prologue title,
the held title and the subsequent retained boundary. The blue backdrop remains
an inspection choice; map rendering and full fade/palette composition are still
pending. Live keyboard/monitor behavior was not assessed.

```powershell
./build.ps1 -Retail
./build/Release/seraph_effect_tests.exe build/effect-oracle '../Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so' ../Android/proper_obb build/diagnostics
python -B tools/compare_chapter_oracle.py
python -B tools/compare_effect_oracle.py
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --key-tick 700 --tick 769 --snapshot build/diagnostics/prologue-reveal.png
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --key-tick 700 --tick 800 --snapshot build/diagnostics/prologue-held.png
./build/Release/ffseraph_narration.exe ../Android/proper_obb --confirm-tick 533 --key-tick 700 --key-tick 800 --tick 1000 --snapshot build/diagnostics/prologue-boundary.png
```

Next: establish opcode0x34's original service and ownership at the retained
instruction, then continue the unmodified script. Do not auto-acknowledge it.
