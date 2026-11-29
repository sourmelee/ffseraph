# Test groups and battle capability observation

## Test organization

The default Release configuration still exposes **327 tests with the same
commands**. The new labels select 184 tests without direct retail asset
arguments and 143 retail tests. Replay and frontend labels apply to 93 and 12
tests respectively and can overlap the first two groups. Five selected
contract tests passed through the new label filter. A separate configuration
with both retail roots missing and the Oracle imports disabled exposed 165
non-retail tests and marked all 112 registered retail tests disabled.

## Battle census

The 0.1.266 Release core at `95c3469c590f77f504f4f537ba05a53d5ec5a8ee`
ran **4,580 contexts** across 512 magic records, 50 commands and 840
distinct scripts. The existing shared-action probe uses the older frozen
FFOracle decoder at `f2b061fcabb7b15fe212040406983e415ed1e5f7`.
Before and after checks matched the repository state, adjacent checkout
states, native library hash and **74 local save files**.

- **210/211 learned records cleared the isolated preflight**. Moogle Dance
  (195, script 186) remains at the family guard. No admission predicate
  changed. A preflight can end at payment, RNG, a child action or a scene
  service before the retail action has completed.
- **349 script contexts across 134 distinct scripts** reached an unsupported
  boundary. A further 1,487 contexts stopped at the probe's scene boundary,
  and 122 yielded for scheduler continuation. The 25 original null
  preconditions are recorded separately.
- Opcode 246 (apply phase) appears in 77 stopped contexts across 25 records.
  The VM already has the callback for it. The isolated probe lacks the full
  live apply-phase owner. Likewise, missing callbacks inflate counts for
  ATTACK and bottom-message waits. These boundaries need live follow-through
  before deciding which engine owners to implement.

The generated JSON and Markdown are in
`build/census-266-shared/report`. To repeat against the current Release
library from the repository root, use a new pair of output directories.

```powershell
python tools/battle_capability_census.py --observe-current `
    --expected-seraph-head (git rev-parse HEAD) `
    --output build/census-new/report --work build/census-new/probes
```

## Priorities

1. **Absolute-coordinate field effects.** The observed route waits on 6/53
   at Map 209. The retail effect has a 90-tick controller, three animation
   layers using the same source, and a rectangle layer. Use the FFOracle
   lifecycle and draw model to verify the mixed-layer owner, starting from
   the exact [automatic stop](bubbly-water-return-265.md). The exit test is a
   rendered map entry and stable player control on both asset sets.
2. **Live BSC damage and apply phases in the census.** Pair a representative
   bank-0 AI script and a bank-1 scripted attack with real battle owners.
   Follow through to payment, application, scheduler resume and cleanup.
   The 77 apply-phase stops are the strongest reason to improve the
   measurement before widening support.
3. **Scripted magic damage payloads.** The shared-action run records 22
   explicit payload-owner stops across 11 bank-1 scripts. Select a pair with
   confirmed original semantics and test the common parent action,
   including target, RNG, resource and damage results. Use Moogle Dance
   as a separate preflight specimen if the chosen owner reaches it.
