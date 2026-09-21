# FFSeraph progress and prototype outlook

Assessment date: 2026-09-20. Current version: 0.1.18.

We have a working native Windows foundation and an increasingly accurate visual
preview. We do not yet have an integrated, playable battle. The original engine
and asset research remain useful enough to justify continuing FFSeraph. Toolkit
and FFSmith remain valuable references and are preserved.

## What works

- Native C++17 build and original asset readers; no Android binary execution.
- Original background and enemy rendering, original animation keys/loops/parts,
  verified sprite source axes, formation base position and resting selector.
- A limited battle-script interpreter with source-backed conditions and branches.
  Formation150/script1000 runs through an explicit enemy-only test fixture.
- An isolated battle-ending/fade path and party recovery/writeback contracts.
- Starting records for21 characters, jobs/level growth, equipment and learned
  abilities/magic, linked spells, ability slots and passive effects.
- Native scenario startup records and the party-array seed before field events;
  this identifies initial leaders but not the eventual battle roster.
- Native map archives, default spawn and field-event records; a static candidate
  opening chain reaches the formation-150 request. Field execution is pending.
- An integrated partial starting-stat probe:20 results, one explicit unsupported
  eighth-field boundary. This is not complete actor combat initialization.
- 321 passing checks:258 synthetic,63 retail. Source and selected ARM64 evidence
  are recorded. This is not yet a differential comparison with a running game.

## What still prevents play

The renderer and script/stat harness are separate. We must establish the actual
party and encounter state, create complete combat actors, implement the battle
scheduler/ATB and action lifecycle, then connect command input, targeting,
original hit/damage/status/RNG logic, enemy decisions and encounter completion.
Field events/navigation, persistent saves, full menus, audio integration and
story progression are also absent.

The next target is one full action round trip: select Attack, choose a target,
resolve the recovered original action, change HP, show the result, and execute
an enemy response. We should follow that narrow path before broadening mechanics
or polishing the preview. It exposes integration blockers much sooner.

## Provisional timetable

These are planning judgments about focused active development time, not measured
completion forecasts, promises, or automatic work scheduled in the background.
Assume regular continued work, the supplied decompilation/assets remain usable,
and a deliberately small battle scope. Reference captures/tests from the original
game would reduce uncertainty. Keep the prototype's reduced scope explicit.

| Milestone | Estimated cumulative active work from here | At about15 hours/week |
| --- | --- | --- |
| One controllable original battle: targeting, basic attacks, required enemy response, HP changes and an encounter outcome | 60-150 hours | About4-10 weeks |
| A small opening field-to-battle-to-field slice | 160-400 hours | About3-6 months |

The first milestone can launch directly into a scoped battle. It excludes full
job/ability coverage, full menus, saves, audio/presentation polish and story
progression. It must use recovered battle rules, not a replacement combat model.
If the chosen encounter requires substantial scripting or unsupported status
behavior, either explicitly narrow the selected test encounter or revise the
estimate; do not silently invent behavior.

Major schedule risks are actual party/state provenance, dependencies buried in
large decompiled functions, RNG/ATB ordering, startup/event scripts, and divergence
that only appears when compared with original execution. The recent X/Y correction
shows why passing local tests alone cannot establish whole-engine correctness.

Re-estimate after the first complete action round trip. No defensible full-game
completion date or percentage exists yet.
