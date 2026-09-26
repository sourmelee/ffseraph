# FFSeraph 0.1.20 checkpoint — 2026-09-26

Continues the FFOracle integration checkpoint with native palette controller
timing, target selection and event waits. The full requested field/battle round
trip remains incomplete.

- Added src/field_palette.h and .cpp; extended src/field_runtime.h/.cpp with
  explicit palette scene state, wait13 and shared completion triggers.
- Extended tests/field_tests.cpp with59 synthetic and3 retail-packet checks.
- Extended tools/audit_field_binary.py and its report with pinned PaletteSync
  and IsPaletteChange instruction evidence. CMake/main banner now0.1.20.
- Updated README/HANDOFF/CHANGELOG/PROGRESS/ROADMAP/FIELD_RUNTIME and added
  FIELD_PALETTE.md. Historical0.1.19 report is preserved.

Validation:325 existing reconstruction checks,138 field checks and2,137 native
FFOracle BSC cases pass: **2,600 checks/cases total**. Reconstruction subtotal
is463:386 synthetic and77 retail or retail-packet checks. All three CTest targets
pass. The BSC fixture families remain unchanged; the other1,590 imported cases
remain unimplemented. No upstream fixtures, battle formulas or expected outputs
were changed, and no new conformance family is claimed.

The production retail trace still reaches **map0/event1/block0/offset303**.
An explicit resource fixture separately exercises the real palette packet and
its next-block continuation at316; this does not prove startup loaded those
resources. There is no new party mutation, common-event warp, encounter,
player actor or rendered field scene in this checkpoint.

Corrected potential assumptions: instant color changes preserve older active
timing; unloaded slots can be selected and determine the wait; paused palettes
report inactive; zero loops means an endless transition; palette completion
triggers are shared across roots. These original quirks now have native tests.
No new upstream vector contradiction was found.

The blocking implementation dependency is original field resource bootstrap:
image decoding/slot ownership, map chips, actor image selection and their cleanup
paths. FIELD_PALETTE.md records the concrete source chain already located. Once
that snapshot is available, the implemented service can replace the palette
boundary; fades/narration and the remaining opening event sequence follow.
No new research request or external collaborator is needed for this step.

During this work the prior0.1.19 checkpoint was observed committed independently
as225d6b5 (FFOracle imports). This checkpoint builds on that commit; it does not
rewrite it. New0.1.20 changes remain uncommitted. FFOracle and FFSmith are untouched.
