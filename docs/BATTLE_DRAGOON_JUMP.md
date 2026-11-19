# Ordinary Dragoon Jump — 0.1.148

Ordinary Jump uses command 22/script 822 for takeoff and command 23/script 823
for landing. It is separate from Boost Jump's magic 162/command 45 and from
command 47/script 847. The latter remains unsupported.

The exact bank-1 takeoff record is [142840,142865), with entry 142848. It plays
retail EFD 1:2, waits, sets actor B8 bit 0x400 through flag 0x100A, then executes
COMMAND 23. The transfer retires that script frame, so its trailing FF is not
executed. There are four executed takeoff packets. The original command
record, casting timer and existing ATB queue supply the airborne delay.

Landing record [142865,142902), entry 142873, executes seven packets: resolve
TARGET FB, calculate the original 200% physical attack/status 5, play EFD 1:3,
wait, clear the airborne flag, request the damage phase and end. The existing
parent action applies damage and restores standing. Neither phase spends MP.
There are no Boost self fades or shake packets in these ordinary records.

New command-transfer and physical/damage callbacks bind only to exact live
bank 1/mode 4 records 822/823. Transfer flushes owned pending actions, runs
the existing SetCommand/CalcMyTimer/queue owners, and writes BC's forced-charge
bits. It preserves C0's distinct ability word. Invalid stack depth 8 is rejected
before mutation because that record overlaps native bookkeeping. Nonzero
persistent wait-effect handles keep their existing release boundary.

EFD 1:2 lasts 30 frames; EFD 1:3 lasts 40. The existing original eight-way
orientation matrices also apply to these two bindings and their Jump actor.
All battle effect animations now use these matrices; custom images retain their
guards. Desktop rasterization remains integer nearest-neighbor; this does not
claim original Android GPU parity.

## Separate lab setup and original failure

Journal input kind 10 explicitly changes the idle Sol/Nacht debug lab to a
separate Dragoon loadout. Sol uses the mastered original job 9 and innate Jump
ability 62. Native slot/stat refresh runs; current HP/MP only clamp to the new
maxima. The original debug profile and all four real save files remain exact.
Repeated or out-of-context preparation rejects before mutation.

Recorded Equipment input removes automatic-status gear and equips retail
Spear 115 from actual stock. Nacht's automatic-status gear is removed through
the same menus. Collision-safe walking reaches formation 1. No battle-state,
HP/status, stock or RNG injection supplies the continuation.

The original failure is captured with the unchanged dcd8d68 combat library and
two explicitly archived setup-only translation units, story_save.cpp and
debug_profile.cpp. Those units add the recorded loadout; they do not change a
battle handler. This is not an unchanged whole executable. Source/header,
library, helper and capture hashes are recorded in dragoon-jump-baseline-148.json.
The exact original stop is frame 7840, PC 142862/opcode 104. The complete failed
state must reproduce before reconstructing its successful prefix; altered
state rejects. The prefix resumes at the original flag packet, so two takeoff
packets remain on that route.

## Native and live evidence

The independent ARM matrix covers 256 original 200% physical landing cases and
512 COMMAND 23 cases, with complete normalized battle images, RNG consumption
and ordered external services. All 768 original invocations have zero NULL hits.
The fixture and metadata regenerate byte-identically in a separate directory.
External animation/wait-effect services remain observed seams; live journals
separately verify actual command entry, charging and rendering.

The live test verifies all six original setup/failure files, rejects a tampered
failed state, continues the original stop, and independently selects Jump twice
from the real command menu. Both routes complete damage, results and controllable
field return. Every distinct complete output journal replays; every continuation
battle frame renders. Final counts and Release regression results are recorded
in reports/dragoon-jump-validation-148.json and reports/dragoon-jump-0.1.148.md.

Gameplay 0.13.0, presentation 0.19.0 and the menu pin stay unchanged. Reference
decoding consumes exact committed Git blobs; ARM execution uses the private
hash-pinned harness and original library. FFOracle and FFSmith remain read-only.
Memorandom, newer field presentation, Auto-battle and other script families keep
their existing boundaries. The earlier display-controls commit is preserved.

## Reproduction

```powershell
cmake --build build --config Release --parallel 8
ctest --test-dir build -C Release -j 8 --output-on-failure
./build/Release/seraph_dragoon_jump_story_tests.exe ../Android/proper_obb reports build/dragoon-jump-reproduction
```

The test writes only its separate output folder. Native regeneration additionally
requires the exact original Android library and private harness hashes in the
metadata. Pass a separate output directory to tools/export_dragoon_jump_arm.py
to compare regeneration without replacing the frozen fixture.
