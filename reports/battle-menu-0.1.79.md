# FFSeraph0.1.79: real counter and player-menu startup

2026-10-10. Starting HEADd394c92620db6b51df55268669a41862ed19af5f (clean0.1.78).
Ending HEAD is the local commit containing this report:
`git log -1 --format=%H -- reports/battle-menu-0.1.79.md`. No push.

The actual opening advances4393→4484 on Map300. CheckCounter evaluates Sol's
real50% passive chance; one failed roll changes combat RNG5→6 without a response.
The original scheduler fills his1440-point gauge, queues/pops actor0, initializes
the command menu and executes its four-call startup delay. Native command checks
prepare1/2/3/4, all enabled. Retain before SetBtlPlayerCommand. HP63/43 unchanged;
all four first-hit effects release with persistent textures and field owners intact.

[Full native scope, source ordering and exact state](../docs/BATTLE_MENU_START.md).
This closes counter handling and readiness/startup, not usable player controls,
the encounter outcome or field return. No instruction or required callee is skipped.

## Files and authority

New native files battle_counter and battle_menu; scheduler/field runtime wiring;
counter/menu/live-story tests and scheduler callback-order coverage; prior damage
test preserved as its original4393 completed-frame prefix. Version/UI metadata,
current handoff/progress/conformance/roadmap/changelog, scope/report/pin/exporter
and GitHub Desktop comment updated. See the commit's file list for exact paths.

Frozen FFOracle0.13.0 commit35d1207868f7ef3b072d0d529b5b08a56b4bdb96, existing
action.py and commands.py, and pinned original source. No new vector intake or
model checkpoint change. [All fixture and model hashes](battle-menu-fixtures.json).
Expected outputs remain byte-identical. Native inventory2635/0/1402, field
920/0/3085 across17 transports;350 effect records separate. All150 whole actions
remain pending; source contracts do not promote complete ARM families.
FFOracle and FFSmith are read only and untouched at the manifest's recorded heads.

## Validation

Release build and all75 CTest targets pass, zero failures,250.51 seconds.
Retail regressions:327 core,302 field,62 walking,792 collision and553 actor
checks, all zero failures. The new counter/menu/live targets and updated earlier
damage prefix pass. Scheduler tests cover the counter early-return seam.
No aggregate unique assertion count is inferred from these separate runners.

The frozen fixture/model/source exporter and git diff check pass. The preview
capture was visually inspected: both actors and retail background are present,
the damage number is gone, and the stop retains4484/Map300. The UI still identifies
it as paused battle art with controls pending. No playable-menu claim is made.

| Artifact | SHA-256 |
| --- | --- |
| build/Release/ffseraph_narration.exe | 97c31cb74d17d9b18ec03dfc3e928674f4d05de114dd9665c360c4502330f5e2 |
| build/battle-menu-build.log | 6c638ddf95e3664856d2bacb71635cf95474d6288b058c1e4deb8cb6ef49926d |
| build/battle-menu-story.log | c716b699cd086373d4d4ae6b9bdbe3390e7f3dc873f8df4e0cca9547e805b7c8 |
| build/battle-menu-5000.png | 988b210d9bb5a3955fb34d352f155f9dc68c736fae47a378d65bfee1c4cdcc28 |

Sibling working trees remain clean/read-only: FFOracle0.16.2 at
b962eb16829c730d346c5604513eac674957430d and FFSmith0.5.0 at
75412626fc4f715e4b668ff6e5d566b621e70df4. Tested authority remains the older frozen
0.13.0 checkpoint above; no newer sibling changes were consumed.

## Reproduction and next step

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/battle-menu-build.log
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B -X utf8 tools/export_battle_menu_proof.py
git -c core.safecrlf=false diff --check
```

Live input ticks533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200.
The headless live regression records4484/Map300 before SetBtlPlayerCommand;
requesting a later narration capture retains that same boundary. Last completed
BSC is the formation monitor (cursor108121), with no current event instruction.
Last field provenance remains4238/common257/block11/payload406/op50, formation150.

Next is ordinary native implementation: command widget ownership/drawing and
selection, then targets and SetCommand/charge/action execution. No Opus blocker.
