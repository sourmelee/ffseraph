# Full Cure — 0.1.143

Started clean at `cc3c962d22382ee52932c95945483101ec30a78a` (0.1.142).
No newer upstream update is adopted. Original binary, decompile, private
harness, retail records/assets, source captures, native fixtures and rendered
checkpoints are hash-pinned in the accompanying metadata and manifest.

## Behavior and boundaries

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

## Verification

All 228 Release CTest targets pass (2466.34s, eight workers), including
the full old replay suite and the new native/effect/live checks. All 54 saved
files are read/checksummed; all 26 distinct complete files fully replay.
Native evidence compares 1,424 calls, zero NULL hits, with byte-identical fixture
and manifest regeneration. Two complete retail effect probes and six inspected
renders pass. The 211-spell survey has 61 admitted IDs and 150 explicit family
boundaries, with 111 actual menu entries.

Native breakdown: 256 scalar, 256 HP, 512 complete combined target writes,
128 MP-cost cases and 272 cast/use/effect calls. Every expected value executes
the original ARM binary. The initial native mismatch exposed MATH_ABS's
signed-minimum word behavior; the final Full Cure-only edge owner matches
without changing earlier clamps or expected outputs. Initial/final logs remain.
The initial Stone recipe used the wrong retail cure record; final inputs use
Break 35. This was a test-recipe correction, with no production workaround.

Nacht heals 3→1010 in both final scenarios. The mixed 0x18 Silence/Mini mask
clears while Aura/Reflect survive; Stone 0x40 clears in the second scenario.
The four Full Cure casts each pay exactly 150 MP. Shared EFD 4:167 executes
100 frames with 13 allocated effects and restores original resource counts.
Both actual routes finish results and controllable field return, at frames
9964 and 9413 respectively. All final checkpoint bytes match successful smoke
inputs. Six inspected desktop snapshots match complete fully replayed files.

## Independent source and preservation

Original 142 source/library/helper/driver hashes verify. All 111 headers and
the unchanged frozen helper match baseline Git after only recorded CRLF/LF
normalization. Six complete original files include preparation, encounter and
the failed/pre-failure pair at frame 8186, Map 1/generation 14, MP 649. The
failed fingerprint verifies before successful-prefix reconstruction; altered
state rejects. No live HP/status/RNG/stock injection supplies these results.

The separate lab uses owned retail debug accessory 639 (90→89) and real field
Elixir 425 (99→98), reaching 649 MP without changing the level 30 profile.
No actual save slot is written. Slot 3 still loads read-only at frame 13360,
Map 1/generation 19. Slot 4 remains level 30 Sol/Nacht, World Map catalog-only.
All 2,132 earlier artifacts and 34 manifests retain exact working/raw Git
bytes. All four actual saves retain their initial hashes. The local commit
contains this milestone only; no save-format change, new resource primitive,
sibling write or push occurs.

Gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` (0.13.0), presentation
`c0cc6681b255aace4c8695688b418df374d21897` (0.19.0) and menu
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` remain exact. Oracle 0.32.0
`f2b061fcabb7b15fe212040406983e415ed1e5f7` and Smith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` remain unchanged. Oracle remains
dirty, including its harness; only immutable Git blobs and the copied pinned
native harness are consumed. Newer field presentation and Memorandom remain
review-only. Other special/scripts, field activation, command/loadout,
Runic/refunds and Auto-battle boundaries remain explicit. No live enemy
F-Ability-cast or original GPU parity claim.

Next choices: scripted F-Abilities starting with Mega Raise, separately
pinned field presentation/story, or Memorandom. The user chooses first.
