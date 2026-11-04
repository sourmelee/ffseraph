# Generic BSC targeting and saved lists — 0.1.151

This is a capability milestone. No spell-family admission predicate changes.

The live BSC adapter now binds one generic target owner for every script frame.
It consumes FFOracle's original `action.bsc_set_target`, `auto.set_atk_target_buf`
and `physical.set_target/set_random_target` semantics at immutable commit
`f2b061fcabb7b15fe212040406983e415ed1e5f7`. The later upstream battle models are
checked for equivalence; unrelated working-tree changes are not imported.

## Owned behavior

- Modes 0–12: chosen/random/all/dead targets, everyone, own-side exclusion.
- FA last attacker, FB selected actor's current pass, FC/FF self, FD previous
  BSC target, FE copied action list. Selected actor and script owner stay distinct.
- Original eligibility, row weights, equipment preference and decoy priority,
  with exact shared RNG consumption. Mode10's random target is on the monster side.
- Party mode8 examines all five slots even when the active partition is smaller.
- A party caster's missing enemy pick uses the actual native cursor order;
  an empty cursor list falls back to random enemy selection. A named callback
  binds this to the live model boxes rather than inventing slot order.
- Nine saved lists retain thirteen target slots, null entries and stale tails
  when loading a shorter list. Invalid list indices preserve the original no-op.
  Memory-corrupting counts remain bounded explicitly.

TARGET's generic owner does not implement default targeting inside ACTION.
ATTACK, nested command, actor parameter, message and presentation gaps remain
explicit. Known original null dereferences are bounded, not fabricated targets.

`BattleScriptVisualServices::genericTargets` enables the new contract in live
play and the new census. The default remains the archived adapter, so old
isolated fixtures and failure reproduction retain their original scope.
Existing Mega Raise, scripted strikes and Jump service predicates stay intact.
The target-save/load implementations move from revival into the shared owner
without changing their established byte operations.

## Evidence

`prepare_bsc_target_contract.py` extracts immutable Git objects into a separate
build folder. The test fixture contains 1,008 synthetic model differential cases
covering all selector modes, invalid selection, both passes, dead/Stone/off-field
targets, empty groups, equipment preference, decoy, RNG and cursor fallback.
Sixteen original portable target vectors also replay on their pinned Python
models. These are not 1,024 newly executed original ARM calls: new ARM calls = 0.

The native test also executes TARGET → SAVE → self TARGET → LOAD → END through
the actual BSC VM and verifies the restored list and frame retirement. Existing
full live/render/replay suites supply the canonical Mega Raise, Boost Jump,
ordinary Jump, spell, menu and field-return regression specimens with the new
owner active. Precise Shot and Burning Slash remain guarded composition specimens.

The entire 512-magic / 50-command / 840-script census is rerun twice. Output
matches byte-for-byte. All earlier TARGET-mode integration guards are replaced;
24 synthetic cases now expose the original missing-attacker/null precondition.
The remaining target-class implementation boundaries belong to default ACTION selection.
Later scene services are not counted as completed actions.

## Reproduction

Use the configured build Python and Windows compiler. Retain historical census
reports, and always write new census output into a separate directory:

```powershell
python tools/prepare_bsc_target_contract.py build/bsc-target-contract-repeat
cmake --build build --config Release --parallel 8
ctest --test-dir build -C Release -j 8 --output-on-failure
python tools/battle_capability_census.py --implementation --expected-seraph-head <reviewed-HEAD> --output build/bsc-target-census-151 --work build/bsc-target-census-work-151
python tools/battle_capability_census.py --implementation --expected-seraph-head <reviewed-HEAD> --no-build --output build/bsc-target-census-repeat-151 --work build/bsc-target-census-work-151
python tools/verify_bsc_target_milestone.py
```

For historical review-tool hashes, use the committed source blobs at audit
commit `7b3b382969978880ea30f5435aba0a69d947686f`; current tooling may evolve.
Original report data and expected fixtures remain unchanged.

After this battle batch the live route returns to Castle Lux. Ordinary walking
reaches the automatic NPC movement boundary at13440/map600/generation20,
player tile23,56. This is a separate field integration seam, not an excuse to
queue another spell or battle batch.
