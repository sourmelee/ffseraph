# Full Cure — 0.1.143

Full Cure (retail spell 201, F-Ability command 5) combines three original
operations: special 1 initializes pending HP to 9999, formula 3 uses 100% of
the target's maximum HP, and status mode 2 queues curable mask 0x5f7f. The
original ordering, limits, flags, RNG and source attribution are preserved.
It excludes KO and does not revive. Existing ailment, shape, Stone and timed
status owners perform resolution. It preserves Aura and Reflect; it is not
a blanket status reset. The retail 0x100 flag prevents group splitting and
does not enable reflection. Native group slot ordering, shared EFD 4:167,
target palette 1 and the original screen sequence reuse existing owners.

A separate bounded family admits the exact healing/formula/special/cure
combination. The earlier support-family predicate and its Full Cure rejection
contract stay unchanged. The native signed-minimum pending-HP case retains
the original MATH_ABS word behavior only for Full Cure. All earlier damage
clamp contracts remain unchanged; no scalar damage formula is changed.
Scripts, other special combinations, Runic/refunds, field activation and
Auto-battle remain explicit boundaries. Mega Raise's script is not admitted.

Base MP cost is 150. The level-30 Sol/Nacht profile's usual maximum is 111,
so this milestone prepares a separate complete input journal from the frozen
debug-party-prepared-122.ffs source. Real Equipment selects existing retail
debug accessory 639 from its owned stock (90→89). Real field Items consumes
Elixir 425 (99→98), reaching 649 MP. Original walking enters formation 1.
This uses an existing retail debug record only in isolated test checkpoints;
the four player slots and level-30 profile definition remain unchanged.

Before implementation, the unchanged 142 library, all 111 source headers and
unchanged frozen 142 helper independently capture the Full Cure stop. Six
original 142 preparation/encounter/failure files and their source provenance
are archived. Full failure fingerprints verify before rebuilding successful
prefixes; altered states reject. Each resumed Full Cure pays its native cost
once. No live HP/status/RNG/stock injection supplies the tested outcomes.

Original ARM evidence covers 1,424 calls: 256 scalar, 256 HP, 512 combined
target writes, 128 cost cases and 272 cast/use/effect phases. Complete
normalized battle images, RNG and ordered external services compare to the
original binary. Enemy/self/undead/overflow, reduced cost, insufficient MP,
mixed-status and model-order cases are isolated evidence. Each fixture and
manifest pair regenerates exactly with zero NULL hits. Two retail effect
probes execute all 100 frames, sample pixels and restore resource ownership.
Native numeric/asset evidence is separate from original GPU parity.

Actual input routes resume the original stop, use Tornado to injure Nacht,
and apply ailments through real spell menus. One route combines Silence/Mini
with Aura/Reflect, then verifies full HP, cure and preserved buffs. Another
uses Break to apply Stone, then verifies healing and Stone removal. Both
finish victory, results and controllable field return. Every saved file is
read/checksummed; each distinct complete input journal replays fully. Only
byte-identical entire files across the two scenarios are deduplicated.

An initial live-test recipe selected spell 10, a cure, while intending to
apply Stone; it was corrected to the retail Break record 35. No production
behavior or expected output was changed for that test recipe. A native HP
edge mismatch exposed signed-minimum clamping; the final bounded owner
matches the original and preserves all earlier expected outputs.

All previous frozen artifacts and four actual saves retain their hashes.
Gameplay/presentation/menu pins and both sibling repositories are unchanged.
No newer upstream update is adopted. Final counts, source review, hashes,
renders and preservation evidence are in the milestone report and manifest.
