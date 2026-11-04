# Generic NPC automatic movement

FFSeraph0.1.152 binds the original `GetPassFlags` and `MoveCharaAuto` abstraction
to persistent field actors. Retail event IDs are evidence identifiers, never
dispatch predicates. Existing appearance, scripted queues, keyboard control and
rendering keep their owners.

Authority is pinned separately to FFOracle
`a966923aae670491b05fa6e6eec4a02ac998b168` (`events.md`, NPC auto-wander and hit
producer/scheduler contracts). The preceding contract review settled face
duration against the original Android binary. Gameplay/menu/presentation pins
do not move globally.

`fieldActorPassFlags` filters requested directions in their original order.
Pattern2 uses the event-index rectangle, with per-layer wrap when computing
rectangle candidates; other patterns do not apply that rectangle. Only eligible
directions invoke the supplied collision service. Low bits retain candidates;
corresponding high bits record any nonzero collision result. The collision
service continues to own terrain, reservations, event appearance and flag gates.
Wrapped rectangle arithmetic does not imply support for a wrapped motor.

`fieldAutoStep` queries the actor's own event. An unfinished moving command
continues; an active own event otherwise stands0x90. At expiration, a completed
non-max-frequency walk gets its wait; eligible patterns2/3 otherwise select
among all low-bit candidates. Selection consumes one bounded draw even with one
candidate. Blocked choices turn with command0x10–0x13, including an already-facing
choice. No candidates means wait with no selection draw. One command decision
is followed by one motor invocation; duration0 does not create an inner loop.

Automatic command setup reuses normal-mode walk/face/stand commands and the
explicit current-parameter wait hook. That hook's boolean is independent of the
original command decoder's mode boolean. Current frequency is retained; speed
-1/-2 restores normal speed. The appearance helper's historical default is not
broadened. The NPC selector is separate from the keyboard selector, whose
blocked same-facing -1 behavior is inappropriate here.

`FieldStoryRuntime::moveAutomatic` borrows the existing actor/controller and
field RNG. Actors commit in slot order; later actors see earlier destinations.
Selected commands precede passive-hit checks, which precede the motor. Trigger
0x1a uses the mover event ID and the existing next-frame queue. A full32-entry
queue retains its contents and records a diagnostic. Automatic wandering does
not emit scripted actor-move-end0x14.

Replay recognizes the named historical automatic-movement boundary. It reruns
the complete failed input and verifies its exact old fingerprint, including
partial mutations before the guard. Only then does it rebuild the successful
prefix and resume. No map/actor exception, edited historical checkpoint or
player-save write is needed.

## Evidence and scope

`field_auto_contracts` compares4,024 original observations:660 ordinary-mode
command records and1,444 dispatch/service traces from the frozen review;
1,536 new rectangle/collision-call-order cases; and384 coupled native flat
geometry/collision/command/passive-hit/motor chains. Full50-word actor state,
scalar animation, RNG usage, other actors and queue contents are checked where
owned. The coupled family prescribes event-active and raw RNG inputs, and
records the original full-queue diagnostic. It does not substitute gameplay
helpers. Two independent exports reproduce identical fixture bytes.

The metadata-only NPC census scans all retail chapter/map records. It runs four
fixed-choice streams for400 ticks in isolated actor contexts and repeats each
for determinism. It loads the real NPC resources and map/chip data. Appearance
is forced; other actors, event obstacles, story conditions, scheduler and drawing
are outside this context. Passing this census is isolated owner coverage, not a
whole-map or natural-story admission claim. The live Castle Lux journal supplies
the separate natural integration specimen and read-only render checks.

The existing motor's wrap/attribute-plane and layer-change guards remain.
Event-reference type4 and state1 wait-return are separate integration seams.
Unsupported known geometry is an implementation gap, not NEEDS_RE. See the
milestone and census reports for measured record counts and current story state.
