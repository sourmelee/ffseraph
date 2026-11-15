# Map 2901 screen logo fade in 0.1.237

The Map 2901 cutscene uses either entry 69 or 73 from effect bank 7.
Both have one event layer and four type-3 animation layers. They
share the affine animation path used by the Map 9 logo and keep their
own animation and texture bindings. The effect's own keys drive the
30-frame fade. The original effect wait, record lifetime, and both
endpoints retain their existing owners.

FFOracle `94b763edcf02af689f900c1cd165d3afc747d149` documents the draw
stream in `docs/formats/effects.md`. Twenty sampled draw traces across
the two records matched the original Android ARM routine. Native
rasters of the same frames were within two RGB levels per channel of
the model. Each variant's resource regression verifies four animation
layers, two objects, the original ready trigger, and explicit removal.
Entry 73 also verifies cleanup through the next map's field-init
reset. Released controllers, animations, objects, and texture
references all return to their empty states. The old binding failures
remain verifiable when loading a historical replay.

The original ARM library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The 7/73 record SHA-256 is
`53d895405c7fdbaf24abf8276b23e85a50237392d45f1fafd1b497c9b3154220`
on both launchers. Tests and comparison logs are in
`build/screen-effect-237`. Four focused Release CTest cases passed,
and the direct rendering and release regression passed on both asset sets.
All 25 existing save files matched their prior hashes.

## Live cutscene

Both launchers reproduce the previous block 3 stop from the copied
Map 2900 recovery. The updated runtime starts the fade at frame 322716,
renders all 30 frames, and completes the fade at frame 322745.
At frame 322793, Map 2901 requests Map 0 at (1, 1) in scenario 2.
The loader stops at the missing story-bank switch before the map
handoff completes. Both runs match runtime fingerprint
`2202223355322810575` and 55956 field RNG draws.

The two direct Map 2901 entry recoveries are byte-identical, with SHA-256
`df30b2ecf1a994ca493b506e87b5eeaa8c0130ee98565f3aee36461a0f6ebe4d`.
They are in `build/screen-effect-237`. The original handoff calls
`LoadStoryGameData` before reading the destination map.
FFOracle describes that boundary in `ffd/field/map_load.py`.
The ordinary Save 8 route remains at Map 2517.
