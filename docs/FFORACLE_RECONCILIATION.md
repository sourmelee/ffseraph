# FFOracle reconciliation — 2026-09-26

This is the current integration ledger. Earlier subsystem documents retain
historical evidence; their old research tasks are superseded by this ledger.
Decoded upstream does not mean implemented in FFSeraph.

## Inspected working trees

- FFSeraph: `a459b10` (2026-09-21), version 0.1.18, clean tracked files at intake.
  The existing untracked `docs/PROJECT_RELATIONSHIPS.md` was supplied upstream
  and is preserved.
- FFOracle (`../Python`): `d3d006a` (2026-09-22), version 0.10.0, with existing
  uncommitted changes. Contrary to the pasted brief, its human-facing identity
  already says FFOracle. The reviewed job-model changes are docstrings, not
  behavioral changes. No upstream files, expectations, paths or APIs are changed
  by this integration.
- FFSmith (`../Engine`): `8cdd3da` (2026-09-22), with existing documentation edits.
  Its field VM is an implementation reference, not the behavioral authority.

Final refresh during this run: FFOracle advanced to `d0f752d` (2026-09-26,
"Major update, project rename: FFOracle") and its working tree is now clean.
The commit records the identity/documentation changes present at intake;
reviewed model diffs are docstrings. All five fixture SHA-256 values remain
unchanged. FFSeraph/FFSmith HEADs are unchanged. No upstream edits were made here.

## Evidence and implementation status

| Area | Historically unresolved in FFSeraph | Now recovered in FFOracle | Native status / next action |
| --- | --- | --- | --- |
| BSC | Additional instructions, hooks, values, scheduling | `battle_scripts.md`, `ffd/bsc`, 2,137 ARM-derived VM vectors | All 2,137 fixture contracts pass natively; full VM/services/hooks integration remains pending |
| Arithmetic | ABS(INT_MIN), unknown CALC/compare/flag modes | ABS wraps; CALC >8 rewrites destination unchanged; unknown compare false; flag modes >2 preserve value | Corrected in native VM; unchanged upstream expectations pass |
| Actor/member derivation | Final equipment stats, eighth passive field, current-job level, mastery | `battle_resolution.md` §4 and `job_progression.md`; `ffd/battle/derive.py`, `ffd/jobs/progression.py` | Partial probes remain bounded fixtures; consume verified models rather than re-decoding |
| Commands / learned state | Command ranks, castability and full menu state | `ffd/battle/commands.py`, command vectors | Slots/knowledge/passives partly native; full command system pending |
| ATB / status timing | Original scheduler and timer consumers | `ffd/battle/scheduler.py`, `status.py`, battle vectors | Only isolated end-fade driver native; do not use FFSmith's approximate ATB |
| Death / revival / results | Complete action-end and cleanup integration | `death.py`, `auto.py`, resolution §8.6–8.8 | Isolated writeback preserved; full lifecycle pending. HP <=0 alone is not death |
| Physical / magic / ATTACK | Original action-resolution formulas and operands | `physical.py`, `magic.py`, `script_attack.py` | Not integrated; preserve pending/commit/apply order and target-list state |
| Shops | Shop rules and inventory interactions | `ffd/shops`, 120 ARM-derived vectors | Deferred implementation; no new reverse engineering needed |
| Opening field route | Live party and encounter provenance | Existing event specs / FFSmith cover many commands, not a verified full opening replay | Native bank/reference subset, appearance/triggers, calls, timers and dispatch; actual event0 completes, event1 stops at palette resource initialization. 0.1.20 implements palette controllers/targets/waits against explicit snapshots; see FIELD_PALETTE.md |
| Full actions | ChrAction / EneAction, Cover, Escape, some Counter / Reflect orchestration | Still incomplete upstream; see unresolved questions and resolution §13 | Explicit unsupported boundaries; ask precise questions when reached |
| Presentation | Sprite axes / formation placement | Existing FFSeraph ARM-backed evidence remains useful | Preserve native preview, animation and 640x384 canvas |

## Reconciliation cautions

- Use `ffd/jobs/progression.py` as the normative job model. The older
  `ffd/jobs/derive.py` is a historical simplified model and still omits later
  recovered details.
- `ffd/bsc/vm.py`'s introductory comment says the scheduler lowers to the
  minimum priority. The updated BSC spec and scheduler model describe the
  highest live sequence instead. Use the updated verified scheduler contract;
  do not copy the stale introductory sentence.
- Some overview text in `events.md` still calls event IDs/counts unsigned and
  the battle VM unresolved. Preserve FFSeraph's signed-word ARM evidence and
  prefer the newer battle specification. These are documentation differences,
  not grounds to alter ARM-derived expectations.
- `docs/development/conformance_vectors.md` is referenced upstream but absent
  in this checkout. Use the actual fixture schemas, exporters and replay code.
- FFSmith's field `rdW` is unsigned and its short-read helpers return zero.
  Native field integration must retain FFSeraph's signed, bounded reads and
  explicit failures. Its recursive execution/continuation techniques can still
  inform a small field module without importing `Host`.
- FFSmith's eight-page headroom and fallback-to-page-zero are not original
  semantics. ARM-backed bank sizes and original initialization establish six
  pages. Native out-of-bounds state stops explicitly.
- The field palette wrapper's decompiled signature loses byte11's argument and
  mislabels byte9's mask as Boolean. ARM preserves mask7; the extra Boolean is
  ignored by this wrapper. See FIELD_RUNTIME.md and the field binary audit.

## Vector inventory at intake

All five files are unchanged committed synthetic fixtures. Full SHA-256 values
and family counts are in `reports/oracle-vector-manifest.json`; current native
coverage and the isolated-service caveats are in CONFORMANCE.md.

| Fixture | Records |
| --- | ---: |
| bsc_vm_vectors.json | 2,137 |
| job_oracle_vectors.json | 480 |
| battle_oracle_vectors.json | 794 routine +24 equipment +18 loader |
| command_oracle_vectors.json | 154 |
| shop_oracle_vectors.json | 120 |

The original ARM binary hash in the fixtures matches FFSeraph's existing binary
audit: `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Passing a fixture verifies only its recorded inputs, outputs and stubbed-call
contract. It does not establish complete action orchestration or a retail run.

## Current order

1. Conformance transport and all BSC fixture contracts are established. Other
   1,590 fixture records remain explicitly unimplemented.
2. Continue genuine scenario / field state from map0/event1/block0: native field
   texture ownership supplying the implemented palette service, fade lifecycle, narration and
   common-event scheduling. No real party/encounter proof yet.
3. Derive complete battle actors from proven party state, integrate BSC and the
   decoded battle kernel, then reconnect presentation and field continuation.

Battle command/target UI belongs with the first supported action path. Field
rendering, movement, collision and camera belong with the opening field loop;
reuse verified FFSmith techniques. Dialogue/fades must be implemented when the
route requires them. Broader menus, shops and saves follow that integration.
