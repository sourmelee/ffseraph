# FFSeraph 0.1.177 — boss death and the Manatoise victory

The shared action dispatcher now runs action `0x19`, the boss-death
sequence selected by the enemy record's boss flag. It plays battle
effect 6/48, waits for effect frame 120, applies the red palette
transition, breaks static sprites into four-pixel rows, and keeps the
original shared RNG order. It ends the action with KO and either hides
the static model or selects the animated death pose. Ordinary enemy
disappearance uses its existing owner. The desktop renderer uses
clamped source edges for the boss fragments and the shared effect
circle fan for the death effect.

FFOracle `d410c864a5b5161c3a2c1fb2a42d69a799935d4d` supplies the action
contract in `ffd/battle/action.py`, the boss-class rule in
`docs/formats/battle_resolution.md` and the circle-fan rule in
`docs/formats/effects.md`. The pinned Android binary supplies the
static-object crop, particle allocation, effect-clock gate and
sampled draw details at the integration boundary. Its SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

`tools/export_boss_death_arm.py` generates six synthetic profiles
and 702 action ticks. They include animated and imageless models,
missing and delayed effect owners, partial and full pools, and odd
image dimensions. Seraph matches the complete normalized battle and
live particle images, object crop, sound reservation, animation, and
RNG consumption. The fixture SHA-256 is
`a093f3f3cca5e64e1f5bc2a13a03845df096938371ae773603780f9c61ee16c9`.
The existing effects test also draws the retail 6/48 effect across
its full lifetime and checks that drawing leaves battle state intact.

## Save 6

The non-Mobile Opening Preview's Save 6 matches automatic capture
248, Northern Cave 1F, map 902, formation 151, frame 82110. Its
SHA-256 is `cf38062f319a9164eb41cb9a5e386a6c1e438d357f50b9e32b9f4ecd0d18f7cf`.
Replay validates the original failed tick before it retries the
action dispatch. The standard launcher renders the live crop,
particles and effect fan at frame 82260.

The ordinary-input replay completes the victory and returns to the
cutscene on map 902, generation 85. It reaches event 14, block 49,
offset 10967 at frame 83077, where opcode `0x79` assigns a member's
name. Inputs, captured checkpoints, route logs and the preview
image are under `build/manatoise-177`. The earlier automatic
capture 241 reproduces a separate effect-sprite rectangle issue at
frame 81573, before the finishing hit.

## Regression checks

The full 4,580-context battle census matches 0.1.175 for magic,
commands, scripts, metrics and failure groups. The learned survey
has 67 admitted IDs, 144 unsupported IDs and 111 menu entries. The
preservation check covers 3,901 historical artifacts and six live
save files, including Save 6.
