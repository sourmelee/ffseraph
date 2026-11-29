# Map 209 screen animation and Chapter 4 continuation

FFSeraph 0.1.267 starts from 0.1.266 at
`b7b75de5795cb02c05487877f721f241c471c33d`. FFOracle was read at
`b913dbefd22cb44987d5195b772adb431a9007ab`.

## Field effect

The archived Map 209 session restores at frame **900362** with runtime
fingerprint **2642829910521267048**. On 0.1.266 the next neutral input
stops at `Opening effect binding unavailable for 6/53 variant 0`.
The original packet in story bank 4, Map 209, event 0 uses two absolute
endpoints. Its controller has a transform parent, three independent
animation layers using 4/147 and a solid rectangle.

FFSeraph now admits that layer combination through the usual field
effect manager. It uses the shared affine sprite draw path and the
original eight animation-controller orientations. The existing archived
binding guard still reproduces the exact preallocation stop when a replay
requests it.

The [ARM exporter](../tools/export_field_screen_animation_arm.py)
loads the retail packet and runs it with a controlled 98-tick wait and an
explicit remove command. The original Android ELF and FFOracle agree on
all 103 lifecycle ticks, evaluated keys, and the complete active
controller draw stream. This includes **285 animation** and **98
filled-rectangle** calls. The controller continues issuing draws after
its nominal 90-tick duration until the script removes it. Seraph tests
match the [key and draw fingerprints](../tests/fixtures/field_screen_animation_arm.txt)
on both asset sets, draw all 98 active ticks, check that the sprites
contribute pixels, and verify controller, endpoint and texture cleanup.

Map 1000 holds the same effect as battle takes over. The exporter also
executes original `FieldClass::ReleaseEffect` with that controller
still active. It verifies that the field record, controller, animation
and object slots are cleared. FFSeraph lets its existing manager release
the held effect after the separately owned encounter transition finishes.

The exporter checks SHA-256 for the ARM library and the animation and
effect archives. It writes only derived fingerprints and counts.

```powershell
$env:PYTHONPATH = (Resolve-Path build/arm-oracle-deps).Path
python tools/export_field_screen_animation_arm.py --out build/map209-267/vector-regenerated.txt
```

## Continuous native continuation

Both archived stop prefixes preserve the copied Chapter 4 route's existing
20× reward rates. The continuation uses normal input and makes no manual
story-state edits. Both asset sets load the 707-input prefix and run
175 more ticks to controllable Map **1000** at **(6,25), layer 1**.

| Check | Android and Mobile result |
| --- | --- |
| Original stop prefix | Map 209, frame 900362, RNG draws 207001 |
| Exact endpoint and reload | Map 1000, frame 900537, runtime fingerprint 13536527680063691045 |
| Endpoint gameplay state | Persistent fingerprint 10856496284347267874, RNG draws 207003 |
| Ordinary save cross-load | Both directions render Map 1000 and reach stable field at frame 900579 |

Each asset set has an ordinary `continued.ffsave`, a bounded
`continued-session.ffsave`, and two 640×384 render captures under
`build/map209-267/{android,mobile}-verified/`. The exact session uses
the headless text layout. Use the ordinary file for desktop play.
The original stop prefixes and their attempted inputs remain in
`build/eduardo-return/{android,mobile}/automatic/`.

```powershell
build/Release/seraph_native_session_probe.exe ../Android/proper_obb build/eduardo-return/android/automatic/stop-01-before.ffsave build/map209-267/android-repeat 2000
```

From the ordinary Map 1000 save, movement toward the exit
(`111133030000002200000002000000000000`, using 0 up, 1 down, 2 left and
3 right) reaches a field-to-battle handoff at frame **901276** (runtime
**14006291795445415945**). The archived stop in
`build/map209-267/{android,mobile}-exit/` retries with neutral input.
Both asset sets pass the handoff, win Formation **133** and return to
controllable field at **(6,7), layer 0**, frame **902929**. The exact
runtime fingerprint is **5773515948346345827**, with persistent
fingerprint **12021245521130428354** and **207818** RNG draws. Copies
and renders are in `build/map209-267/{android,mobile}-battle-next/`.

Four more steps up from that ordinary save reach Map **1001** at
frame **903032**. Both asset sets reach controllable field at
**(12,20), layer 0**, frame **903045**, with runtime fingerprint
**5763467893205007680** and **207822** RNG draws. The ordinary and
exact saves are `map-1001-route.ffsave` and
`map-1001-route.session.ffsave` in
`build/map209-267/{android,mobile}-exit-after-battle/`. Both exact
sessions restore and render. Both ordinary cross-loads settle at frame
**903087** with persistent fingerprint **12400228060289798212**.

All **11 focused Release CTests** pass, covering the field effects on
both asset sets, original effect and Boost vectors, manager teardown,
native save, archived replay, stop capture and the Windows title
frontend. Full logs are in `build/map209-267/ctest-final.log`.

The ARM test covers controller behavior and original graphics calls.
The live continuation and ordinary cross-load were rendered by FFSeraph
headless. Whole-scene original-device visual comparison and a manual
playthrough remain outstanding. Battle admission counts are unchanged.
