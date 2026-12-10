# Field item appearance

Automatic stop #905 reproduced on 0.1.317 from the unchanged desktop suspend
at Map 700, frame 1750908. The next neutral tick evaluated a field event header
with an item condition. FFOracle's `ffd.field.scheduler` reads a signed
big-endian item ID at header bytes 29–30. `CheckEventAppearItem` requires a
positive count in the active bag and a slot marker other than −1. A direct
comparison of the hash-pinned original ARM `CheckEventAppear` passed all
eight combinations tested with item 0 and item 273. The change reuses the
engine's existing item stock owner and keeps archived failure playback.

A scan of 18,833 headers across 1,679 map records in the Android map packs
found one use of that slot. It is story bank 9, Map 700, event 14, with item 0.
The recorded session advanced by 180 ticks to frame 1751088 and rendered the
field. The active bag, −1 marker, and positive and zero count cases have live
field predicate coverage in `field_contracts`. The member-appearance contract
also exercises the established timer window alongside the member condition.
