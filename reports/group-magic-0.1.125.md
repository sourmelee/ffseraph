# FFSeraph 0.1.125 — Holy and third-tier elemental spells

Started clean at `c4a83c499a7d2bc151f90457a40dff2adddff1b3` (0.1.124).
The requested broader battle batch now completes Holy 23, Firaga 40, Blizzaga 41
and Thundaga 42. These four records need visual bit 0's original black-background
prelude, followed by existing per-target effects. Their shared-group/extra IDs
are zero; actual shared routing remains unimplemented. Enemy variants 272–274
share the new data predicate. Normal story and all four actual slots are retained.

## Verified behavior

- Native effect action 12 sets black RGB, alpha 0->128 and duration 5, before any
  explicit tint override; it holds through the effects, fades out and clears
  transient work on return. Existing background layering and palette owners are
  reused. Blizzaga's bit 2 mirror behavior is retained.
- Five actual input routes resume Holy, cast each elemental individually, and
  cast Firaga against both actual Goblins. Every route reaches black alpha 128,
  pays one exact MP cost, creates the expected per-target effect/palette count,
  damages targets, clears fade/palette work and retires spell/nested controllers.
  Return frames: 23: 7889, 40: 7825, 41: 7887, 42: 7819, 40 all: 7829. 25 new complete checkpoints replay.
- The controlled baseline 0.1.124 Holy stop at frame 7680/Map 1/gen 14 is generated
  with the preserved locally built baseline core. Provenance pins its source
  commit, library, helper/header and input hashes. The old failed partial state
  13246149838186742855 verifies before the independent 5555372871931897626 prefix
  is rebuilt. Altered old state rejects. Only newly owned player/enemy IDs migrate.
- The broader 211-spell survey now has 17 admitted player records and 194 explicit
  boundaries, with 111 actual menu entries. Its prior six live routes and 15 distinct
  state replays remain valid. No player HP/MP/RNG/action/formation is injected.

## Evidence and limits

- 149/149 unique Release CTest targets pass, 0 failures, 1221.29s with four
  workers. Complete Release and final live-test builds succeed. Earlier spell,
  palette, EXP/results, walking, menus, audio and save regressions pass.
- 512 new original ARM profiles: 192 casting, 192 use, 128 effect. Full normalized
  battle images, native RNG and ordered services match, including black setup
  before tint override, both sides, targets, mirror conditions and phase cleanup.
  Zero NULL hits; fixture regeneration is byte-identical.
- Read-only effect/animation inventories pin each root/nested record and archive.
  The isolated adapter probe plays/draws all four graphs and fully restores pools:
  Holy 110 frames/7 controllers, Firaga 40/1, Blizzaga 100/8, Thundaga 30/1. It does not
  claim live input, original ARM numeric or whole GPU/widget parity.
- All 488 previous frozen artifacts and 16 manifests match. Actual Slots 1–4 retain
  their starting hashes. Both sibling repositories remain clean and untouched.
- Rendered active-fade/effect/return states are visually inspected. Integer
  nearest-neighbor scaling remains unchanged. Old plain/physical outputs remain.

Quake's group/shake, Comet's extra effect, status/timed/aura, drain/MP/high-cap,
special formulas, scripts/Fusions, item consumption and active Reflect/Runic/
chant-refund paths retain explicit boundaries. Prescribed RNG, normalized pointer
identities and platform callbacks remain explicit native-fixture seams.

## Pins and next work

Gameplay 0.13.0:`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
Presentation 0.19.0:`c0cc6681b255aace4c8695688b418df374d21897`.
Menu:`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Oracle:`3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith:`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Eight immutable source records show relevant Android code unchanged since the
gameplay pin. Only Mobile documentation differs. No newer update is adopted.
Original binary/decompile/harness/exporter and data hashes are in the new evidence.
New fixture:`df505a6d0a752f7e093bb5611375a15ef7cebad7ced42d0236c84936b0e8dd77`.

Next reasonable batches: status/timed spells with complete effect/removal owners,
or actual group/extra/shake effects for Quake and Comet. Preserve normal Slot 3
and the Slot 4 lab. See `docs/BATTLE_HIGH_TIER_MAGIC.md`, validation/live/survey
JSON, the artifact manifest and commit description. Local commit only; never push.
