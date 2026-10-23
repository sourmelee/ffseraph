# Original field menu and Status, 0.1.109

Baseline: clean7c35c0f026a79649b40df9420c83c1353feb3d3b (0.1.108).
The user selected original main menu, real party/status and navigation first.
This milestone implements that scope, with other functional screens unavailable.
No push, sibling edit, asset conversion or user save/preferences write is involved.

## Runtime and visible behavior

Esc in a controllable idle field requests original mode0x30000; the field pauses
for seven frames and initializes MenuClass mode0. MenuFunc owns the original
opening/closing phases while field actors/events remain suspended. The ending
flag releases private menu resources before original0x31000 field return, control
member binding and input hold. F10 always retains desktop pause; F5/F3 retain
save/audio access. Original labels and packed main/status coordinates are loaded
from existing assets, with opaque blue desktop windows and integer-only nearest
scaling. Original fldchr*_1 sprites use animation9; system icons use sysanm.dat
entry0 and its actual sysimg texture references. No field/battle texture slots
are borrowed or overwritten.

Status follows command -> member -> page selection. It skips absent party slots,
cycles real members, and shows actual derived member data, EXP/TNL, JP/job/AP
availability, HP/MP, equipment compatibility, five items, command list and innate/
equipped abilities. Ability continuations are signed relative offsets: Counter
occupies its original span instead of interpreting a continuation as an ID.
SetMemberEquipStatus runs only where the original Status path requests it. Its
native-verified equipment/passive chain preserves equipped items and progression;
original HP/MP clamping and magic scratch-cache clears remain observable. It does
not substitute SetJobStatus or populate magic scratch data via SetMagicStatus.

Only Status is enabled in this initial functional scope. Other original commands
remain visible/dimmed, with the original error-SE request and a notice, leaving
navigation usable. Battle equipment/Change, functional field screens and other
previously unsupported gameplay are not acknowledged as completed.

## Native evidence

The exporter checks exact original ARM binary, decompiled source and frozen
harness hashes before any call. It imports no moving sibling tree. Native vectors
contain synthetic inputs/results, not binary code. All called service seams are
allowlisted; NULL hits are rejected.

- 256 MenuSelectFunc profiles for the Status command: both focuses, actual party
 gaps, original command-enable bit, confirm/cancel/directions and SE order.
- 256 StatusFunc/SelectMember profiles: cancel/confirm/page input, shoulder-repeat
 member cycling, equipment-refresh and SE order, complete thirteen-stat caches.
 Both sets compare whole0xc70 images after normalizing only outer MenuFunc
 lifecycle fields0/4/8/0x18; native widget callbacks are recorded seams.
- 256 GetNextMemberPos party scans, including empty and gapped lists.
- 467 GetLayoutDataParam projections: type/value/position/size/alignment fields.
- 7168 GetUserMemberString results across256 records, including signed levels,
 wrapped arithmetic, AP eligibility/placeholders, EXP/TNL and view attack.
 Native member images and C++ member images remain unchanged by text projection.
 The final numeric formatter is an explicit service seam.
- 256 DrawEquipIcon mask/order/position profiles with native UV requests.
 Sprite parsing uses the existing animation decoder; Windows raster/font/GPU
 parity and Android widget allocations are not claimed.

The SetMemberEquipStatus callback is the existing independently native-verified
numeric chain, not a replacement for the tested higher-level native control flow.
Touch slide/tap widgets are excluded from the desktop keyboard adapter. Original
MenuInit/MenuFunc and field pause ownership are source-based integration; the
isolated native fixtures do not claim to emulate Android allocations/lifecycle.
Exact hashes and call-scope metadata are in field-menu-arm.json and the final
field-menu-fixtures.json manifest.

## Actual story, saves and boundaries

The archived108 checkpoint at9147/Map1/generation13 is verified in full, including
its original fingerprint. Its exact32-right-tick suffix is then removed only from
an independent replay used to reach the original9115 field-return prefix. This
does not relabel a new fingerprint as an old checkpoint or bypass the subsequent
walking-poison boundary. The old file is never rewritten.

The live test opens the actual menu, verifies the native opening phase, rejects
the unavailable Item screen without freezing, selects Status and real members,
changes pages, skips empty slot2, wraps slot3 ->0, and writes/reloads a save inside
Status. Drawing is read-only; field actor images and event trace freeze while the
menu owns execution. RNG, map generation, money and inventory remain unchanged.
Closing resumes actual field walking. Original HP53/25/61, EXP109/12/109 and Diana's
Poison remain in the real member records; original AP ineligibility is preserved.

A separate journal kind4 requests field menu entry without changing older ignored
Backspace ticks. New saves fingerprint all active menu scalar work, previous keys
and notice text, and reconstruct private resources by replay. Verified97..108
records retain their previous meaning. Older fixture files/expected bytes and
all19 prior milestone artifact hashes remain unchanged.

Windows captures: main9134, Stats9146, Diana Abilities9150, all on Map1/gen13.
The captures use exact replay evidence and test-only fixed-width10 text layout,
then render through the actual Windows path. They do not access live user slots.
The final main menu, stats (including compatibility icons) and equipment/ability
pages were visually inspected.

## Upstream review and retained pins

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc were clean and unchanged from108.
There are no newer committed corrections to adopt. Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentationc0cc6681b255aace4c8695688b418df374d21897 and scoped Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain pinned. Existing tests use only
build/map-transition-oracle-source. Original binary/source/harness, asset and
fixture hashes are recorded explicitly; no dirty or moving tree is consumed.

## Validation

Release build and all114 CTest targets pass, zero failures,1131.56 seconds.
The focused native/live menu tests and all three final Windows captures also
pass. All19 prior milestone artifacts match their recorded hashes. The final
artifact manifest pins the native fixture, exporter, checkpoint, logs and views.

Next in the user's1 ->4 ->3 ->2 order are battle equipment and Change. Functional
field screens can be chosen independently. Walking poison, positive eligible AP,
learned/drop results, defeat/escape and unrelated battle/story unsupported
boundaries remain explicit.
