# FFSeraph0.1.152 — generic NPC automatic movement

One generic field capability batch replaces the automatic-actor service guard.
`GetPassFlags` rectangle/collision masks and `MoveCharaAuto` decisions now use
the existing persistent actors, commands, animation clocks, collision owners,
field RNG and next-frame passive-hit queue. No retail ID selects behavior.

Baseline is `9acd6ebc48425f86c5ea198fa5e562b9d1165af2`. This milestone follows
the separately committed NPC contract review. Scoped Oracle authority remains
`a966923aae670491b05fa6e6eec4a02ac998b168`; global gameplay, menu and
presentation pins remain unchanged. FFOracle and FFSmith are read-only.

## Result and coverage

| Metric | Result |
|---|---:|
| Retail map records scanned | 1,679 |
| Wandering NPC records | 372 |
| Isolated flat-owner passes | 264 |
| Earliest motor-wrap boundaries | 108 |
| Contexts including deterministic repeats | 2,328 |
| Successful native actor ticks including repeats | 844,800 |
| Original conformance observations | 4,024 |
| Full Release CTests | 257 passed |

The fresh census confirms370 pattern2 records and additionally finds two
pattern3 records: chapter1/map1203/event3 and chapter2/map1203/event3. Both pass.
The older Oracle370/type2-only summary did not enumerate those two unrestricted
records. This is a corpus expansion, not a gameplay contradiction.

Each retail NPC is initialized with real resources and map/chip data and run
under four fixed raw-choice streams for400 ticks, with independent repeats.
Appearance is forced. Other actors, event obstacles, story conditions, scheduler
and drawing are outside the isolated context. The264 passing records are broad
owner execution evidence, not264 whole-map admissions. The108 failures retain
the physical motor's wrap boundary on the earliest attempted tick. No guard is
weakened and no missing implementation is labelled NEEDS_RE.

The existing complete battle census is rerun against0.1.152:512 magic records,
50 commands,840 distinct scripts and4,580 contexts. Every measured outcome is
unchanged from0.1.151:67 admitted learned IDs,144 bounded learned IDs,111 actual
menu entries,676 raw unsupported script contexts including24 original NULL
preconditions, and652 actual implementation-gap contexts. No battle admission
predicate changes.

## Original abstraction and regression specimens

- A shared pass-mask owner filters event-index rectangle candidates before
  asking collision, preserving candidate/hit bits and original direction order.
  It consumes no keyboard common-event direction restrictions. Wrapped rectangle
  arithmetic is verified separately from physical movement support.
- A separate NPC selector retains blocked same-facing face commands and draws
  once even for one candidate. The keyboard selector's -1 suppression remains
  unchanged. Face duration0 produces one decision per frame, not an inner loop.
- Automatic state processing retains unfinished movement, stands for the
  actor's own active event, uses current-frequency post-walk waits, and performs
  command→passive-hit→motor. Other NPCs continue while a different event runs.
- Current-parameter waits reuse the named native hook. The historical appearance
  default, scripted queues, keyboard control and rendering keep their owners.
- Actor slots commit in order; later actors observe earlier reservations.
  Passive-hit0x1a uses the mover ID. A saturated32-entry queue retains its
  contents and records a diagnostic. Wandering emits no scripted move-end0x14.

`field_auto_contracts` compares660 ordinary command observations and1,444
dispatch/service traces from the frozen review,1,536 new geometry/collision
call-order cases, and384 new coupled native chains. The coupled family runs
geometry, collision, command setup, passive-hit and motor helpers natively;
event-active answers/raw RNG are inputs and the queue-overflow diagnostic is
recorded. Full50 actor words, scalar animation, RNG usage, other actors and
queue contents are compared. There are16 passive-hit and24 saturated-queue
specimens. NULL guards stay clean.

Two independent exports reproduce identical fixtures. They record1,920 new
direct original calls per export,3,840 across the two final runs; the2,104 review
cases are reused evidence. No full field-frame or Android GPU parity claim is
made. See `field-auto-arm-152.json`, `npc-wander-contract-tests-152.log`,
`tests/fixtures/field_auto_arm.txt` and `docs/FIELD_AUTO.md`.

## Natural story integration

The complete0.1.151 Castle Lux failure is verified with its original fingerprint,
including partial mutations before the named guard. A modified fingerprint
rejects. Only after that verification does replay reconstruct its successful
prefix at13440/map600/generation20. The archived before/failure journals and all
real saves remain untouched.

Ordinary north and confirm inputs advance139 ticks to **13579/map600/
generation20/player23,39**. Biggs's gate dialogue is shown and dismissed, followed
by sixteen neutral-input frames with normal field control. There is **no retained
runtime boundary** at this checkpoint. The player remains in the courtyard;
castle access is not claimed. One wandering NPC is exercised naturally and
changes pixel position on42 ticks. There is no state/setup injection.

Independent runs produce byte-identical complete resume, active, before and next
journals. The active movement specimen is at13441; before/after are13578/13579.
All new complete specimens replay and altered final state rejects. Exact-frame
active/next renders use `--tick 0` and are visually inspected. Their PNGs stay in
the ignored build directory, with hashes in validation. The move-ended flag
counter is an observation per tick, not a deduplicated distance metric.

The global measured route still has nine map IDs and four battle formations;
this extension adds no map, formation or natural magic use. It adds natural
NPC-family execution and the gate interaction. Existing menu/progression owners
remain available; no new menu/progression subsystem is adopted here.

## Validation, preservation and next work

All257 Release CTests pass in1152.58 seconds with eight workers. Runtime sources,
library and259 built executables are pinned and rechecked around finalization.
All2,963 prior artifact hashes and four real saves verify. The original151
library/header cache remains intact. Sibling observations are recorded before
and after; unrelated external progress is excluded from immutable authority.
An independently appearing untracked `Opening Preview - Mobile.cmd` is left
untouched and excluded from this commit.

Continue the real Castle Lux route from the playable13579 checkpoint next.
The108 wrapped NPC records identify a valuable later shared motor/collision
batch, but there is no demonstrated live wrap blocker at the courtyard state.
Do not choose another battle family merely to increase admission totals.
State1 wait-return, event-reference type4, attribute-plane/layer-changing motor
and wider presentation adoption remain separately scoped. **No new genuine RE
blocker is demonstrated.**

## Reproduction

Build Release with the installed MSVC toolchain. Build
`tools/npc_wander_probe.cpp` against `seraph_core.lib` using C++17,/O2,/MD and
`gdiplus.lib ole32.lib`. The probe accepts:

```text
census ../Android/proper_obb build/npc-wander-census-final-data-152.json
story ../Android/proper_obb reports/map-name-desktop-widths-150.txt build/npc-wander-final-a-152
```

Repeat the story into `...final-b-152` and the census into an independent path.
`tools/export_npc_wander_arm.py --output <directory>` regenerates the synthetic
original-binary fixture; finalization compares two independent exports. The
original binary and committed harness must match their pins. The battle census
now accepts explicit `--implementation-runtime 0.1.152`, preserving the historical
0.1.151 default and requiring an explicitly reviewed HEAD/separate output folder.

`tools/npc_wander_milestone.py` provides `prepare`, `pin-build`, `collect` and
`finalize`. Preparation is tied to the baseline and preserves the original build.
Finalization requires the complete257-test log and inspected read-only renders,
checks prior manifests/saves/current build and writes only this milestone's new
reports/manifest. Never regenerate old expected outputs or push.
