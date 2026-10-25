# Plain White/Black battle HP spells

Milestone 0.1.124 starts from clean commit
`c4a6a9b2fedb53fefeec36ac7db42f100aa6c37d` (0.1.123).
It continues the requested battle subsystem batch using the separate Sol/Nacht
lab. All four actual player saves, normal story and the earlier frozen evidence
are preserved. FFOracle and FFSmith remain untouched at their committed pins.

## Supported family

Ten additional player spells now use their original battle action sequence:
Cura 7, Curaja 13, Curaga 19, Fire 25, Blizzard 26, Thunder 27, Fira 31,
Blizzara 32, Thundara 33 and Flare 46. Existing Cure 1, Libra 2 and Poisona 3
retain their historical outputs. The lab has 211 learned player spells, of which
13 now enter owned execution families and 198 retain an explicit family boundary.
Its default loadout still exposes 111 actual menu entries; 100 learned spells
need other loadouts. Learning, menu exposure and complete execution remain distinct.

Admission is based on the original data: White/Black categories 1/2, HP family 1,
mode 1 damage or mode 2 healing, formula 1/2, and only owned flags and visuals.
The predicate excludes drain, high damage caps, scripts, status/timed effects,
persistent auras, special formulas, group/extra effects and shake. Holy and
third-tier elemental spells have group visuals; Quake also needs group/shake,
Comet an extra effect, Bio a timed effect, and Meteor/Ultima their action scripts.
Matching Fusion formulas stay outside this White/Black milestone.

Ordinary spells have Reflect/Runic eligibility flags. Those flags are admitted,
while active Reflect, Runic interception and chant interruption retain explicit
boundaries. The chant branch needs a separate MP-refund and animation owner;
it is never treated as ordinary damage. Item-borne magic/consumption, fallback
targets without the existing native owner and other special families remain
guarded. Unknown families still stop before MP payment or RNG use.

## Damage, healing and target order

The new family uses original hit, elemental, character-stat, defense, revision,
multi-target scaling and signed pending-HP math. Healing reverses for undead;
elemental absorption retains native signs. These uncommon conditions have native
fixture coverage, not a claim of naturally finding them on the live lab route.
MP costs and seal checks remain native and run once per cast.

New all-target spells use the verified model-aware CreateTargetIDList ordering,
including native sorting, through the actual model list. They do not substitute
actor-slot order. New attribution records the source side. Cure/Libra/Poisona
and the physical-backed family keep their historical contracts and ordering.

Casting action 2, use 11 and effect 12 complete through normal target effects,
pending HP application, status-palette restoration and action-stack return.
The original global tint phase writes the battle image at offsets 0x50–0x68.
Its background overlay is drawn after the background and before actors/effects,
matching DrawBtlBg. None of the admitted retail records requests a global tint:
that branch is verified by original ARM fixtures rather than claimed as observed
in these live casts.

## Target palette ownership

The target helper resolves the actual actor object and its bound texture IDs.
Successful targets with a palette selector call original CreatePaletteFade and
event mode 2 with native color, duration 8, reverse cycle and delay. Empty image
lists do not create palette work or set actor byte 0x62a. Missing live ownership
stays a boundary; invalid IDs are rejected before mutation.

Mode 2 has its own `magicRotate` adapter tag. Existing mode 1 fades retain their
behavior. Native event work, texture colors and looping are compared frame by
frame; status-palette restoration clears the new work and actor flag. Spells such
as Cura have no target-palette selector and create no rotation.

Only new tagged palette owners add fingerprint records. Those records contain
the complete controller/texture state and raw float bits. Earlier checkpoints,
whose new tags are all false, keep their fingerprint shape. New active-palette
checkpoints reconstruct the exact visual work, and deliberate changes to that
work change the fingerprint.

## Real input and checkpoint recovery

The archived 0.1.123 Fire stop is at frame 7642, Map 1, generation 14, formation 1.
Its failed partial state is `17507676108508280030`; the independently captured
successful prefix is `542552795140279719`. Upgrade first forces the original
family boundary on that final tick and verifies the complete old state. Only
then does it rebuild the prefix without the failed tick. An altered old partial
fingerprint is rejected. Still-unsupported spell boundaries are not migrated.

The live verification uses the original seed and ordinary UI input:

- Resume that stopped Fire, damage the selected Goblin, restore its palette
  and return from the native action.
- Independently select Blizzard against all enemies and damage both actual
  Goblins, with both palette owners observed and restored.
- Select Fire against all party members to create two real surviving injuries,
  then select Cura against all party members and verify positive pending HP and
  actual HP recovery for both. No HP, MP, RNG, action or formation is injected.

Before, active effect/palette and returned checkpoints are saved separately from
player slots and fully replayed. MP payment, native child actions, target effect
IDs, HP changes and complete action return are asserted. The broader 211-spell
survey now expects Fire to complete; Chocobo and F-Ability 155 retain their own
unchanged family boundaries without paying MP.

## Original-binary evidence

`hp_magic_arm.txt` contains 512 original ARM profiles: 128 numeric damage,
128 pending HP, 96 casting, 96 use and 64 effect phases. They compare normalized
complete battle images, RNG counts and ordered platform services, including
all-target sorting, MP/seal behavior, undead reversal, absorption and global tint.
Retained dependency, Reflect, Runic, chant, high-cap and legacy guard cases are
also checked by the C++ contract test.

`magic_palette_arm.txt` contains 54 native profiles covering 27 colors, both
sides, zero/one/two textures, missing textures and delays. There are 1,944 original
calls, 3,132 complete controller/texture frame comparisons and 108 reset states.
Owner guards, actor 0x62a behavior and the existing GL_BLEND raster are checked.
Together the two exporters execute 2,456 original ARM calls with zero NULL hits;
both fixtures regenerate exactly.

The pinned original shared object, decompile, harness, exporters and fixtures are
hashed in the new reports. Prescribed RNG inputs, normalized pointer identities
and recorded platform animation/effect callbacks remain explicit seams. Whole
GPU/widget parity is not claimed. Immutable Oracle action, magic and physical
sources are unchanged from gameplay 0.13.0; the documentation adds only Mobile
details. No newer upstream update is adopted.

See `reports/hp-magic-0.1.124.md`, `reports/hp-magic-validation-124.json`,
`reports/hp-magic-fixtures.json` and `reports/commit-0.1.124.txt` for final counts,
hashes, rendered evidence and the GitHub Desktop description. Next reasonable
batch: status/timed spells with their complete effect and removal owners, or the
remaining group visuals needed by Holy and third-tier elemental spells.
