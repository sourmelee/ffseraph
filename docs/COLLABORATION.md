# FFSeraph collaboration plan

Deferred at the user's request on 2026-09-20. Continue FFSeraph without an
external Claude contributor. This document is an inactive planning draft;
the proposed assignment was never completed or dispatched.

Prepared 2026-09-20 against working version 0.1.16. This is a proposed division
of work, not confirmation that an external Claude task is running.

## Purpose

A second agent can improve throughput and catch shared assumptions if it owns a
separate, verifiable task. It should help achieve the existing playable-battle
goal before expanding project scope. Model identity alone does not establish
accuracy; judge the first contribution by evidence and integration effort.

The recent animation-axis correction is the standard of review: source/data
agreement is useful, but a Toolkit assumption and tests repeating that assumption
can both be wrong. Validate uncertain signedness, offsets, branches and arithmetic
against the original binary where practical.

## First division of work

| Owner | Assignment | Files owned |
| --- | --- | --- |
| Codex / integrator | Actual player state, actor initialization, scheduler/action integration, native build and presentation | Existing FFSeraph source, tests, build files, version and handoff |
| Claude / independent researcher | Ordinary physical Attack path, inputs, ordered hit/damage/RNG behavior and HP-result handoff | New reports under `research/claude/attack/` only |
| User / coordinator | Give Claude the assignment, relay completion, and optionally provide repeatable original-game observations | No technical integration work required |

Start with one research report, not concurrent modifications to shared code.
Use `assignments/CLAUDE_FIRST_TASK.md`. Claude should stop at its defined output
and report missing dependencies rather than claiming unrelated work.

## Review and implementation cycle

1. Record baseline commit plus working version, task scope, owner, and outputs.
2. Researcher provides call path, data fields, source/binary evidence, uncertainties,
   proposed interface and discriminating test cases.
3. Integrator checks the important claims independently and agrees on a small
   interface. A disagreement goes back to source/data or binary evidence.
4. If coding is useful, give Claude a separate branch/worktree and exclusive
   ownership of a named module and test file. Keep original assets/decompilation
   read-only and point both copies at the same originals.
5. Review a small diff, integrate it, run the relevant synthetic and retail checks,
   and update the main handoff once. Then assign the next bounded task.

The integrator owns shared headers, CMake, central tests, README, CHANGELOG,
HANDOFF and release version. A contributor proposes needed shared changes in its
report or patch; it does not silently edit another owner's working files.
Each worktree uses its own build directory and output paths. Do not copy build
artifacts between checkouts or run two writers against the same report files.

## Current repository preparation

FFSeraph is its own Git repository. During this assessment, HEAD was `f9fd39c`
and the 0.1.16 work was uncommitted. A worktree made from that HEAD would omit
the current changes. Establish a reviewed baseline checkpoint before assigning
code work; do not assume a new branch contains the shared working tree.

The ignore rule excluding `/tests` was removed so the real test suite can be
included in that checkpoint. Build output remains ignored. No commit, branch,
external task or message to Claude was created by this planning step.

## Avoiding wasted work

- Give one assignment at a time, with a concrete stop condition and file ownership.
- Preserve native original-engine reconstruction. Do not substitute FFSmith
  mechanics or execute the Android binary as a compatibility layer.
- Keep Android and Mobile Java evidence distinguished; matching names do not
  prove identical version behavior.
- Keep raw source observations separate from inferred gameplay meanings.
- Show unresolved branches and state assumptions. Do not invent missing behavior.
- Do not change Toolkit or FFSmith as part of an FFSeraph assignment.
- Do not divide the timetable by two. Measure the first completed contribution,
  including review/rework, before revising estimates.

After Attack research, good follow-ups include one original-format decoder,
an independent arithmetic audit, or a repeatable original-runtime comparison.
Avoid a second general instruction to "continue FFSeraph": it creates duplicate
work and competing architecture decisions.
