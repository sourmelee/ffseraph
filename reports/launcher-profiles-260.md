# Desktop launcher and startup artwork profiles

The source launcher calls the approved converter from FFOracle
`00e5599a3ff7c848d612da490dcda090ee80f514`. It resolves character mapping
paths from the catalog and reads the native and secondary tileset donor
declarations. Source selections are explicit and retained by path and SHA-256.
The import validates PNG decoding and original canvas dimensions, stages a
complete profile, and activates it through one manifest. A failed or
interrupted conversion leaves the previous profile selected.

## Retail verification

- A clean import from copies of the Android OBB, six Mobile scratchpads and
  optional JAR extracted 2,533 Android files. All 874 selected recipes ran
  without conversion errors. The hybrid changed exactly 1,040 PNGs and
  zero other files compared with the imported Android base.
- Android artwork remains for the 126 outputs with different canvas
  dimensions and the two HUD PNGs paired with new animation data.
  The generated animation table was also excluded.
- All three profiles start through the new launcher. The Tk smoke test
  created the three launch choices and source selectors. Repeating an
  unchanged selection reused the active profile.
- A Chapter 3-only import produced 131 PNGs and reported the 19 recipes
  that require donor chapters. It reused the extracted Android base and
  left the prior full profile available. Restoring the full selection
  reproduced all 1,040 artwork hashes on the same Android base.
- On the same copied native save, both imported profiles restored Map 1 at
  frame 9148 with runtime fingerprint `13916405558789175290` and 935 RNG
  draws. Both reached frame 9190 with persistent fingerprint
  `10998715295700960416`. The restored images differ by 245,664 pixels.
- The archived checkpoint suite passed on the established Android assets.
  The separately extracted OBB differs from those assets in original
  audio and system message bytes. The old field replay requires matching
  data. The native comparison used a test save captured on the imported
  data. The older legacy-conversion diagnostic diverged at tick 745 on
  both the established Android directory and the imported OBB. Numbered
  saves were left intact.
- Six Python tests cover repeat selection, changed scratchpads, corrupt
  replacements, preservation on error, sources changing mid-import and
  nested donor declarations.

The hybrid is selected at process startup and occupies a separate copy of
the game directory. Live artwork switching is the next milestone.
