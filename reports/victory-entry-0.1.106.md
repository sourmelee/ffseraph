# FFSeraph0.1.106 — original victory entry

Started clean at b0240fe95bb2d646d1a168c7a7cae01154350932 (0.1.105).
Continues the user's order1→4→3→2: random combat; original field main menu,
party/status/navigation first; battle equipment; Change. One local milestone,
no push. Random combat remains unfinished until real rewards and field return.

## Committed upstream review

Reviewed FFOracle7c0f4c88a2f693fffcf9d90099102663724820bb, following
29a752bedeaeecaeb7db335ff358e43dd1dbd1a5. The new commit adds independent
event/entrance evidence for Chapter5 map2001 and optional original-Mobile-JVM
destination checks. Numeric map equality and tile similarity alone still do not
establish identity; platform differences and competing matches are preserved.
This supports a future map/asset identity audit. It changes no battle model,
parser contract or original expected vector relevant to this milestone.
During validation, committed3b798b8beb6b3d5b587182600a2aa6cb926a14e8
added the adjacent map2000 review and a combined2000/2001 identity manifest.
That evidence-only commit was also inspected; it changes no implementation or
original vectors. Neither update is adopted.
[Exact committed blob hashes](upstream-review-0.1.106.json).

No update adopted. Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentationc0cc6681b255aace4c8695688b418df374d21897 and Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b stay pinned. FFSmith remains at
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc. Siblings were not modified;
only exact committed blobs were read. Tests retain the frozen source setting
build/map-transition-oracle-source.

## Original implemented scope

CheckBattleEnd66117 counts all13 actors with the original presence/KO/Stone
tests, treating every nonzero side as the enemy side. Defeat takes precedence
if neither side survives. It cancels EndBattleMenu before changing the scheduler
phase, disables command input and preserves the exact byte/word store order,
result flags and zeroed phase work. Victory calls SetChrStatusNoDisp for every
active-party slot, including absent or KO slots. Existing display cleanup retains
nonnull status-effect release ownership; actual poison/status words are untouched.

Both BattleScaduleMain and the busy-script end-check path invoke the real owner.
An ended battle returns before Main's status interval, tick, queues and ATB.
The busy path returns after its end check without dispatching victory in that
same call. Existing service-less retained boundaries and ongoing outputs remain.

BattleScaduleWin71585 case0 reserves BGM0x25/37 with forceRestart=false under
the original presentation and music flags. It moves only present, living,
on-field party actors home, preserving confusion-facing result bits and native
coordinates. The existing original MovePos owner and object manager perform the
movement. Native movement and at-least-ten-frame waits finish before case1.
Original and Chiptune snd0_37/sndc0_37 assets both exist; the original loop table
is retained and the existing background music loader handles the request.

Case1 retains before its victory poses and reward preparation. No gil, EXP, AP,
level-up or drop is granted here. Defeat execution, escape/teleport, nonnull
status-effect release and later result UI remain unsupported at their owners.
No source branch is acknowledged by a fabricated victory or return.

## Independent original evidence

512 new original CheckBattleEnd cases execute the native CheckBattleEnd,
EndBattleMenu and SetChrStatusNoDisp routines. They cover ongoing/victory/defeat,
both sides gone, all13 slots, party counts-1..13, absent/KO display slots,
nonzero sides other than1, menu-off and menu-phase guards, and flag/store widths.
Another512 cases execute original BattleScaduleWin case0, checking native music
guards, actor selection, original home fields, confusion-result bits and waits.

All1024 normalized complete BC images match, along with native end-check returns,
object home coordinates and609 ordered service calls:408 list releases,53 BGM
reservations and148 MovePos requests. The meaningful MovePos operands are actor,
x/y, duration and end-animation; the original routine does not read its this
register, which the caller may leave holding a preceding return value.

Menu-list release, BGM reservation and MovePos are recorded composition seams,
using their existing independently verified desktop owners. The new ARM fixture
does not claim to reverify movement interpolation, full sound playback or string
allocation. No gameplay or RNG result is prescribed. Zero NULL hits occurred.
Re-exporting after clarifying those evidence labels reproduced identical fixture
bytes. [Exact original/helper/exporter/fixture pins](victory-entry-arm.json).
Earlier fixtures and registered conformance inventories remain unchanged.

Source-derived scheduler checks cover both call paths, return-before-poison/ATB,
actual menu release, retained case1 and nonnull status-effect boundaries. No
whole victory/results conformance family is promoted.

## Actual route and save ownership

The unchanged Counter opening and Right/Up walking select formation4 and enter
at8064. All four enemies are defeated and disappear through existing original
death/drop, target, damage and Poison owners. CheckBattleEnd executes at9051,
leaving frame9052 in phase3/subphase0. Victory entry executes at9052, leaving
frame9053 in subphase1 with movement/countdown waits and a BGM37 reservation.
The wait then completes and stops at9063/Map1/generation12/cell71,77/RNG930:

`BattleScene retained BattleScaduleWin phase 1 requires victory-pose and reward ownership: formation 4 from Map 1`.

Sol53, Diana25 and Glaive61 retain actual battle HP. Diana keeps Poison1 and
timer1272; status-marker removal does not cure her. All four enemies are KO,
hidden and action-reset.52 strips/1040 particle steps retire;49 flash and76
active-strip rasters remain. Battle-local36EXP/8gil/4AP/zero drops are collected,
while persistent member records, money and bag remain unchanged before rewards.

Before production edits, the unchanged105 core and isolated driver archived the
complete9051 failed tick. [Archive provenance](checkpoint-0.1.105-intake.json).
Loading verifies that exact old fingerprint first, independently rebuilds the
successful prefix and executes the original win transition once. Existing99..104
upgrades still verify. Active-strip, queued-Poison, victory-wait and current-stop
checkpoints reconstruct real state; the victory-wait save also checks fanfare
reservation and home positions. Repeated unsupported ticks remain frozen.
Tests and snapshots do not touch user saves or audio preferences.

## Validation and next work

Release build and all110 CTest targets pass, zero failures,308.19s. The exact-input
Windows9063 preview was inspected; integer-only nearest-neighbor scaling remains.

The Windows exact-input9063 snapshot was inspected: all enemies are absent,
three party actors remain at home, menu/status displays are closed and the
retained case1 diagnostic is visible. It uses integer-only nearest-neighbor
scaling. Snapshot audio is disabled and playback remains unknown in its read-only
runtime; the reservation is checked independently. The raster is a battle-art
preview, not a claim that the original full battle HUD/results are complete.

Next is original Win case1: victory animation14, member reward modifiers and
AddMoney/EXP/AP preparation, followed by actual level-up/result windows and the
ordinary field-return owners. Carry actual HP and Diana's Poison through return;
do not cure her or grant invented rewards. Continue milestone1 before the user's
field main-menu/status milestone4.

[Evidence manifest](victory-entry-fixtures.json),
[GitHub Desktop commit description](commit-0.1.106.txt).
