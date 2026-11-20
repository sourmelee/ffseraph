# Independent development audit — 2026-11-20

## Repository baseline

FFSeraph main was `56acdf398c8b1c1b47471b9ac99baec4e54df619`, version
0.1.250. FFOracle main was `4b4e8be6f99f668a59a54ff3ea9e2ab044b393ae`,
version 0.38.2. Live `git ls-remote` matched both local main branches.
All local topic branches were ancestors of main. Existing linked worktrees
remain on their original branches. FFSeraph's main had an untracked
`build-narration.ps1`. `FFSeraph-670` had a modified
`reports/battle-death-source-manifest.json`. FFOracle main was clean.
The process inspection found desktop agent applications and unrelated Python
applications, without an active project compiler or campaign/test process.
This observation cannot establish whether an idle agent will resume later.

The initial inspection was read-only. The unrelated files and worktrees were
preserved. The Windows Release build works. Six baseline CTests passed,
including native saves, physical resolution, actors, scripts, spell resolution
and scripted payloads. FFOracle's selected loader, physical, script, player-model,
magic and native-save tests ran 36 cases with one skipped and no failures.
Its tests use unittest. Pytest is absent from the selected Python environment.

## Assessment of recent development

| Area and inspected change | Evidence and remaining seam |
|---|---|
| Eye Gouge, `f159137` | Uses the shared original script. Tests run the retail instructions with six hit, threshold, immunity and lock profiles. They verify queued damage/status and frame retirement. Their supplied visual callbacks do not establish interactive presentation. The archive separately records reaching Eye Gouge and then losing the later battle. Its rested victory follows a different action sequence. |
| Blindga, Stunner, Silence, Upheaval, Doubleshot, Decisive Shot, Missing and Caustic Spittle | Reuse existing target, formula, physical, damage/apply and presentation services. Retail-script tests exercise their branches. The shared script admission table still requires explicit entries and remains a development bottleneck. A completed script fixture does not establish the whole encounter. |
| Standalone party actions, `9f43f32` | Supplies the live status-display owner for scheduled Attack, magic and item requests. This addresses an integration dependency without embedding an Asmodai-specific action. |
| PLAYER_MODEL, `88162c9`, and FFOracle `f6bc824` | Preserve member identity, write appearance fields, refresh the live model and restore wait animation. Tests include absent actors, model zero, enemies and missing member ownership. FFOracle correctly reports the native null dereference as an explicit unsupported boundary. |
| Field endpoint cleanup, `1b6b0db`, and FFOracle `c947acf` | Distinguish retained empty endpoint objects from active effect ownership. Preflight checks prevent silently clearing unrelated objects. The clarified lifetime agrees with pool teardown. Unsupported mixed ownership remains explicit. |
| Field and battle orientations, `e26e567` and `bdd4721` | Implement the eight native orientation cases, including swapped dimensions and sample coordinates. Flat and perspective paths share the field transform. Synthetic raster/native geometry evidence is stronger than a successful headless tick. Interactive appearance at every campaign milestone is still unverified. |
| Actor XY scale and merged field appearance fixes | Dedicated tests cover nonidentity scales and individual appearance predicates. The merge repair was necessary. Explicit unsupported Z/invalid scales remain. Historical fixed-frame expectations and duplicated handoff sections require care during later changes. |
| Chapter save, `1bbeccf` | A narrow Map 1401/story 3 exception has positive and negative tests and recorded native write/reload continuation. It is an integration accommodation with limited evidence. General scripted-save semantics and exact retail reload PC remain open. |
| Native saves and suspend | `.ffsave` has bounded chunk validation, atomic writes, full persistent member images and RNG state. A load rebuilds battle/map owners. `.ffs` still replays from New Game. `.ffsuspend` uses a native anchor and a bounded 12,000-input suffix. A complete disk runtime snapshot and retirement of new legacy captures remain pending. |

The latest handoff carefully distinguishes copied continuations, inspections
and an uninterrupted campaign. Those qualifications are warranted. README's
older scenario-2 entries lagged the newer chapter-4 evidence. The archive
does not independently prove retail visual equivalence or normal-difficulty
balance. Many functional changes were collected into release 0.1.249 rather
than individually versioned. New functional milestones follow the requested
per-commit patch policy.

## Mythril Sword defect

The original comparison files were located in `build/Release/saves`.
Save 1 SHA-256 is
`2e80984b6679d1dd4d38dc4c8c00b4029fc2a7c283c130a9f2c0f084ccffbd34`.
Save 19 SHA-256 is
`c6bc1173573d94690aa3c3318c4ed86fc1d581ae8aa1da0c5b478210aed17afe`.
Both independently decode, round-trip byte-identically, and produce matching
canonical C++ and Python dumps.

Both have story bank 4 and party `[0,3,1,2,-1,-1,-1,-1]`. Learned jobs,
ability choices, shared magic and reward rates match. Save 1 has Knights at
levels 56–59, full HP, JP 17 and the five Mythril items reported by the user.
Save 19 has levels 46–50, JP 14, injured members and two poisoned members.
Its Sol uses weapon 100 and armor `[216,237,297,395]`. The other active
members use Iron Sword 22 and `[216,236,296,395]`. EXP and derived statistics
also differ. Both files already carry EXP/gil/AP rates of 2000.
These differences were compared before making weapon-only test variants.

The defect is a field-selection error, present since `f8df79d` on October 6.
`setBattleUseWeaponParam` read `item.u32(0x14)`, the price. Original
`SetUseWeaponParam` reads `item.u16(0x26)`, the flags. Mythril Sword's
price 5200 has bit 12 set, which Seraph projected into action bit 16.
The physical resolver then correctly performed drain according to that
incorrect input. Iron Sword costs 450 and has no such price bits. Both
weapons have actual flags `0x0006` and element zero. Blood Lance 496 has
actual flags `0x1016` and price zero. The bug therefore disabled its genuine
weapon drain. 103 of 231 retail weapons have different heal/drain bits in
their prices and actual flags.

The fix reads the original 16-bit field. Damage and presentation algorithms
are unchanged. The original ARM probe for a fixed 609-damage hit against a
504-HP target leaves Mythril's attacker delta at zero and target delta at
−609. A legitimate drain caps the transferred amount by the receiver's HP.
The green number uses the positive pending delta before maximum-HP clipping,
which explains a recovery number above a full-health attacker.

The new frozen matrix contains 128 synthetic full BattleClass image pairs
after weapon setup and attack, with independent price/flag bits, stale
flags, Toad, undead and capped drain. It is hash-pinned to original ARM
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The test failed on the old runtime, and all pairs match after correction.
Retail checks cover all 231 weapons and actual HP application and number
texture rows for Iron, Mythril and Blood Lance, at full and reduced HP.
The new test's expected undead transfer was corrected during development
to use the receiver's HP cap and maximum-HP clipping.

The unchanged Save 1 copy enters formation 15 at frame 862400. Before the
fix, Sol queues recovery 673 at frame 862675 while at 4567/4567 HP. After
the fix, that recovery is absent. A weapon-only Iron variant also lacks it.
Both use ordinary movement and battle-menu input. Save 19 enters formation
39 and ends at the same fingerprint before/after, `18000790558881347505`.
The corrected Android and Mobile Save 1 runs match at
`16561466783646708942`. Headless rendering checks preserve gameplay state.
An interactive human playtest of the correction is pending.

Ten distinct focused CTests passed after correction, covering weapon flags,
native saves, historical checkpoints, actors, physical attacks, damage
application, effects, script execution, spell execution and script payloads.
Native-save coverage includes reading the old suspend header, verifying its
endpoint and rewriting a private test copy with the new runtime epoch.
The complete 321-test suite was not run in this audit.

Old replay validation retains the price calculation with explicit profile
markers, then adopts correct flags for continued play. Native game files
load with current behavior. Suspend format 2 records its runtime epoch,
while format 1 remains readable. The old files are never rewritten in place.
No ability admissions are claimed from this correction.

## Campaign evidence and priorities

All 391 entries in the desktop archive manifest matched their lengths and
SHA-256 hashes. The directory has 392 files including the manifest itself.
Its source is a copied Map 1324 recovery. The recorded route contains
Asmodai, the chapter save/reload, Capo, the ship, Bikke, Mt. Rusalka and
nighttime Rusalka as multiple continuations. These files inherit 20× reward
rates. The original #670 active bundle contains diagnostics without its
stopped battle snapshot, so that original failure remains independently
unreplayed.

The latest archived exploratory file is Map 202 at frame 858727, with Sol
alone during the night. It has night flag 163 but lacks flag 166. Retail
Map 201 initialization moves actor 8 from its static (9,0) header to
(20,12). Interacting there runs the singing-frog scene and sets flag 166.
Normal inputs reproduce that scene from the earlier harbor save in
`build/audit-251/night-contact`. Returning to town is the next verification.
No flags were injected to advance this route.

The following return also completed in one runtime from that new harbor
checkpoint. It played the full party conversation about the frog and
returned to Map 202, frame 858502. The copy is
`build/audit-251/night-return/map-202-route.ffsave`. This advances the
night sequence beyond the earlier inn checkpoint's story state. The
post-night party restoration and sewer entrance remain to be verified.

The immediate priorities are the weapon regression, the remaining Rusalka
night sequence, and independent save/event continuity. A proper runtime
snapshot should follow as a separate bounded subsystem. It needs explicit
serialization of event, battle, scheduler and effect owners and recovery of
resource references.

## Follow-through and current priorities

The two functional corrections are committed as
`df9044e6db81c80e245c02b8da412edd324e06a8` (0.1.251, weapon flags) and
`df2f704e883e9384e3c22fd53a01880cbdee712e` (0.1.252, formation initialization).
The latter consumes mature FFOracle authority for the per-present-actor
initialization hook, with 32 original ARM call-order profiles, three retail
script records and seven focused CTests. Its completed live reproduction
passes Formations 71/72/74. See
[the milestone](formation-init-milestone-252.md) for the evidence tiers.

Normal inputs now complete the night return, restore the party, enter the
sewers, and reach Eduardo's joining scene on Map 705, frame 873172.
The final native checkpoint cold-loads and renders on both asset sets with
matching persistent state and subsequent RNG. The party has five members;
the scene awards the existing members exactly 3 JP and conserves inventory
and gil. No new engine stop is currently reproduced on that continuation.
The next mandatory objective is finding Bubbly Water. This remains a copied
route with 20× reward rates, not proof of continuous campaign equivalence.

During the session, user commit `2100de08b03b918d45419c07804152422856b131`
added the previously untracked narration build script. It was preserved.
A later live remote check matched that commit, including both functional
corrections. This agent did not push. FFOracle main stayed unchanged.

The next three targets, in order of expected value, are:

1. Continue the ordinary five-member Bubbly Water route from the new native
   checkpoint, preserving the next actual unsupported boundary. No unknown
   original behavior currently blocks route execution.
2. Build bounded full runtime snapshots as a separate subsystem, including
   event stacks, scheduler/action cursors, RNG and owned presentation resources.
   Keep old `.ffs` readers and frozen fixtures; switch new debugging captures
   only after save/resume equivalence tests cover field and active battle.
3. Refresh the corpus census against the current runtime and rank remaining
   common script owners. The canonical census still labels itself 0.1.150;
   later milestone counts cannot establish a fresh whole-corpus result.
   No new learned-ability admissions or full-corpus counts are claimed here.

Remaining risks include the unavailable original #670 snapshot, narrowly
verified scripted-save exceptions, campaign copies that rebuild event
initialization rather than preserving its PC, inherited boosted rewards,
unverified interactive/retail visual equivalence, and the unrun full suite.
All 36 original player/Debug save hashes still match after the continuation.
