# Integrated initial snapshot (0.1.12)

Current0.1.19 reconciliation: the CLI below still runs its bounded assumptions;
it is not the initial game state. FFOracle now provides substantially complete
job/member/battle derivation, so old numeric research blockers below are native
implementation gaps. Field execution currently reaches map0/event1/block0,
before any proven party mutation or encounter. Establish that provenance, then
replace the probe with the verified progression/derivation models and native
conformance cases. See [FFORACLE_RECONCILIATION.md](FFORACLE_RECONCILIATION.md).
Historical results and next-step notes follow.

Run from FFSeraph:

```powershell
.\build.ps1 -Retail
.\build\Release\ffseraph.exe '..\Android\proper_obb' --inspect-initial-state
```

This probe connects original character records, job definitions, slot allocation,
learned sets, linked spell resolution, passive collection/effects, numeric passive
bonuses and direct equipment attributes. It explicitly assumes zero mastery,
zero permanent boosts, base job capacity, and empty shared learned state.
It does not establish the actual prologue party or reproduce all ReadStartData
side effects. No Actor objects, saves or game state are created.

The API accepts shared ability/magic masks explicitly; the CLI supplies empty
masks as a named test condition. Slot insertion follows record order before
learned innate upgrades, reflecting ReadStartData's sequence. Rejected positive
slot IDs are retained as diagnostics rather than silently discarded.

Partial numeric output follows base calculation -> passive stat bonuses ->
direct item attribute additions. Passive flag +0x12c bit 3 requires global
stat replacement values; the eighth stat mask bit remains unrecovered. Either
condition keeps the selected passive state but returns a named numeric boundary.
Other equipment properties, accumulated modifiers and final caps are not applied,
so even numeric successes are explicitly PARTIAL.

Retail observations under these assumptions:

- Character 0 selects {1,5}; partial stats {71,21,12,12,11,5,5}.
- Character 1 allocates {49,-1,67,0}; continuation markers never become passives.
- Character 9 has zero configurable capacity, rejects initial inserts {61,62},
  but receives both abilities from the innate job list.
- Character 13 selects {1,64,102}; passive 102 targets the eighth numeric field.
  The probe reports NUMERIC BLOCKED rather than dropping that bit.
- All 21 records complete passive assembly; 20 produce partial numeric output,
  one reaches that boundary. CLI exits 2 when any character is unsupported.

Saved output: reports/initial-state.txt. Validation: 5 new synthetic and 5 retail
checks, including all 21 records; 221 total checks pass. This remains source-based
reconstruction tested with original data, not original-runtime equivalence proof.

Next trace the eighth field and remaining SetMemberEquipStatus stages, including
accumulated modifier application and final caps. In parallel research terms,
actual prologue roster and progression state are still needed before a battle
can use these characters. Existing enemy-only battle fixture remains unchanged.
