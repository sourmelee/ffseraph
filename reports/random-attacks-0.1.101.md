# FFSeraph0.1.101 — static random-enemy attacks

Baseline:1661cf8de34add61942b7dba6e564fbe44c6f9cf (0.1.100). This is the
next verified combat checkpoint within the authorized first milestone. The order
remains1→4→3→2, with field main menu/status first. Normal encounter victory,
rewards and field return remain unfinished; no result is fabricated.

## Exact authority

Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96 and presentation
c0cc6681b255aace4c8695688b418df374d21897 remain pinned. The scoped Item
pin b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b is unchanged. Read-only
FFOracle metadata still observes34bdd2510de1e3e47a7a1d55604e4e998247dc8b
(0.30.0); no newer commits or model updates were adopted. Both sibling
repositories remained clean and untouched.

Original ChrActionAttack sets this exact static-image palette profile:
`SetPaletteEventAll(texture,2,-1,255,-1,255,1,false,0)`, waits six ticks and
restores SetStatusPal. The native adapter connects that existing action owner.
Only a neutral base palette and this fixed profile are accepted; all other
active event profiles retain explicit boundaries. Float's already verified
original type0 routine is also connected to damage completion; non-Float
status effects retain their missing-owner boundary.

The ARM exporter pins the original shared library/decompile and the existing
35d120 harness. It executes32 profiles over16 original monster texture IDs,
with valid/missing textures, SetOriginalPalette, SetPaletteEventAll and eight
PaletteExec frames each:320 original executions,256 timing/color projections.
The only prescribed service is GetTexture for the exact selected image owner.
There are zero NULL accesses; unselected controller images remain unchanged.
Colors retain exact float bits and cadence0,1,1,0. Native controls and base/change
work are checked independently by the PC fixture consumer.

## Visible flash

Original MtxGraphics3D::BindTexture maps multiply×command tint to the texture
environment color and add to the primary color. The software renderer supports
only the verified binary white profile using the GL_BLEND texture equation,
including source alpha, transparent edges and command tint. The equation is
specified in [OpenGL1.3 table3.23](https://registry.khronos.org/OpenGL/specs/gl/glspec13.pdf),
printed page149/PDF page161. Desktop integer nearest-neighbor scaling stays
unchanged. This is a scoped software raster implementation, not Android GPU
pixel conformance or adoption of FFOracle's newer drawing models.

## Live encounter and saves

The actual Counter route still selects formation4 and enters at8064, with party
slots0,1,3 and enemy slots5,6,7,8. The first enemy flash starts at8149 and its
existing wait/restoration continuation runs. Real command selection and damage
completion advance to8258/Map1/gen12/cell71,77/field RNG472. The next retained
boundary is `BattleScene retained ReflectionDamage requires DeadBtlCharacter: formation 4 from Map 1`.
Unsupported retries stay frozen. Enemy death, drops, death actions, victory,
rewards and ordinary battle return remain required before milestone1 is complete.

The archived0.1.100 attack-stop checkpoint was captured with its unchanged
production core before this implementation. Its exact original core/driver/save
hashes are in checkpoint-0.1.100-intake.json. Loading verifies the old complete
failed-tick fingerprint, independently rebuilds the successful prefix, then
runs the real flash. The0.1.99 query-stop upgrade still passes. New-version
checkpoints at the next actual death boundary replay exactly. No user save or
preference file is touched by the regression checks.

## Validation

Release build and all105 CTest targets pass, zero failures,203.41s. The live
regression includes14 read-only active-flash rasters, the unchanged gapped seven
actor order, exact old0.1.99/100 failed-tick upgrades and new death-boundary
checkpoint replay. The actual Windows preview captures at8150/8151 show the
neutral/white phases with all seven actors. A separate preview reproduces the
exact8258 death boundary. These images were visually inspected.

Exact hashes: [fixture manifest](random-attacks-fixtures.json),
[ARM evidence](static-attack-flash-arm.json),
[old checkpoint provenance](checkpoint-0.1.100-intake.json).
Original expected fixtures, native/field inventories and whole-family
conformance status remain unchanged. No push.
