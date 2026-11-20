# Current development

## Repository baseline

- FFSeraph main: 0.1.253; this session started at
  `304b0754ec673e11681230e9f75af8d485671bd7`, matching live GitHub.
- FFOracle: 0.39.0 at `5d7d8ab7d581425038a5a9f3221062aa1f8d9c3e`,
  starting from `4b4e8be6f99f668a59a54ff3ea9e2ab044b393ae`, which matched GitHub.
- Use `git rev-parse HEAD` for the documentation-inclusive current commit.
  Existing linked worktrees and unrelated changes were preserved. No push.

## Campaign and next blocker

The copied five-member route leaves Rusalka, crosses Faerie Forest and
reaches the Gypsy on Map 801. The next genuine stop is
`Map flag selection requires unsupported field owners`, during event 3.
The latest ordinary checkpoint is
`build/campaign-253/forest-clearing/map-801-route.ffsave`, frame 886298.
From it: route `0000000333333`, face up and interact.

The verified pre-failure session is
`build/campaign-253/gypsy-stop/stopped-session.ffsave`, frame 887513,
state `12674510444184179934`, 1,215 recorded ticks. The failed next input
is keys 0, confirm false, kept separately in `retry-input.txt`.
No story flags, items or rewards were injected. Reward rates remain 20×.
These are copied continuations, not an uninterrupted retail-difficulty run.

## Saving and verification

New suspend captures use `.ffsave` with required `SUSP` data. Persistent
chunks describe the anchor; a bounded continuation reconstructs the endpoint.
This is not direct serialization of all runtime owners. Ordinary saves retain
their existing bytes and init_load semantics. Legacy readers/fixtures remain.

Seven distinct focused C++ tests pass across the final runs. FFOracle passes
19 save/session tests, including independent C++ dump comparisons. The
128 weapon ARM profiles and 32 formation-order profiles were independently
regenerated/checked. Live Save 1/19 results reproduce the archived corrected
fingerprints. The full 321-test baseline run is still in progress; do not
claim a complete current-version suite from these focused results.
See [the milestone](reports/save-consolidation-253.md) and local logs under
`build/verification-253`.

## Next work

1. Resume the Gypsy session; implement the missing generic map-flag owner
   from original source and native evidence, retaining archived boundaries.
2. Finish and classify the complete baseline regression run.
3. Continue Bubbly Water and mandatory story progression.
4. Extend unified saving toward direct event/battle/scheduler/resource
   snapshots; retire older writers only after equivalent coverage exists.

Still outstanding: original #670 snapshot, normal-difficulty continuous
campaign proof, complete direct runtime snapshots, and interactive retail
visual comparison. Original player/Debug saves remain protected.
