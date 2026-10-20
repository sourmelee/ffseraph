# FFSeraph0.1.100 — original world-map encounter handoff

Started clean at53db27b812366f02fcf59a891b6b85e07a0d380f (0.1.99).
The user authorized the order1→4→3→2: random encounters, original field main menu
and status first, battle equipment, then Change. This commit is a verified
encounter-handoff checkpoint within the first target. Combat's newly reached
palette service stays explicit; the remaining ordered work is still pending.

## Authority and upstream review

Read-only FFOracle metadata still reports0.30.0 at
34bdd2510de1e3e47a7a1d55604e4e998247dc8b. There are no newer commits than the
previous review. Its later rendering models remain opportunities, not adopted
updates. Gameplay stays0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentation stays0.19.0/c0cc6681b255aace4c8695688b418df374d21897;
the earlier scoped Item menu pin remains0.22.1/b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b.
FFOracle and FFSmith were not modified or imported from their working trees.

Existing frozen map_header.py, vm_vars.py and references.py agree with original
GetReference, LoadEncountData, GetReferenceMapPosition, GetReferencePosition,
LoadChipAttribute, IsLearnJob and SetMagicStatus. The unchanged status.py SHA256
is0ef7de40efb9efb9be9ba787581c7f3c5b79c0e0c76d08c0dd1af085a46e384b.
No original expected output or registered inventory is changed or promoted.

## Original execution and assets

512 new original target18 executions cover table words, ignored operands,
adjacent-row aliases and32-bit index wrapping, with zero prescribed services,
NULL accesses or heap mutations.512 groups separately execute original chip
loading, map-position lookup and packed-coordinate lookup (1,536 executions).
512 original Float applications check return/status and the full actor-image
mutation footprint. Each exporter pins its harness, library and fixture SHA256.
The native projection of all200 unchanged map-info vectors compares the six
area words;182 retail maps supply808 actual encounter areas. This is scoped
evidence, separate from the registered field/native inventory totals.

607 original monster ICP headers retain logical dimensions lost by the existing
PNG conversion. Each original and converted file SHA256 is recorded; production
accepts the compiled logical size only for its exact converted byte key and
storage dimensions. No pixels, original assets or asset fingerprints changed.

## Live route and save compatibility

Ordinary Counter opening and Right/Up walking reproduce the user's exact packet:
common262/block68/payload4469:
`3d0102120000000000000000040a000000000000000000000046`.
The baseline0.1.99 stops at8028/Map1/gen12/cell71,77/RNG395. Its archived checkpoint
and original unchanged runtime artifacts are pinned in checkpoint-0.1.99-intake.json.
The new runtime verifies the complete old failed tick, removes only that final
input repetition, reconstructs the successful prefix, and executes the real
continuation. Ordinary clean/still-unsupported0.1.97–0.1.99 checkpoints retain
exact replay validation. Loading never rewrites old files.

The script selects formation4 and enters battle at8064. Completed prior scene
owners are checked before resetting host cursors. All three actual party members
and four monsters initialize and render through independent native object owners.
Float and raw BSC RNG are connected to their real owners. At8149/Map1/gen12,
field RNG410, the first static-monster attack retains:
`BattleScene retained Native battle action requires static enemy attack palette: formation 4 from Map 1`.
Retry must leave the complete state fingerprint unchanged. No attack flash,
victory, reward, battle result or field return is fabricated.

## Validation

Full Release build and all104 CTest targets pass, zero failures,210.61s.
The final full run includes the corrected gapped-party raster assertion and
original unsupported timed-status guards (Float is now supported). The actual
Windows preview refreshes its art between battles and renders all seven actors.
[Exact pins](random-encounter-handoff-fixtures.json) record sources, fixtures,
metadata and the generated preview/build artifacts.
All prior original expected fixtures and native/field inventory totals remain
unchanged. Integer-only presentation, title/pause/options and user audio/save
files retain their earlier contracts. Further work follows the authorized order.
