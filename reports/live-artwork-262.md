# Live artwork and save recovery

All 22 native saves in the portable installation recorded game-data
fingerprint `7910758241964154391`. The fresh portable import differs from
the two earlier asset folders in audio and system-message bytes. The native
loader rejected the copied Save 19 with the fresh import and restored it
with either earlier asset folder. Both earlier folders gave Map 507,
frame 781911, state `2703094496744903003` and 182421 RNG draws. The launcher
can use the earlier extracted Android directory directly. Compatibility
checks remain in force, and the original save slots were read-only.

F1 selects a display-only artwork profile. A frame selects the decoded
Mobile PNGs by original filename and canvas dimensions. Existing scene
owners, palettes and game data stay in place. Old materialized hybrid
profiles are readable through their overlay directory. New imports store
only the base and the separate PNGs. The overlay is decoded before it is
available to switch, so a malformed image cannot leave a half-switched scene.
The full retail overlay adds about 375 MiB of decoded pixels.

Field and battle each completed an Android → Mobile → Android cycle.
The alternate pixels differed and the restored raster matched exactly.
The field remained at frame 9147 with fingerprint `3717699080344846890`.
The battle remained at frame 8149 with fingerprint `17342679418229198690`.
Both input journals stayed fixed. The archived checkpoint suite and all
seven launcher tests passed.
