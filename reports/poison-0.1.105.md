# FFSeraph0.1.105 — original poison and venom handling

Started clean at1d7ce204263588a87d077294dee04bb2ee9f5a48 (0.1.104).
The user order remains1→4→3→2: random combat; original main field menu,
real party/status/navigation first; battle equipment; Change. Local commit only,
never push. This checkpoint continues milestone1 toward ordinary victory.

## Committed upstream review

Reviewed FFOracle29a752bedeaeecaeb7db335ff358e43dd1dbd1a5 (0.31.0),
including its genealogy GUI, every battle-background export and original Help/
menu-touch model with749 new vectors. Relevant future corrections: help columns
carry a terminator (extra page at17-line boundaries), Android never renders the
page index, and layout x is signed16. The handoff's Map301 FFSeraph stop is a
historical checkpoint; the current PC Help already continues beyond it. This is
an opportunity for the later menu/Help audit, not a reason to reset the story.
Existing battle/field sources are unchanged; no poison correction is adopted.
[Exact review and blob hashes](upstream-review-0.1.105.json).

Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96, presentation
c0cc6681b255aace4c8695688b418df374d21897 and Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain pinned. FFSmith stays at
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc. No sibling is modified, and no
moving working-tree source or fixture is consumed. The existing frozen test-source
configuration remains build/map-transition-oracle-source.

## Original implemented scope

AddStatus86259 masks0..3 apply Poison/Venom, with Venom replacing Poison and
CalcMyTimer67279 restarting the tick clock. Existing actor flags are preserved;
the outer reflection owns pending-mask cleanup. Wrapped multiplication by5 and
signed division by4 follow the original. Other added status masks retain their
missing-owner boundary before mutation.

CheckChrStatusInterval66303 now runs poison/venom in the existing inert/Float
interval scope. It preserves absent/KO/Stone/off-field skip rules, auto Float,
slot order, speed-factor countdown and original boosted VIT damage arithmetic.
On expiry it writes pending HP (without applying it), sets result0x11, reloads
the timer, rebuilds the resolved list through the original cover mapping and
requests the native damage phase. Script-owned damage application remains
separate. The scheduler returns before its tick counter, ready queues and ATB
advance when this interval queues damage. Existing number display, reflection,
death and counter owners then process it. No RNG or damage result is synthesized.
Other active timed statuses, sleep/paralysis/petrification, battlefield expiry
and periodic HP/MP owners keep their prior preflight boundaries.

512 new original AddStatus cases and256 twelve-frame interval profiles compare
3584 complete normalized BC images/returns, including1320 queued-damage frames.
All original CalcMyTimer, CheckMagicStatusInterval, SetMagicStatus(Float) and
MATH callees run natively:zero prescribed services/RNG and zero NULL hits. Cases
cover Poison/Venom replacement, signed32 wrap, boosted SPD/VIT, slots, skip rules,
cover remapping, script ownership and repeated expiry. The native fixture is
immutable and independent of the portable implementation. [Exact pins](poison-arm.json).

A source-derived scheduler check proves expiry leaves HP unchanged and returns
before ATB; unknown additions/ailments remain frozen. The old missing-ailment
regression now uses unimplemented petrification instead of implemented Poison,
retaining its original stage/retry/RNG assertions. No previous original expected
fixture or registered conformance inventory changes; no whole status family is
promoted.

## Live combat and saves

The unchanged Counter opening and Right/Up walking enter formation4 at8064.
Diana's queued Poison at8523 now applies:the archived tick already contained
HP27 after four damage; prefix reconstruction restores HP31 and the continuation
applies four damage and Poison exactly once. Native countdown/damage then joins
the existing combat pipeline. The actual route defeats and removes all four
enemies and reaches9051/Map1/generation12/cell71,77/RNG930:
`BattleScene retained CheckBattleEnd retained before EndBattleMenu victory/defeat ownership: formation 4 from Map 1`.
Victory results, reward application and ordinary field return remain pending.
Do not claim completed random combat or bypass the native victory owners.

The unchanged0.1.104 core/driver archived the full partial-damage8523 stop before
production edits. [Archive hashes](checkpoint-0.1.104-intake.json). Its complete
failed tick verifies before rebuilding the successful prefix. All earlier99..103
upgrades still verify. Active-particle and queued-poison checkpoints preserve raw
battle state; current victory-boundary replay and frozen retry remain checked.
No tests or snapshots touch user saves/audio preferences.

## Validation

Release build and all109 CTest targets pass, zero failures,285.70s. The retained-
status test was rebuilt before this suite reached it after switching its obsolete
unimplemented-Poison case to still-unimplemented petrification. Its original
stage/retry/RNG assertions pass, as do all prior fixed original fixtures.

The real encounter verifies49 flash rasters,76 active-strip rasters,52 created/
released strips and1040 particle steps. Four real KOs leave enemy count0 and
battle-local36EXP/8gil/4AP/zero drops, with persistent owners unchanged. One poison
tick queues at8863 and renders damage2 at8871; Diana ends HP25/Poison, Sol53 and
Glaive61 remain alive. The exact-input Windows preview reproduces9051/CheckBattleEnd;
both images were inspected. Integer-only nearest-neighbor scaling is unchanged.

[Artifact hashes](poison-fixtures.json),
[GitHub Desktop description](commit-0.1.105.txt).
