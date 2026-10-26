# FFSeraph 0.1.129 — Quake, Comet and shared effects

Started clean at `8ea7109a8a65b637f032e738185a764da476a723` (0.1.128),
2026-10-26. Quake 43 and Comet 45 now complete through actual menu input in the
separate Sol/Nacht lab. Sixteen compatible enemy records reuse the bounded
owner; those records are not claimed as individual completed live encounters.
Normal story and all four actual saves are preserved.

## Implemented and verified

- Native PlayTargetMagicEffect selects the party/enemy shared effect using the
  first resolved target's side when there are multiple targets or no primary.
  Shared effects play once, with palettes only on eligible targets. Single
  targets retain the primary effect when present. Original priority, mirror,
  optional stagger and palette delay rules remain. Reflect is still guarded.
- Quake has no primary and selects bank4 EFD42/41 for party/enemy targets.
  Flags 515 request its black prelude, priority 0 and shake. Horizontal actor and
  background amplitudes are 4/8 with periods 2/3. Native83d marks eligible targets.
  Existing Main-tail RNG/offset ordering executes; original cleanup clears both
  complete seven-word blocks and target markers. The real route consumes 50
  shake RNG draws, returns at 7848, defeats both Goblins, shows results and
  returns to the field at 7895.
- Comet record 226 uses EFD225 plus nested EFD268. Actual single-target routes
  against a Goblin and Nacht return at 7822/7810. Enemy HP 21 reaches 0; friendly
  damage 1059 KOs Nacht from 1010 HP and completes actual party model/palette
  cleanup. Runtime KO pose is visually inspected. Original Comet single-target
  options remain; multi-target/other-side combinations are native and isolated
  adapter coverage, without invented player menu options.
- Each of the three real routes pays 40 MP once. All 14 distinct saved before/
  fade/effect/palette/shake/return/field states replay fully. No live HP/MP/RNG/
  action/formation/status is injected. The old128 Quake failed state
  8722080766473239129 verifies before rebuilding independently captured prefix
  18137065937358838758 at 7689, Map 1/generation 14, MP111. Tampered captures reject.
  Migration is limited to the eighteen newly admitted retail IDs.
- The 211-spell survey admits 26 player IDs and retains 185 explicit family
  boundaries; actual default menus still expose 111 records. Its earlier six
  live representatives,21 saved checkpoints and15 distinct full replays pass.
- New shared preflight rejects Reflect before allocation. Earlier per-target
  partial Reflect allocation ordering remains unchanged and has an additional
  compatibility check. Existing frozen numeric output is untouched. Older HP
  guard inputs now use invalid negative shared IDs; valid IDs have their owner.

## Validation

All 167 unique Release CTest targets pass, zero failures, 1287.72s with four
workers. Complete Release builds and final native/compatibility contract checks
pass. Existing menus, field gameplay, battle results/return, save migration,
audio and presentation regressions pass.

| New original ARM evidence | Calls | Output compared |
| --- | ---: | --- |
| Shared spell actions |1280|384 casting,384 use,512 effect; full normalized battle images, RNG and ordered callbacks |
| Shared palettes |1944|54 profiles,3132 full controller/texture states,108 resets; target masks and actual shared adapter |
| Shake lifecycle |1056|16 profiles,544 full battle frame images; setup,24 active frames, cleanup,8 inactive frames and cumulative RNG |

All 4,280 original invocations have zero NULL hits. Fixtures/reports and retail
asset dependency inventory regenerate byte-identically. Expected outputs come
only from the pinned original binary. Synthetic inputs, prescribed randomness,
normalized identities and callback seams are explicit. Main-tail placement has
its earlier contract; numeric shake frames do not claim whole BattleMain/GPU
parity. Four isolated asset probes execute both Quake side variants and Comet
on both sides, sample raster output and restore actual owner counts. Runtime
Quake/Comet/party-KO images are visually inspected. Integer nearest-neighbor
scaling remains intact. All 718 earlier frozen artifacts/20 manifests and all
four actual save hashes match the start of this milestone.

## Pins and next scope

Gameplay0.13.0: `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
Presentation0.19.0: `c0cc6681b255aace4c8695688b418df374d21897`.
Menus: `b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Oracle: `3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith: `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Twelve immutable source blobs confirm relevant Android code unchanged from the
gameplay pin; only Mobile documentation differs. Siblings remain clean and
untouched. No newer update is adopted. Original binary/decompile/harness and
exporter hashes are pinned alongside retail record/asset identities.

Fixture SHA-256:

- Actions: `ecb9c627c18575cd9aea1e0598b53d83a2586757eca7632845b0a4b842e2f02f`.
- Palettes: `6c8af9d43e38cba46ab2cddcee43db8c965fbda563ff19ba4f545deebb8f0fb3`.
- Shake lifecycle: `e36fcf842ff5425557f93159db52baf86867664294b3262947223a3939d4fbc0`.

Reflect/Runic/chant refund, other status/category owners, scripts/Fusions,
additional waiting effects, drain/MP/high-cap formulas, field-element expiry
and lethal periodic HP changes remain explicit. Next reasonable batches are
battle ailments/cures or remaining command families. Preserve ordinary Slot 3
and the Slot 4 lab. Local commit only; never push.
