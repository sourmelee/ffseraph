# FFSeraph 0.1.124 — plain White/Black HP spells and target palettes

Started clean at `c4a6a9b2fedb53fefeec36ac7db42f100aa6c37d` (0.1.123).
This verified battle batch adds ten spells while preserving all actual saves,
normal story and earlier evidence. No moving sibling tree is consumed.

## Outcome

- Cura 7, Curaja 13, Curaga 19, Fire 25, Blizzard 26, Thunder 27, Fira 31,
  Blizzara 32, Thundara 33 and Flare 46 complete real UI casting, target effects,
  exact MP payment and native action return. All ten are individually exercised.
- The original Fire stop verifies its full old partial state before rebuilding
  the independently captured successful prefix. Its altered fingerprint rejects.
  Fire resumes and returns at frame 7756.
- Blizzard targets both actual Goblins. Both receive HP damage and target
  palette work, and both palettes are restored at native return.
- Real UI Fire targets both party members, followed by real UI Cura-all:
  Sol: 1010 -> 956 -> 1010, Nacht: 1010 -> 960 -> 1010. Positive pending HP, actual recovery, single MP costs and return
  are asserted. No live HP/MP/RNG/action/formation injection is used.
- 22 new full checkpoints replay, including active effects and palette work.
  The broader survey has 211 learned spells, 111 actual menu entries, 13 admitted
  execution records and 198 explicit family boundaries. Its 21 checkpoints and 15
  distinct state replays pass; Fire now completes and the two unrelated negative
  representatives preserve their own boundaries without MP payment.

## Native scope

The plain data guard owns White/Black categories 1/2, HP family 1, modes 1/2 and
formulas 1/2. Native signed HP, stats, hit, elements, defense, revision, multi-target
scaling, costs/seals and source attribution are retained. New all-target spells
use model-aware native target-list ordering rather than actor-slot order.
Earlier Cure/Libra/Poisona and physical-backed spell behavior is preserved.

Target palette mode2 owns the original texture list, color table, triangle cycle,
duration 8, reverse/delay, actor 62a and final restoration. Palette selectors are
required: Cura has none and creates no rotation. New tagged controller/texture
state, including raw float bits, enters the checkpoint fingerprint conditionally;
older tag-false states retain their original shape.

The original global tint action phases and background layering are implemented
and native-fixture verified. All admitted retail records have zero tint fields,
so no live tint observation is claimed. Dynamic Reflect, Runic interception and
chant/refund, high-cap/drain, status/timed/aura, group/extra/shake, scripts/Fusion,
special HP formulas and item consumption remain explicit boundaries. Native-only
profiles cover absorption and undead reversal; the live lab route does not
claim naturally encountering those conditions.

## Verification

- 147/147 unique Release CTest targets pass, zero failures, 1065.04s with four
  workers. The complete Release build and updated live-test build succeed.
- 512 original spell profiles compare complete normalized battle images, RNG,
  numeric HP and ordered services: 128 numeric, 128 pending HP, 96 casting, 96 use
  and 64 effect phases. Retained dependency/Reflect/Runic/chant and legacy gates
  are checked separately by the C++ test.
- 1, 944 original palette invocations cover 54 profiles, 27 colors, both sides,
  zero/one/two or missing textures and delays: 3, 132 complete frame states plus
  108 resets. Ownership guards, actor 62a and GL_BLEND raster checks pass.
- Both new native fixtures regenerate byte-for-byte; zero NULL hits across
  2, 456 top-level original invocations. Original binary, decompile, harness,
  color table, exporters and fixtures have exact hashes in the evidence.
- All 417 previous frozen artifacts and 15 manifests match; actual Slots 1–4
  retain their starting hashes. FFOracle and FFSmith stay clean and untouched.
- New rendered effect/palette screenshots are visually inspected. Integer
  nearest-neighbor scaling remains unchanged.

## Authority and next targets

Gameplay 0.13.0:`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
Presentation 0.19.0:`c0cc6681b255aace4c8695688b418df374d21897`.
Menu:`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Oracle:`3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith:`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Eight immutable source records show the relevant Android battle code unchanged
since the gameplay pin. Only Mobile documentation differs. No newer update is
adopted. The new fixture hashes are:

- HP:`efc671b97970d53d18ac3156269cfc826d894894103ee4b908dd17b45595c061`.
- Palette:`3a803b0a4a01b344b5b0dbfc54dd20cf4374defd3261075f43e8f4a716c475b0`.

Next reasonable batch: original group visuals for Holy/Firaga/Blizzaga/Thundaga,
or status/timed spells with complete effect/removal ownership. Preserve normal
Slot 3 and the separate Slot 4 lab. See `docs/BATTLE_HP_MAGIC.md`, the validation,
live/survey JSON and `hp-magic-fixtures.json`. Local commit only; never push.
