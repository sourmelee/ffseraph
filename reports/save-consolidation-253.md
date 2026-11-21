# Unified native-container sessions — 0.1.253

Follow-up, 2026-11-21: the baseline regression run mentioned below finished:
**321/321 passed**, 3034.14 seconds, with no failed tests. Its binaries are
from starting 0.1.252, not a full current-version build. Current focused
verification and subsequent campaign evidence are in
[the 0.1.254 milestone](map-camera-milestone-254.md).

Starting HEAD `304b0754ec673e11681230e9f75af8d485671bd7` matched GitHub.
FFOracle baseline was `4b4e8be6f99f668a59a54ff3ea9e2ab044b393ae` (0.38.2).
No other main-worktree changes were present; linked worktrees were preserved.

## Implemented scope

New suspend captures are FFSV format-1 `.ffsave` files. Their existing native
chunks hold the persistent anchor, and required `SUSP` holds a versioned
continuation. This reuses the tested bounded session runner, with a 12,000
input limit, runtime epoch, layout identity and endpoint fingerprint.
Candidate restoration must finish and verify before replacing the live game.
An ordinary init_load refuses a session rather than dropping its required data.
The frontend can load a session through either its suspend action or staged
native loading. Slot summaries explicitly label the anchor as “Session from”.

Old `.ffsuspend` files remain readable, including the pre-weapon-fix epoch.
If the new debug suspend does not exist, the frontend tries the legacy path.
Existing ordinary and recovery files are unchanged. No migration overwrites
old player files. Legacy `.ffs` readers and historical export/tests remain;
New Game sessions without a native anchor are not yet replaced.

This is bounded reconstruction, not a direct runtime snapshot. Event stacks,
battle and scheduler work, animation/effect pools and resource references
still need explicit snapshot schemas and restoration rules. Persistent/RNG
state is serialized now; transient owners are reconstructed and fingerprinted.

## Verification

- Seven distinct CTests pass across the final focused runs: native saves,
  weapon flags, historical title checkpoints, script runtime, battle
  backgrounds, title frontend and system-menu frontend.
- The desktop system-menu test writes a new FFSV suspended battle, rejects
  a bad endpoint, preserves the old game on cancellation/failure, restores
  the active battle and matches uninterrupted continuation. It leaves the
  saved file unchanged.
- Native tests cover separate purpose, exact bytes, anchor fingerprint,
  continuation, layout/endpoint failures, nested sessions, required-chunk
  flags, future/trailing data and the input bound.
- The expanded native test initially exhausted its stack: the compiled main
  frame reserved 883,568 bytes. Moving its large fixtures to a scoped heap
  owner fixed that test crash. A second failure exposed misuse of the live
  append API to construct an oversized file record; it now forges the file
  input directly and verifies writer rejection. These were test-harness
  failures, not relaxed assertions or demonstrated runtime defects.
- FFOracle's independent reader/editor passes 19 tests, including exact C++
  dump and byte round trips for Save 1, Save 19 and a suspended battle. Sessions
  are read-only because editing an anchor invalidates its continuation.
- The full baseline 321-test suite uses binaries built from the starting
  HEAD and separate output paths. It is still running. Full 0.1.253 suite
  coverage is not claimed. Logs/XML are in `build/verification-253`.

## Independent weapon and formation review

Original ARM regeneration reproduces all 128 frozen weapon images and their
manifest without rewriting them. All 231 retail weapon checks pass. Four
additional live FFOracle ARM tests pass, including the ATTACK corpus, loaders,
individual routines and whole actions. Its prior relevant selection ran
171 cases, 164 passed and seven skipped; the live run enables four skipped
cases. The 32 isolated InitBtl orchestration profiles also pass. These verify
call ordering, not a native rendering of the entire campaign.

Using the original probe stopping condition against this build reproduces
Save 1's corrected fingerprint `16561466783646708942`, also on Mobile.
Save 19 remains `18000790558881347505`. Iron-only substitution has no false
recovery. Current native tests retain Blood Lance drain, undead reversal,
actual HP clipping and recovery-number rows. An initial exploratory probe
stopped at an earlier attack; it was corrected before comparing fingerprints.

## Campaign evidence

The five-member continuation wins Formations 77/73 in the sewers and returns
to Rusalka. It leaves for world Map 1, wins Formation 11, enters Faerie Forest,
wins Formations 81/87 and passes Map 803 to Map 801, frame 886298.
Normal dialogue reaches the Gypsy's faerie-bottle scene. It stops before
unsupported map-flag selectors. The required prefix is now captured as
`build/campaign-253/gypsy-stop/stopped-session.ffsave`, frame 887513,
fingerprint `12674510444184179934`, with 1,215 ticks from the native anchor.
The failed next input is separately recorded as keys 0 / confirm false.
This demonstrates an organic cutscene checkpoint without a New Game journal;
it does not claim that the Gypsy event or Bubbly Water quest is complete.

These native continuations inherit 20× rewards. The route planner's earlier
gate/actor failures were tooling limitations: it treated nonblocking dummy
actors as walls. Its corrected private helper uses the engine collision bit.
No flags were forced to advance the route. No ability admissions are claimed.
