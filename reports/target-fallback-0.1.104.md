# FFSeraph 0.1.104 — original enemy target fallback

Baseline a441b59a39522e7a0685d86f0a898461e97631ca (0.1.103), clean.
Continue the user's order1→4→3→2: random combat first; original main field
menu/status/navigation; battle equipment; Change. Local checkpoint only; no push.

## Committed upstream review

FFOracle advanced to b4c5adf946997bf32a7e90d35c25533a8e75ae31: FFM7 map
chip blocks, verbatim capk data and DrawChara projections for FFSmith. The original
battle/field/fixture paths are unchanged. Untracked GUI file names were observed;
no dirty contents were read. FFSmith advanced to02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc:
map chips/cell flags, draw order, DrawChara and model look/animation loop/index
improvements. These are future field-rendering/model audit opportunities, with no
target fallback correction to adopt. [Exact committed review](upstream-review-0.1.104.json).

Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96, presentation
c0cc6681b255aace4c8695688b418df374d21897 and scoped Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain fixed. No new sibling model
or fixture is imported, and neither repository is modified.

## Exact implemented scope

Original SetAtkTargetBuf81740 mode4, party attacker/flags0 now retains an eligible
selected enemy or rebuilds the original enemy screen-order list when the target
is null, on the wrong side or ineligible. CreateTargetIDList68505 filters presence,
object ownership and side-specific statuses. Actor base coordinates and original
model half-width/half-height produce signed32 packed screen keys with low-byte
8..1 identity order. Native QuickSort orders keys ascending and the routine reverses
the IDs. The first ID becomes the replacement directly, preserving the original
eligibility difference between SetTarget and CreateTargetIDList. No fallback RNG
is introduced. All target/resolved/cover buffer clearing follows the original.

The portable helper returns the native sort-key projection and ordered IDs; it
does not claim a complete GameClass image or its private QuickSort stack scratch.
The actual scene binds original attached model boxes, not raster or presentation
positions. Missing boxes, non-party-attacker random fallback, empty-order random
fallback, other target modes and nonzero target flags remain outside this scoped
adapter. Existing unsupported outputs are not silently completed.

512 immutable original ARM cases run CreateTargetIDList plus native QuickSort and
mode4 SetAtkTargetBuf:1024 original top-level executions, zero NULL hits and no
prescribed game services/RNG. The harness implements libc memcpy as an exact byte
copy, rather than prescribing a returned list or target. Cases vary signed/wrapped
screen keys, equal boxes, statuses, missing objects and selected/null/wrong-side
actors. Exact sorted keys, reversed IDs and whole normalized BC hashes match.
Pointers normalize only to their original slot handles. [All source/fixture hashes](target-fallback-arm.json).
Original expected fixtures and registered inventories remain unchanged.

## Real combat and checkpoints

The unchanged Counter opening and Right/Up walking enter formation4 at8064,
Map1/generation12/cell71,77. Native fallback now advances combat to8523/RNG593,
retaining `BattleScene retained ReflectionDamage requires AddStatus: formation 4 from Map 1`.
Two real enemies are KO/hidden, two remain;26 strips execute520 particle steps and
all retire.38 active-particle and28 flash rasters preserve gameplay state. Totals
are battle-local18EXP/4gil/2AP/zero drops; persistent members/money/bag are unchanged.
The preview shows the original Poisoned! message and4 damage on Diana. Continue
original AddStatus86259 ownership next; do not bypass status application.
Victory/rewards/ordinary field return remain pending, so milestone1 is unfinished.

The pre-change0.1.103 core and isolated driver archived the complete failed8287
tick before production edits. Its exact old failed-tick fingerprint verifies,
then an independent successful-prefix rebuild resumes native fallback once.
[Archive provenance](checkpoint-0.1.103-intake.json). All earlier99/100/101/102
upgrades, active-strip save images/pixels and current-stop replay remain checked.
Tests and snapshots do not read or alter user saves/preferences.

## Validation

Release build and all108 CTest targets pass, zero failures,324.08s. The inspected exact-input Windows preview reproduces8523/AddStatus; the continuous-confirm variant reaches the same packet at8521. Integer-only nearest-neighbor scaling is unchanged.

[Artifact hashes](target-fallback-fixtures.json),
[GitHub Desktop description](commit-0.1.104.txt).
