# Battle HP/MP drains — 0.1.139

Drain 34 and Osmose 37 complete through their original HP/MP drain owner.
The exact retail records, assets, original captures, source pins, binary,
harness and native fixture hashes are archived with this milestone.

## Bounded native owner

Only pure Black-magic drain records with HP/MP modes 1/2, damage mode 1,
supported formula 1/2 and the original drain flag pass the new gate. Other
damage modes, scripts, statuses, shared effects and unowned formulas retain
their boundaries. Existing hit, damage math, target, reflection, effect,
palette, resource, result and field-return owners are reused.

The original CalcMagicDmg runs first. A target's undead flag exchanges donor
and recipient. Negative raw deltas are limited to max(0, donor current HP/MP
plus its delayed CC/D4 delta), preserving signed native arithmetic. Apply
the donor delta before the recipient's opposite delta, including self-target
aliasing. HP uses the original pending HP clamp and result bits 0x19. MP
uses result bits 0x29 and deliberately clamps C8 to +/-999 rather than D0.
Preserve preexisting pending values, zero/positive raw deltas, high-cap HP
behavior and source 630 draw suppression. No invented cleanup or clamp fix.

Retail Drain costs 15 MP and has flags 0x0203: it can reflect and remains
subject to the existing Runic dependency. Osmose costs 1 MP and has flags
0x0002: it does not reflect. Both use effect entry 25 for 50 frames; the
retail variants and target palettes differ. The existing nested effect 279
interpreter and effect resource owners are reused without modification.

## Original captures and real input

Before implementation, the unchanged 138 library, all 110 headers and
the frozen 138 helper were copied. Input-only Drain/Osmose casts to Nacht each stop at
the old family gate with caster MP 111, before payment. Preserve the exact
before/failed bytes and original library/header/helper/driver/command hashes.
Verify complete old failed states before rebuilding successful prefixes;
reject altered states. Each resumed cast pays its original cost exactly once.

Real commands injure Sol through Fire (1010 to 906 HP), then Drain restores
him to 1010 and damages Nacht. Another route casts Haste to spend MP, then
Osmose raises Sol from 95 to 104 MP after its one-MP cost and drains Nacht.
Drain the Goblin's actual two-MP pool to zero through Osmose, then cast again:
the empty pool returns no MP and still costs one. Drain the enemy's available
HP, complete victory/results at 9700 and reach a controllable field at 9716,
Map 1/generation 15. Live tests record payment independently of net MP gain.

Every saved file is read/checksummed and every distinct complete input journal
is fully replayed. Only byte-identical whole files within a session are
deduplicated. No live gameplay-state injection or real player-slot writes.

## Evidence and limits

4,224 independent original ARM calls compare complete normalized images,
RNG and ordered external service requests: 512 each for raw math, HP drain,
MP drain and full target-damage work; 896 cast, 768 use and 512 effect phases.
Inputs cover both actor partitions, undead and ordinary targets, self-targets,
available-resource limits, pending deltas, high-cap HP, draw suppression and
reflection. Zero NULL hits; fixture regeneration is byte-identical.

Retail effect probes produce pixels, execute all 50 frames and restore
resource ownership. Live evidence covers ordinary party/enemy transfers and
empty resources. Undead reversal, self-targeting and reflected Drain phases
have isolated native evidence; no live undead/reflected-Drain encounter is
claimed. No original GPU or full-scene pixel parity is claimed.

The earlier HP preflight test explicitly selects its old family boundary
for the newly owned drain flag. Historical expected states and all frozen
fixtures remain unchanged. Ordinary non-drain MP damage, set-HP/MP modes,
other formulas, Runic/refunds and field-magic activation remain bounded.

See `reports/drain-magic-0.1.139.md` for final counts and
`reports/drain-magic-fixtures.json` for immutable evidence hashes.
