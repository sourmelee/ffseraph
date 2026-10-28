# HP-based formulas, Tornado and White Wind — 0.1.140

Started clean at `c3565b074f7e531ef617f4a0ab4b67a961fbae4b` (0.1.139).
No newer upstream update is adopted. Source, binary, decompile, private harness,
asset, record, capture and fixture hashes are frozen in the accompanying reports.

## Scope and original behavior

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

## Independent original captures

The unchanged 139 library, all 110 headers and frozen 139 helper were preserved
before implementation. A standalone driver uses actual Black/Blue menu inputs
to reach both original failures before payment with MP 111. Four original files
are copied byte-for-byte; original library/header/helper/driver/command hashes
verify. Source comparison permits only recorded CRLF/LF normalization. Whole
failed images verify before successful-prefix reconstruction; altered states
reject. Neither live state nor expected native values are injected.

| Spell | Frame | Successful prefix state | Original failed state |
| --- | ---: | ---: | ---: |
| 39 | 7680 | 2037449737154218398 | 10444936861410579723 |
| 173 | 7699 | 4886035741914417446 | 7189748216511996689 |

Both are Map 1/generation 14. The new route pays each cast exactly once.
Existing damage application consumes Tornado markers without a new owner.
Real Potion/Ether each consume one stock, and victory/results and field return
complete. The low-HP White Wind case queues 5 for both actors before applying
either delta, so healing the caster does not double the later target's amount.

## Final verification

All 217 Release CTest targets pass (0 failures, 1765.99s, eight workers).
New fixtures compare 5,248 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 33 saved files are read/checksummed; all 20 distinct
complete files are fully replayed. The 211-spell survey now has 45 admitted
player IDs and 166 family boundaries; actual menus expose 111. Five inspected
renders match fully replayed checkpoint bytes.

Native breakdown: 1,024 raw calculations, 1,024 HP application calls, 1,024 full
target-damage calls, 896 cast, 768 use and 512 effect phases. Compare complete
normalized images, RNG and ordered external service requests. Retail probes
execute entries 54/141/157 for 60/65/65 frames, produce sampled pixels and restore
all resource owners. Five desktop renders are inspected. All 33 saved files
match the earlier successful smoke route exactly; every distinct complete file
is fully replayed, without partial-file/journal shortcuts.

The earlier mutable HP preflight check explicitly selects its retained old
family boundary for newly owned formula 3. All older frozen expectations and
artifacts remain byte-identical. All four real save hashes remain unchanged.
Normal Slot 3 stays runtime 128/frame 13360/Map 1/gen 19/state 3246270881843632667
and loads read-only in the updated desktop build; Slot 4 remains the level 30
Sol/Nacht lab. No save-format change and no push.

## Upstream and next choices

Gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` (0.13.0), presentation
`c0cc6681b255aace4c8695688b418df374d21897` (0.19.0) and menu
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` stay exact. Reviewed Oracle 0.32.0
`f2b061fcabb7b15fe212040406983e415ed1e5f7` has no new relevant battle correction.
Its existing pinned magic module documents the decompiler's lost spread/halving
branch for these formulas; original ARM comparisons establish the new behavior.
Smith's reviewed commit is `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Oracle was already dirty, including its harness; only immutable Git blobs and
the private pinned harness are consumed. Neither sibling is written.

The separately committed Memorandom correction and 22-byte event 0x96
SetScreenFilter/camera/backdrop/screen contracts remain review-only. Pill/song
categories, mixed Full Cure, scripted Mega Raise, other command/loadout work,
Runic/refunds, field-magic activation, general Auto-battle and story boundaries
remain explicit. Enemy/reflected casts and edge cases have isolated native
evidence; no live enemy-cast or original GPU parity claim is made.

Next choices are offensive Blue Magic families, separately pinned field
presentation/story, or Memorandom. The player chooses before implementation.
