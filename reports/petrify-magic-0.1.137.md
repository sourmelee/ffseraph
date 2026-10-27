# Enemy forms and gradual petrification — 0.1.137

Started clean at `bbd18e334addf3b45b40b96a08d04f0e490bb720` (0.1.136).
No newer upstream code or fixture is adopted. Runtime gameplay, presentation
and menu pins remain exact. Source, harness, binary and asset hashes are in
the native reports, original capture metadata, source review and manifest.

## Original behavior

Enemy transformation status selects override image66, Frog82, Mini83, then
the actual monster record image/palette. A second controller is prepared
without changing the selected bank. Current visibility and cached color are
transferred. Native stack depth selects StartAction or PlayAction; action21
uses original delay/cycle words, sound45/95, alternating controller copies,
old texture disposal, bank switch, wait/status restore and ResetAction.
animate=false enters completion directly. The existing scene object survives.

AddSlowlyStone initializes status0x100 at count0, then adds5 on reapplication
or1 on interval expiry. Timer scheduling uses signed native five-quarter
CalcMyTimer arithmetic. Count>19 clears the gradual bit, then requests native
enemy death or party cleanup/Stone. Stop and existing absent/KO/Stone/hidden
skip rules, completion priority and command cleanup are preserved. Actual
cures retain the original counter words. Unknown additions retain boundaries.

The grayscale uses original count arithmetic and full palette/controller
state. Stone/Stop and subsequent timed palettes preserve native priority.
Original sysanm entry3 sequence5 supplies the overhead icon. Only the exact
pure enemy records Beak359 and Petrifying Gaze365 newly pass spell preflight.
Neither is a learned player spell; the actual player survey stays unchanged.
The full retail weapon scan finds no offensive gradual-Stone item.

An isolated runtime adapter regression first reproduced a missing ClsChrGuard
connection at party completion. The final runtime supplies the existing
original guard owner. A separate test uses an explicitly synthetic count19
interval setup in the original battle context, checks HP retention and
counter/guard/command cleanup, and writes no checkpoint. This isolated setup
is separate from actual-input evidence and is included in the full suite.

## Independent capture and real inputs

Before implementation, the unchanged136 library, every src header and frozen
136 helper were copied. Real casts6/30 to Goblin5 each miss once, then stop
at ReflectionDamage's SetEnemyTransformStatus call. Mini's original failure
is1167838764278531179 at8045 (prefix18106690461449281792); Toad's is
15916809005743996724 at8049 (prefix6644971566353471923). Both are Map1/gen14.
The second cast had already paid: remaining MP is99/95. Complete old failed
images verify before independently rebuilding the successful prefix; altered
states reject. Continuation reaches8079/8083 without another MP payment.
Capture library, complete header list, helper, driver, command and actual
archived file hashes are frozen. Original files and old expected values stay
unchanged. No live HP/status/RNG/stock/command injection is used.

Actual Mallet429/Maiden's Kiss428 each consume one stock, restore the original
Goblin image/palette and keep scene identity. Actual reapplication costs6/8
MP once; Esuna20 costs15 once and restores the monster again. Both original
texture banks alternate, old bindings retire and the selected new bank stays
valid. The Toad route then completes victory/results at9340 and fully ready
field return at9356, Map1/gen15. All33 new saved files match the earlier smoke
run byte-for-byte; every distinct complete file is fully replayed.

Gradual Stone has original setter/add-status/spell/interval/cure/palette/draw
evidence. The enemy-only records are read from the pinned retail boot archive.
No natural Beak/Gaze encounter replay or full original GPU parity is claimed.
The existing source-composed PC model/resource loader is reused; native
model/texture/copy/sound requests plus real cast/cure replays verify its newly
connected alternate-bank path.

## Verification

All 206 Release CTest targets pass (0 failures, 1637.23s, eight workers).
New fixtures compare 8,048 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 33 saved files are read/checksummed; all 20 distinct
complete files are fully replayed. The 211-spell survey retains 38 admitted
player IDs and 173 family boundaries; actual menus expose 111. Four inspected
renders match fully replayed checkpoint bytes.

Native breakdown:3,072 setter/status/interval/transform calls;3,696 palette
calls with6,496 complete controller/texture frames,224 actor images and224
restored states;1,088 spell cast/use/effect calls;192 read-only native draws
producing127 actual requests. Status/cleanup/action-stack/random helpers run
unchanged. External model/death/wait/texture/sound services are recorded and
verified through existing owners and the real input routes. Full normalized
images, RNG and service order are compared. Retail icon inspection checks
both keys/parts and480 full-cycle raster frames in both facing directions.
Three effect probes produce pixels and restore original resource owners.

All1,372 earlier artifacts/28 manifests remain byte-identical. All four real
save hashes remain unchanged. Normal Slot3 remains runtime128/frame13360/
Map1/gen19/state3246270881843632667, and loads read-only in the new desktop
build at that location. Slot4 remains the level30 Sol/Nacht lab. No push.

## Upstream and next work

Review-only Oracle0.32.0 `f2b061fcabb7b15fe212040406983e415ed1e5f7` remains
separate from runtime gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`,
presentation `c0cc6681b255aace4c8695688b418df374d21897` and menu
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`. Smith's reviewed commit is
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`. The source review records the
externally dirty Oracle worktree without consuming it; neither sibling is
modified by this milestone. Exact committed blobs and fixture hashes are
recorded. Relevant battle action/magic/physical/status/scheduler blobs are
unchanged; auto.py differs only in Memorandom's remembered-command correction.

Field opportunities remain the corrected22-byte event0x96 SetScreenFilter,
camera/fog/backdrop and screen effects. A separate field milestone must pin
any adopted commit/fixtures and independently verify old packet stepping.
Curse addition/presentation, enemy revival action22, remaining spell families,
general Auto-battle, Memorandom's known discrepancy and story boundaries stay
explicit. Next choices are battle utility/status spells (visible Blink14,
Reflect21 and Dispel22 first), separately pinned field presentation/story, or
the Memorandom correction. The player chooses before further implementation.
