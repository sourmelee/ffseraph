# Hidden-character palette restoration — 0.1.256

2026-11-21. Starting FFSeraph HEAD:
`465589f1e2651db9992256bd6d910304251aaf18` (0.1.255).
FFOracle has newer, clean, unreleased Character Lab work at
`238575e8618da6a626f8b368d99e0be3e599309c`; it was read-only for this task.
No gameplay/presentation authority pins were moved to adopt that UI work.

## Cause and general correction

Alba's image pixels and image binding were intact. Her texture retained RGB
multiply `(0,0,0)`, causing the silhouette. The field adapter populated
`FieldPaletteActor.active` from visibility **0x400**, while original Android
`SetPaletteChangeTarget` tests enabled **0x800**, both for group and named targets.
A temporarily hidden but enabled actor therefore missed the reset to its
original palette. The same defect affected the player at the Bubbly Water endpoint.

`FieldActors::sync` now uses the native enabled bit. Actor IDs, image-registry
indices and texture slots remain distinct. No actor-specific exception,
asset replacement, forced palette reset or story change was added. The
existing FFOracle Mobile model (`ffd.mobile.palette_fx.Selection.select`) also
uses enabled bit 2048; this is a Seraph **implementation gap**, not an RE blocker.

[The native manifest](field-palette-targets-arm-256.json) and fixture freeze
**64 original ARM profiles**: group/named selection, eight flag combinations,
absent image and registry slots 0/3/63. The exporter executes the named original
routine and its bit-index helpers with no intercepted callees, checking that
only the native target bitset is written. Default regeneration verifies;
`--write` refuses existing files.

The new regression fails on 0.1.255 and passes with the correction. It also
checks restoring an enabled hidden actor from black to its original palette.
The existing campfire story regression now inspects all four character palettes,
in addition to the original frame/fingerprint, drawing, cleanup and save checks.

## Archived failure verification

- Campfire B: `build/campfire-255/after-android/B-diana.ffsave`, frame **583506**,
  runtime fingerprint **8816149562667059760**. Alba image **18/p0**, texture
  **47** (registry 3), changes from black to neutral RGB multiply `(1,1,1)`.
- Post-quest: `build/map-camera-254/faerie-battle/bubbly-session.ffsave`,
  frame **891738**, fingerprint **7270567208659901932**. The player now renders
  normally from this exact endpoint, without needing an ordinary reload.
- Both older suspended sessions verify their saved endpoints under 0.1.256.
  Rendered evidence and explicit palette inspection supplement fingerprints:
  the historical general field fingerprint does not hash every palette color.
- Both campfire asset routes retain every previously frozen A/B/C/arrival/D
  gameplay fingerprint. No HP, inventory, story flag, scheduler or RNG changes
  are introduced in those routes. The main campaign checkpoint stays untouched.

Local before/after palette dumps and native 640×384 images are under
`build/silhouette-256`, including `camp-before`, `camp-verified` and
`quest-verified`. Native captures are separate from original saves.
Only the affected sprite pixels change: **732** at campfire bounds
`(338,161)..(366,207)` and **971** at quest bounds `(306,161)..(334,208)`.
The rest of each corresponding frame, including terrain and illumination,
is byte-identical. `silhouette-comparison.png` keeps both pairs side by side.

## Original Mobile comparison

The original **Chapter3.sp** supplies the matching Mazewood Map 103, event 1:
**308 commands**, Diana message 181 at **block 34**, and the same night-palette
RGB **(75,75,219)**. It contains **no AddEffect (0x25) or RemoveEffect (0x26)**.
Android adds the 6/51 procedural light; its Diana line is block 37.

The Mobile flame is character image **92/p0**, template **18**, animation **0**:
three **16×16** cells in a 48×16 sheet, alpha 0 or 255. The existing JVM oracle
executes the original fire renderer for **32 frames**, all matching FFOracle,
and the original palette routines for **36 cases**, zero mismatches. The Java
palette selector independently tests enabled bit 2048 too.

Thus identical whole-scene lighting should not be asserted between the original
Mobile and Android releases. Both FFSeraph launchers intentionally use Android's
engine and effect archive with different artwork. No light is removed from the
Mobile asset launcher. [Comparison metadata](mobile-campfire-comparison-256.json)
pins the jar, scratchpad and relevant data; local JVM evidence includes frame
digests and a component capture. This is original component/script evidence,
not a fabricated campaign or a pixel-matched whole-scene Mobile capture.

## Regression status

The complete Release build succeeded. The initial CTest run passed **322 of
326** cases in 2064.39 seconds. The four failures were actor visibility, actor
parameters, map lifecycle, and party join. Their palette target assertions
used the old visibility predicate. The corrected tests independently verify
visibility, the native enabled bit, and shared image ownership. All frozen
actor-record vectors, script-work checks, and event-order assertions remain
intact.

The focused rerun passed **7 of 7** cases, including all four initial failures,
the native palette targets, and both campfire routes. All **326 distinct CTest
cases** therefore passed across the two runs against the same production code.
Logs and XML are in `build/silhouette-256`, under `build-all.log`, `full.log`,
`full.xml`, `rerun.log`, and `rerun.xml`.

The protected player/Debug saves, both primary campaign checkpoints and the
original campfire reference remain unchanged. No pushes, new ability admissions,
save-format migration or further story advancement are part of this correction.
