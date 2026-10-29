# Mega Raise — 0.1.144

Mega Raise (retail magic 202, F-Ability command 5, base cost 99 MP) uses
bank 1/script 202. Its exact 178-byte record is pinned from btlsc.bsc,
record [126444,126622), entry 126452. The record has no ordinary EFD entry:
the script explicitly plays shared EFD 4:170, waits, and yields through the
original damage/apply scheduler phases. It then selects KO party members,
enables sure-hit/ignore-defense modifiers, invokes direct magic 9 (Raise)
with power 100, and yields until the existing revival owners finish.
The saved target list drives the original loop that sets each revived
member's HP to integer half maximum HP. Modifiers clear before final yields
and END. This preserves actual script order, rather than replacing it with
a synthetic group-Arise operation. No additional MP is charged for Raise.

The narrow family predicate admits Mega Raise's exact script/formula/flag
shape. New VM services bind only while the actual live frame is bank 1,
mode 4, inside the pinned script 202 record. Earlier scripts retain their
unsupported owners; default callback-free packet behavior stays unchanged.
Only ATTACK sub-operation 3 with the admitted Raise record executes here.
Physical, other spell/script attacks, steals and unknown setters remain
explicit boundaries. HP setter 5 preserves the native critical-HP threshold,
clamps negative HP to zero, and invokes the existing wait-animation owner
only when the critical bit changes. Facing is preserved. This is separate
from the existing actor appearance/flag parameter contracts.

Target save/load follows the original nine buffers, 13-entry capacity,
invalid-index no-op behavior and stale target-tail writes. Malformed counts
above 13 remain guarded. The bank 6/key 101 target-count read uses the actual
resolved list. TARGET 3, FB and FF bind original KO-party, chosen-mode and
self behavior. Direct Raise resolves reflection alternatives and source
attribution before applying hit/status work to the original chosen list.
Damage phase F5 and apply phase F6 retain exact byte writes and yield order.
No general scripted-family, malformed-memory or enemy-cast claim is made.

Independent original ARM evidence covers 2,208 top-level calls: 1,856 target,
save/load, HP setter, modifier, direct Raise and damage/apply packet cases;
128 MP-cost cases; and 224 full casting-phase cases through the original
StartBattleScript(1,owner,4,202) external request. Whole normalized battle
images, RNG use and ordered service arguments compare to the original
binary. Synthetic native start-script cases record the request and return
true without inventing a stack; live input verifies the actual stack and
continuation separately. The original debug _sprintf call is observed as a
debug-only seam. Both fixture/manifest pairs regenerate byte-identically,
with zero NULL hits. Original binary, decompile, private harness, exact
Raise/Mega Raise records and effect archives have SHA-256 pins.

Before implementation, the unchanged 143 library, all 111 headers and
unchanged frozen 143 helper independently capture two original failures.
One source has a living party; the other retains a real Comet KO and uses
one real Dry Ether (424, stock 99→98) to reach 111 MP. Both stop before
payment at the original Mega Raise family guard. The ten original source,
item, before/failure files are archived with source/library provenance.
Whole failure fingerprints verify before successful prefix reconstruction;
altered states reject. No live HP/status/RNG/stock injection supplies a result.

Real continuation pays exactly 99 MP once in each route (111→12). Living
Nacht stays at 1010 HP; KO Nacht recovers through the existing job/model
owner and reaches 505/1010 HP. The full script retires after 20 or 32
instructions respectively. Nacht executes a real physical attack before
victory, results and controllable field return. Every saved file is read and
checksummed; every distinct complete journal replays fully. Only identical
entire checkpoint files are deduplicated. Multi-target/malformed/native
edge cases remain isolated evidence, not a claimed live multi-KO scenario.

Two isolated adapter-only retail EFD 4:170 probes run all 80 frames,
allocate 11 effects each, sample nontransparent pixels, and restore object,
animation and controller counts. Six inspected native-renderer snapshots
cover KO, shared effect, revival, half HP, results and field return. No new
render primitive or original GPU parity is claimed. Initial native probing
exposed an enemy-self target fallback, now handled by the existing random
enemy owner. Early live assertions used an incorrect opcode label and
Attack stack location; corrected tests use original TARGET 0A and the
existing physical child-action owner. No original expected value was edited.

All earlier frozen artifacts and four actual saves retain their hashes.
Slot 3 loads read-only at frame 13360, Map 1/generation 19. The Sol/Nacht
level-30 profile and World Map catalog-only choice remain unchanged.
Gameplay/presentation/menu pins and both sibling repositories stay exact;
newer Oracle field presentation and Memorandom changes remain review-only.
Other F-Abilities, field activation, loadout dependencies, Runic/refunds and
Auto-battle remain bounded. Final verification and hashes are in the
milestone report and manifest.
