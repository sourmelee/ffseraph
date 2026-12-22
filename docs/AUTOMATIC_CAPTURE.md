# Automatic replay and stop evidence

Interactive Opening Preview automatically keeps evidence in
`build/Release/reports/automatic-stops/`, beside the executable. It is separate
from the user save slots and the original Android data. No report is sent
or uploaded. Screenshots supplied by the user remain in the versioned reports
archive; automatic capture currently writes replays and diagnostics.

While gameplay runs, a background writer keeps three recent checkpoints, sampled
every900 game ticks (about30 seconds at30fps). Paused/title time does not create
new game ticks. The newest pending rolling write replaces an older pending one.
Five distinct recent stop bundles survive restart; repeated painting of the same
frozen stop does not rotate the evidence. Starting/loading another session resets
that session's deduplication, preserving other retained bundles until their slots
are reused. Input, random state and unsupported behavior are never advanced by
capture.

A stop has a `stop-NN.meta` commit marker and `stop-NN.txt` diagnostic. A
`stop-NN-before.ffs` file records the last successfully completed state when that
state is known. The metadata separately records the attempted input. For a
retained runtime boundary whose whole failed state can use the existing replay
contract, `stop-NN.ffs` also records the partial failed state and original error.
Display/host errors and pending services do not masquerade as loadable runtime
failures.

When a session has a native anchor and a bounded continuation, the before file
is `stop-NN-before.ffsave`. Its endpoint is the last completed input. The
`native-before` marker and attempted input are in the bundle metadata. The
12,000-input limit still applies. Longer sessions keep diagnostics and can
resume from the latest map-entry or idle field recovery without replaying
the input journal. Idle checkpoints include persistent game state, field
actors and their command queues. A bounded continuation requires its original
game-data fingerprint and text layout.

Use the before file to resume development at the completed prefix, then apply
the recorded attempted input to reproduce the boundary. Treat the failed-state
file as diagnostic evidence; future implementations may change that failure
path. Existing user-save compatibility validators remain in place.

In the Windows game, **F4 → Stop History** lists completed bundles. Left and
Right select a bundle. Opening an exact prefix uses the existing gameplay data,
layout and fingerprint checks, then opens the result paused. The attempted
input stays in the report. The separate recovery action uses the latest
compatible field recovery. Pinning copies the bundle to
`saves/debug-tools/pinned-stops` outside the rotating capture directory.

The writer never receives live runtime pointers. Input-thread work records a
state fingerprint and compressed-journal prefix; copying and disk writes occur
only for a due checkpoint or a new stop, with disk I/O on the worker. The input
thread never waits for capture I/O. Asset identity is computed/cached on the
worker, or taken from the export manifest on a checked device export (0.3.1);
text layout and the actual session RNG seed accompany every checkpoint.

Retention uses fixed slots. The before member of a stop holds a legacy replay
or a bounded native continuation. Each of the five stop diagnostics can use
up to 64 KiB. Map-entry and idle recoveries share two separate slots.
An idle recovery is sampled after the capture interval when the party can
open the field menu and a native save is allowed.
Atomic replacements use bounded in-flight temporary files; owned stale
checkpoint temporaries are removed on restart. Queue bounds are one pending
rolling write and five pending stops, plus the one job being written. This is
not a filesystem-growth or unlimited-history logger.

Only a marked, exclusively locked capture directory is written. Unmarked
nonempty directories, another writer, symbolic links/non-file targets and capture inside
the game assets are refused. Cleanup removes only exact known regular-file
names inside the resolved managed directory; no directory is recursively removed.
An incomplete bundle is marked incomplete before replacement and committed last.
A failed report write leaves the original game error and user saves untouched.
The legacy `opening-preview-last-stop.txt` stays available, now with a bounded
recent battle-script trace. Capture warnings are diagnostic output, not new game
boundaries.

For deterministic developer captures, `--capture-directory` selects an isolated
test directory and `--capture-interval` sets its tick interval. Ordinary snapshot
and frontend tests do not write to the interactive capture directory. All paths
used by tests stay under the build output.

## Manual issue reports

Open **F4 → Capture Issue Report** during play to write a new bundle under
`saves/debug-tools/issue-reports`. `diagnostic.txt` records the live frame,
field event or battle state, asset identities and display settings.
`recent-inputs.csv` records up to 240 input dispatches and whether each was
completed, returned a field service, or remained attempted. Typed name text
is omitted. This input window continues after a suspend recording expires.

`screen.png` copies the last frame presented by the game. The diagnostic
labels its own frame and the image frame separately. If no completed game
image is available or PNG capture fails, the bundle still contains the
diagnostic and inputs. Manual bundles are kept separately from the automatic
capture rotation and from player saves.
