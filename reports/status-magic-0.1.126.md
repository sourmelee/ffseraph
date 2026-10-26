# FFSeraph 0.1.126 — Slow, Haste, Protect and Shell

Started clean at `ef4205ec66741060a0a583e05b9e77c1ba9d85fd` (0.1.125),
2026-10-26. The separate Sol/Nacht lab now completes the four timed factor spells
through casting, per-target effects, application, status display and expiration.
The existing story saves are retained. Exact scope is in `docs/BATTLE_STATUS_MAGIC.md`.

## Verified behavior

- Six real UI casts cover Protect 8, Shell 15 on both party members, Haste 18,
  Slow 4 and Slow followed by Haste. Single exact native MP payments are 8, 10,
  16 and 7 respectively. No HP/MP/RNG/action/formation/status injection is used.
- Protect returns at frame 7773 and expires at 9813. All-party Shell returns at
  7784 and expires at 8720. Haste returns at 7802 and expires at 9898. Slow
  returns at 7770 and expires at 8559. Opposing Haste returns at 8305 and expires
  at 10347. Each expiry uses actual scheduler ticks and UI Defend commands.
- Native factor/timer words at return are Protect 24/1350, both Shell targets
  24/630, Haste 24/1350 and Slow 8/540. Haste replaces Slow with its fresh timer.
  The existing HUD shows the correct icons. Persistent palette priority is
  speed, Protect, then Shell; colors and complete restoration are verified.
- All 27 saved before/effect/palette/return/expiry checkpoints replay fully.
  Active status palette work affects the complete state fingerprint; older
  tag-false fingerprints preserve their historical shape.
- A preserved, hashed 0.1.125 library reproduces Protect's original stop at
  frame 7657, Map 1, generation 14, MP 111. Loading verifies failed state
  4217844766003886434 before rebuilding independent prefix 12668254840299753117.
  Tampered state rejects. Migration is restricted to IDs 4, 8, 15 and 18.
- The 211-spell survey admits 21 player IDs and retains 190 family boundaries;
  actual default menus expose 111. Its six earlier live representatives,
  21 saved checkpoints and 15 unique full replays still pass.

## Validation

All 153 unique Release CTest targets pass. The full run took 1179.96s with
four workers and passed 152 targets. Its only failure was an old test expecting
automatic Haste to remain unsupported. The test now checks still-unowned
automatic Regen and passes its focused rerun (0.54s). Production code did not
change after the full run. Both original full-run and focused logs are archived;
the validation JSON records every final target result.

Three independently regenerated fixtures compare 3,760 original ARM invocations:

| Evidence | Native calls | Checked output |
| --- | ---: | --- |
| Spell queues and actions | 872 | 360 timed queues, 192 cast, 192 use, 128 effect; full normalized battle images, RNG and ordered services |
| Factors and interval | 512 | 192 setters, 192 shared timer checks, 128 whole intervals; full images and ordered wait-animation calls |
| Persistent palettes | 2,376 | 72 profiles, 4,176 controller/texture frame states, 144 actor images, 144 restored states |

All native invocations have zero NULL hits. Fixture/report regeneration is
byte-identical. Native seams, source hashes and normalized pointer identities
are explicit in each report. These checks do not claim whole GPU/widget parity.
Four actual runtime screenshots were inspected; integer nearest-neighbor
scaling remains intact. The rendered images show the expected status colors and
HUD icons without tinting the menus.

All four actual player saves and all 543 earlier frozen artifacts/17 manifests
retain their starting hashes. No player slot or sibling repository was written.

## Pins and remaining scope

Gameplay 0.13.0: `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
Presentation 0.19.0: `c0cc6681b255aace4c8695688b418df374d21897`.
Menu: `b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Oracle: `3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith: `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Twelve immutable source records show relevant Android action/magic/physical/
status/scheduler code unchanged since the gameplay pin; only Mobile document
additions differ. Both sibling trees remain clean. No newer update is adopted.

New fixture hashes:

- Spells: `133a06d1ac3d29ee99afc34fabc7b29514d16a233e255dd56a6ba62baabec4e1`.
- Factors: `d81d7468a57558e362c718c0eb83cafebfe2ad4093d537031567d247d4413c72`.
- Palettes: `95fb22d4b48dcd871644337783cda29faeaca532a47adcaca36c4d008c9f2c18`.

Periodic HP/MP and element expiry, Regen/other ailments, unrelated attack or
defense factors, Reflect/Runic/chant-refund, group/extra/shake effects, scripts/
Fusions, drain/MP/high-cap formulas and item consumption remain explicit
boundaries. Next reasonable batches are remaining timed ailments/periodic
owners, or shared effect routing for Quake and Comet. Preserve normal Slot 3
and the Slot 4 lab. Local commit only; never push.
