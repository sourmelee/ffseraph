# FFSeraph0.1.112: Change and complete Focus action ownership

Started clean at548fca36cbd12a69b22d478649946be1f8480538 (0.1.111).
The agreed broader command batch remains equipment, Change and spell selection;
this coherent slice completes Change and the captured Focus dependency using
shared original script/model/palette/effect owners. See
[the dependency inventory](../docs/BATTLE_COMMAND_ACTIONS.md).

## Authority and upstream review

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc are clean and unchanged from111.
No new committed model updates were available or adopted. Gameplay0.13.0 stays
at35d1207868f7ef3b072d0d529b5b08a56b4bdb96; presentation0.19.0 stays
atc0cc6681b255aace4c8695688b418df374d21897; scoped Item stays
atb17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b. Both siblings were read only.
The immutable original ARM64 binary/decompile, frozen harness, retail BSC and
colour-table hashes are recorded in [the trace manifest](command-actions-arm.json).
No existing frozen fixture or vector output changed. The live Item/cancel/Change
regression now requires the implemented row412 movement and parent return. All30 prior111,23 prior110
and16 prior109 artifact hashes still match.

## Delivered behavior

Change executes original action4 status gating, row inversion, edition-specific
base coordinates, three-frame MoveBasePos and nested ResetAction. The existing
parent command finishes normally. A blocked action stays pending exactly as in
the original; it is not reported as a successful change.

Focus now executes the complete reached script: animation/facing packet21,
raw actor field writes, original bank1 flag aliases, arithmetic/conditions,
palette fade210, native effect packet27 to effect4/82, effect wait28, reverse
fade, status-palette restoration23, END_ACTION and parent cleanup. Its live
visual calls use real shared objects, textures, EFD controllers and sound
reservations. Additive SRC_ALPHA/ONE blending is now drawn by the desktop raster.
Existing physical damage amplification and Focus consumption are reused.

The native adapter requires an explicit live actor-fields owner for the added
raw fields/flag family. Generic VM callers without these services retain their previous unsupported
outputs. Throw-item ownership, other blend/resource families, equipment,
spell/category lists, field queries and walking Poison remain guarded. No
unsupported action is replaced with a default-success result.

## Independent native evidence

2551 original ARM64 top-level executions, zero NULL accesses, produce:

- 192 whole Change images, with native base/ResetAction and recorded MoveBasePos3,false.
- 312 actor flag read/write/read cases, including invalid selections and aliases.
- 132 raw parameter read/write/read cases covering all44 words at200..243.
- 32 animation/sentinel/facing packets,42 effect-dispatch/wait packets and36
 status-palette group packets, including the original inclusive party endpoint.
- 6 consecutive flag-write/status-condition sequences ensure the local status
 snapshot and native actor word agree before the next instruction.
- 8 complete original retail Focus programs, including flag-off stale count reset,
 first use, stack2/3, cap3,150/175/200% strength, effect counts and frame return.
- 2 original GL blend-factor profiles and800 complete palette controller/texture
 frame states, bit-exact across delays, reverse, invalid textures and durations.

The native harness's visual/ATB lookup seams and explicit wait driver are listed
in its manifest. The full-program profiles prove script behavior; real effect
clocks and ownership are checked separately below. Desktop pixel rounding,
alpha composition, glyphs and skin remain presentation seams.

## Live routes, replay and rendering

The unchanged real New Game route chooses Change twice. Sol changes front to
back at4534 (home412, first movement x404), then back to front at4662
(home400, first movement x408). Both movements settle, their parent actions
finish and battle timing resumes. A checkpoint during movement reconstructs the
entire live runtime fingerprint.

The genuine early formation4 checkpoint is validated and upgraded through the
existing exact old attack boundary. Glaive selects Focus through the real menu:
count1/power150 at8236, real effect4/82 at8240, script return8274 and parent
battle return8279 with ATB0. The actual effect owners/wait are released. An active
effect-wait checkpoint reproduces the full state; rendering leaves it unchanged.

A deliberately longer exploratory Focus/Defend run reaches the separate original
enemy guard: native scriptPC4188/opcode101, owner6/selected6, formation4. That
boundary is preserved. It prevents claiming a four-use live cap/consumption
corridor in that encounter; native full-program profiles cover the cap instead.

The archived user Focus failure is verified at7168/Map1/generation13 with its
original partial fingerprint8610340018858618575 and actual Windows glyph
layout3088041598417776957. Its successful prefix is rebuilt before continuation.
The failed capture and independently stored preceding checkpoint both run200
neutral ticks to7368, with identical PNG SHA-256
99fc9291d1cff0a7daa4f153bb76b5e4c3574de8a5af31172f112333ea56c312.
Glaive is inactive, count1/power150/flag1, ATB720; subsequent enemy action has
advanced naturally. View [the Focus effect](command-actions-focus-effect.png) and
[the resumed battle](command-actions-focus-return.png). A mid-effect7180 view shows the original red tint/additive
aura. Both views were visually inspected. A checksum-valid capture with a changed
partial fingerprint is rejected with `Save could not reproduce its checkpoint`.
The original captures, player saves and preferences are not rewritten.

Developer snapshots can write a state report with per-party row/action/ATB/Focus
fields. The test-checkpoint host now uses the validated upgraded journal after
prefix reconstruction.112 accepts verified97–111 records with matching original
assets/layout. Known old Change/action4 saves use the same failed-tick mechanism;
there is no genuine old Change replay to claim as an archived migration test.

## Validation and commit

Release build succeeds. All118 targets have passing final results across two
invocations:117 distinct checks completed in the final parallel sweep, then its
interrupted random-battle replay was rerun separately (330.43s).
Seven affected checks also pass (90.00s), including both initial full-run failures.
The native standalone adapter retains its previous actor-field scope unless the
new live owner is bound; the live Item/cancel/Change assertion now requires the
implemented row movement and parent return. Frozen vector outputs are unchanged.
The earlier focused command/native pair also passed (45.27s). Full regression
covers existing physical/damage cleanup, Counter, random battle rewards/results/
field return, UI and automatic captures. The initial failed run and final results
are kept as separate logs rather than relabelling an interrupted run as complete.
Build/test logs, original native inputs and inspected views are hash pinned in
[the milestone manifest](command-actions-fixtures.json).

[GitHub Desktop commit description](commit-0.1.112.txt).
One verified local milestone; never pushed. Equipment ownership and the real
spell selection/action chain remain the next slices of the agreed batch.
