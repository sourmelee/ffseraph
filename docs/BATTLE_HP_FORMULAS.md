# HP-based magic formulas — 0.1.140

Tornado 39 and White Wind 173 now complete through original HP-based math,
pending-damage and shared-effect owners. Seven exact retail records are
archived for scope review; only these two newly enter runtime execution.

Formula 3 uses the selected actor's max HP, formula 4 current HP and formula 5
missing HP, multiplied by signed power and divided by 100 with native word
arithmetic. Record source selector 2 chooses the target; other values choose
the caster. Formula 7 uses Rand(max(power,0)) plus the signed offset. Preserve
the original additional spread, no-spread flags, RNG calls, defense bypass,
halving and target scaling. New formulas skip the stat/category revision that
belongs to formulas 1/2. Existing 1/2/6/8 contracts remain untouched.

Remaining-HP mode 3 computes max(1,abs(value)), lowers HP only when that value
is smaller, and queues original flag at 0x632 and HP value at 0x634 and result flags. The
existing ReflectionDamage owner applies the override and clears its markers.
When the desired value is not lower, queue zero new HP delta and preserve
native retained marker words.
Ordinary new-formula damage/healing retains native pending-HP caps, undead
healing reversal and draw flags.

The bounded family permits pure Black/Blue HP records, supported modes and
formulas, owned shared/per-target effects and target palettes. It excludes
drains, mixed statuses/specials, scripts, other categories and unowned shake/
screen effects. Healing/Restorative Pill and Dire Dirge scalar arithmetic
has isolated evidence; their command categories remain bounded. Full Cure
and Mega Raise retain mixed/script dependencies.

Retail Tornado costs 50 MP, uses formula 7 (power 9, offset 1), remaining-HP
mode 3 and flags 0x0231. Its ordinary same-side live targets finish at 1–10 HP.
White Wind costs 45 MP, uses formula 4 at 100% of caster current HP, no-spread/
no-split flags 0x0120 and native all-party ordering. Its party/enemy shared
effects are entries 141/157; Tornado's effect is 54. Existing graphics and
resource owners are reused; no original GPU parity claim.

The unchanged 139 library, all 110 headers and frozen helper were preserved
before input-only Black/Blue casts captured original family failures. Both
failures occur before MP payment. Whole failed states verify before prefix
reconstruction and altered states reject; every continuation pays once.

Real Tornado leaves Nacht at 8 HP, Potion adds 100, and White Wind restores
the party. Another route uses real Blink, self-targeted Tornado (Sol to 5 HP),
and Ether to restore MP. White Wind then queues exactly 5 HP for both members
and heals Sol to 10, proving current HP rather than max HP is used. Items
consume one stock each. Results handoff is 9253 and controllable field return
is 9269, Map 1/generation 15. No live state injection or player-slot writes.

Independent fixtures compare 5,248 original ARM calls: 1,024 raw calculations,
1,024 HP applications, 1,024 full target-damage calls, 896 cast, 768 use and
512 effect phases. Compare whole normalized images, RNG and ordered external
requests, with zero NULL hits and byte-identical regeneration. Synthetic
cases include both partitions, source selectors, no-raise/stale markers,
self-targets, signed edge inputs, caps, healing reversal and shared effects.
Retail probes separately execute effects for 60/65/65 frames, produce pixels
and restore resource ownership. Every distinct saved input journal is fully
replayed; only byte-identical entire files within a session are deduplicated.

All earlier artifacts and four real saves remain exact. Runtime and upstream
pins stay unchanged. Source review, final counts and limits are in
`reports/formula-magic-0.1.140.md`; hashes are in
`reports/formula-magic-fixtures.json`.
