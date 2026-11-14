# Map 2011 and direct field recovery

Baseline `63ef97e` (0.1.225). The manual stop report at frame 203532
named the still-published Map 2010 and mismatched layer/scroll owners.
Watchbeast had already returned to field mode. Map 2010 event 14 changes
to Map 2011 at block 84. The destination has background animation entry
4, palette 0, speed (0, 0). The old loader threw before creating the new
scroll array, then desktop painting replaced that error. A native save
session at the time emitted a last-stop report without a replay bundle.

The loader now binds the original resource animation and its textures.
The field tail applies the original signed remainder and advances the
controller. Desktop 2D drawing repeats the animation with the original
one-pixel copy overlap. Projected background animation remains outside
the experimental perspective renderer. Authority is FFOracle
`40054778383c45c64c444536c5444e986958e3e8`,
`ffd/field/backdrop.py` and `docs/formats/maps.md` (ARM), and
`libjniproxy_c.c`'s LoadBGLayerAnime for resource binding.

Used a copy of the user's native Save 5 and followed the ordinary route
through Maps 2007, 2009 and 2010. The test temporarily set Watchbeast's
battle HP to 25 to isolate victory and the field handoff. The normal
victory, Map 2010 reload, post-battle script and new Map 2011 load ran
through field control at frame 196567. A cold load of the native recovery
entered Map 2011 directly at 195366, matched the rendered arrival, and
matched the persistent fingerprint on every subsequent tick through field
control (`10045499485205183548`). The original manual battle state had
only diagnostics available. The same recovery file loaded with Mobile
assets and reached field control there as well.

The Windows frontend test exercises the recovery menu and a paint
after cold load. The native save and automatic capture contracts
passed, alongside the battle return and field rendering tests.
Existing player saves and archived stop evidence were preserved.
