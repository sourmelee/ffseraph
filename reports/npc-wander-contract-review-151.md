# NPC wandering contract review — 2026-11-04

Step #1 is complete. The next batch can implement **generic flat cardinal NPC
auto-wander and GetPassFlags**. No demonstrated original-behavior unknown blocks
that batch. Runtime implementation, new admissions and story advancement remain
for step #2.

Baseline: FFSeraph `027b4f4ede74d605c1da11d41f20466b971706ff`, runtime
**0.1.151**. Oracle authority is consumed from immutable commit
`a966923aae670491b05fa6e6eec4a02ac998b168`; its dirty work is excluded. Gameplay,
presentation and menu pins are unchanged. FFOracle and FFSmith remain read-only.

## Reconciled authority

| Concern | Finding | Adoption decision |
|---|---|---|
| Candidate mask | Oracle `events.md`, NPC auto-wander: type2 stays inside its event rectangle; type3 does not apply that rectangle; layer wrap participates; candidate and collision-hit bits are distinct. | IMPLEMENTATION GAP: provide the shared GetPassFlags owner. Native rectangle/wrap composition still needs integration conformance; dispatch traces prescribe this result. |
| Collision flags | Existing `field-collision-arm.json`: 768 original ARM cases / 5,376 direct calls cover `CheckMovePass`, including each individually missing `0xc40` bit on the mover, other actors, bounds, reservations, event obstacles and NPC-only terrain. | REUSE `fieldMovePass` on its verified geometry. The older Oracle flag-gate caveat is superseded for this scope; no new flag RE is needed. |
| Face duration | New native command captures: all 480 face-command cases have action1 and duration0, in both command modes. | RESOLVED locally against the pinned original binary. Do not introduce a frequency-based face delay. |
| Command mode | New original `MoveCharaAuto` dispatch traces issue `SetCharaCommand(..., false)`. Ordinary mode restores speed -1/-2 from normal speed; waits retain current frequency. | Reuse keyboard walk/face setup and Seraph's explicitly named current-parameter wait hook. Seraph's `nativeCurrentParameters` boolean is a different API from the original command-mode boolean. |
| Direction selection | Choose among candidate low bits, including blocked directions; consume one bounded draw even for one candidate. A blocked direction issues face0x10–0x13 even when already facing it. No candidates means wait and no draw. | IMPLEMENT a separate NPC selector. `fieldControlCommand` suppresses an already-facing blocked keyboard command with -1, so it cannot be reused unchanged. |
| Automatic step | Original dispatch: query own event, preserve an unfinished moving action, stand0x90 when that event requires it, wait after a completed non-max-frequency walk, otherwise choose a direction. A selected direction calls command, passive hit, then motor. | IMPLEMENT a generic automatic-step owner with explicit services. Preserve one command decision and one motor invocation per actor tick, including zero-duration faces/waits. |
| Passive hit | Existing collision evidence owns trigger0x1a with mover event ID when the blocking actor is the idle player. Oracle's scheduler contract owns delivery on the following pass. | REUSE producer and next-frame queue; do not substitute active-hit or emit actor-move-end0x14 for wandering. Verify the real command-to-hit chain during implementation. |
| Motor | Existing 576-case original ARM matrix verifies flat walking, destination reservation and scalar animation; additional historical field fixtures remain intact. Current motor/map pass explicitly reject wrapped/attribute-plane geometry and motor layer changes. | REUSE the verified motor and retain those guards. Wrapped movement is a separate known implementation gap, not an RE blocker. |
| RNG and replay | FieldStoryRuntime already owns the seeded stream and draw counter; StoryReplay reconstructs from seed and inputs and fingerprints actors/controllers/draw count. | Reuse that stream. Add a named compatibility path for the complete historical automatic-movement failure before admitting a new runtime version. |

The committed Oracle confidence matrix describes wander as HIGH-confidence
decompile authority, with no executable whole-wander model. This review does
not promote that into a whole-frame ARM claim. The newly measured dispatcher
has explicit service seams, detailed below.

## New evidence and its limits

`tools/review_npc_command_arm.py` verifies the committed Oracle harness bytes
before importing it and verifies original library SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Inputs are synthetic; no original packets, binary bytes, maps or sprites are
exported.

- **1,320 command cases** execute the original SetCharaCommand chain with no
  prescribed helper results and a clean NULL guard. They record full50-word
  observations and scalar animation output across walk/face/wait/stand commands,
  both modes, normal/sentinel speeds, distinct current/base parameters and four
  animation/direction flag forms. Facing cycles with those forms; this is not
  a claim of every orthogonal flag/facing combination.
- **1,444 automatic-dispatch cases** execute original MoveCharaAuto and the
  bounded Rand helper. They cover pattern0–3, action/expiry/event/frequency gates
  and every valid candidate/hit mask, candidate choice and facing in the
  selector slice. Active-state/pass-mask answers and raw random values are
  prescribed; command, passive-hit and motor are recorded without effects.
  Their call order and command-mode arguments are evidence. They do not prove
  GetPassFlags geometry, actual command-to-hit effects or motor execution.
- Two independent final captures are byte-identical: **2,764 recorded direct
  original calls per capture**, 5,528 across the two archived runs. No NULL hits.
  The frozen vectors are `npc-command-review-arm-vectors-151.json`.
- All **eight focused Release CTests pass**: control, collision, actor commands,
  motor, collision toggle, event-active, event-reference and queued jumps. No
  runtime/test/build changes require a new full run; the unchanged library's
  existing **256-test** result remains the full-suite baseline.
- All **2,958 prior hashes and four real saves** verify. Oracle's unrelated
  dirty map/tileset work changed independently during finalization, initially
  adding `ffd/maps/linking.py`; its HEAD remained a966923 at that observation.
  Before/after sibling states are recorded without adopting the dirty work.
  FFSmith remains unchanged. This review makes no upstream edits, pushes or
  player-save writes.

The remaining Oracle prose caveat about face timing is now settled by this
scoped local evidence. The flag caveat was already settled by older native
evidence. Neither warrants an uncertainty escalation to FFOracle/Opus.

## Exact next implementation scope

1. Add a named GetPassFlags service over actor identity, current cell, event
   rectangle, direction request and collision snapshot. Keep low candidates
   separate from high blocked bits and preserve original direction order.
   Do not apply keyboard common-event direction restrictions to NPC wandering.
2. Add the automatic-step owner and its NPC selector, using current actor
   parameters, existing command/animation owners, one shared RNG draw when
   selecting, and the existing passive-hit producer. Keep slot0..63 processing
   order and refresh collision reservations as earlier actors commit their ticks.
3. Bind it at `FieldStoryRuntime::moveActors`' state2/pattern2–3 boundary.
   `FieldActors` already loads pattern/speed/frequency from the event header;
   there is no need for a second NPC actor representation or a second clock.
   Scope the current-parameter wait behavior to the new wander owner; do not
   globally change the appearance helper's historical default.
4. Preserve complete old stopped-journal verification, including partial tick
   mutations before slot4. Validate that failure exactly before rebuilding its
   successful prefix, then resume under the new owner. Never edit the archived
   journal or special-case a map/event/actor ID in runtime dispatch.
5. Run a fresh metadata-only retail NPC census before claiming family coverage.
   Classify rectangle/geometry/resource boundaries separately; automatically
   count only eligible records whose generic path passes. Oracle's historical
   **370 type2 wanderers** is an affected-content figure, not370 admissions or
   370 fresh Seraph executions. No fresh census is claimed by this review.

Suggested components: a small `field_auto` owner (or equivalent named module),
the shared collision/pass-mask surface, `field_story.cpp`, a narrowly named
`story_save.cpp` compatibility hook, conformance fixtures/tests and census
tooling. Existing battle owners, menus and presentation pins are outside this
batch. Event-reference type4 is another future consumer of GetPassFlags; wiring
it is optional unless the live route encounters it, and requires its own tests.
State1 wait-return and wrapped/layer-changing motor work remain separate.

## Acceptance specimens and integration order

Use synthetic boundary specimens for rectangle corners/one-cell/no-candidate
regions, type3 unrestricted candidates, every mask and bounded choice, blocked
same-facing selection, speed sentinel/current-frequency waits, event-active
finish/stand, zero-duration commands, flag-locked animation/direction, actor
destination reservations, passive hits and queue capacity. Compare complete
actor/controller output where the owner changes it; verify draw counts and
next-frame trigger order. Treat unsupported wrapping as an explicit boundary
until its collision and motor owners have independent conformance.

Then use **Castle Lux actor slot4/pattern2** only as the canonical regression
specimen, never as dispatch logic. The frozen live route stops at frame13440,
map600/generation20/player23,56. Prove complete source/before/failure replay,
tamper rejection, deterministic resumed journals, read-only render inspection
and ordinary story advancement to the next actual boundary. Continue the live
story immediately after this batch; do not select another battle family first.

Current metrics stay unchanged: 67 admitted /144 bounded learned IDs, 111 menu
entries, nine reached maps and four naturally exercised formations in the
previously measured route. No additional map, battle or natural magic use is
claimed here. **Genuine RE blockers for this next flat cardinal batch: none
demonstrated.** Step #2 has not begun.

## Reproduction

Run the configured Python with `tools/review_npc_command_arm.py --output <path>`
twice using distinct ignored build paths. The finalizer expects
`build/npc-command-review-final-a-151.json` and `...-final-b-151.json`.
Record a sibling baseline using `tools/verify_npc_wander_review.py --capture-start`.
Run the eight Release tests matching
`^field_(control|collision|actor_commands|motor|actor_collision|event_active|event_reference|queued_jump)_contracts$`
and save the CTest log to `build/npc-wander-review-ctest-151.log`. Then run
`tools/verify_npc_wander_review.py` to recheck source/library, prior manifests,
saves and observations, record sibling state, and regenerate the new review evidence.
It does not rewrite historical artifacts. No full-corpus or runtime admission
is inferred from these diagnostic captures.
