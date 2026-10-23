# Automatic evidence and subsystem batches (0.1.110)

Baseline: clean0.1.109 commit e6e939828e82ee4f073baf92407c39298b8ebc0c.
The user approved bounded automatic capture and selected battle equipment,
Change and spell selection as the next broader gameplay batch. Scope and exit
evidence are in [the batch plan](../docs/DEVELOPMENT_BATCHES.md).

## Behavior

Interactive Opening Preview keeps3 recent checkpoints (every900 gameplay ticks)
and5 recent stop bundles under build/Release/reports/automatic-stops, separate
from manual saves. Stop metadata records location, identities and attempted
input. A completed-prefix checkpoint is independent of a retained partial failed
state. Display/host errors and pending services retain only valid preceding
replay evidence. Existing unsupported errors are preserved exactly.

Immutable capture jobs go to one writer thread. Fixed slots,64KiB diagnostics,
bounded queued jobs, ownership/lock checks, atomic files and commit-last metadata
bound history and keep incomplete writes identifiable. Known temporary cleanup
stays inside the owned directory. Another writer, unmarked nonempty folders,
symbolic/non-file targets and asset-directory capture are refused. Failures are
diagnostic output and do not change gameplay. The traditional last-stop report
remains available; its battle-script trace now keeps the latest256 entries.
See [the full capture contract](../docs/AUTOMATIC_CAPTURE.md).

## Preserved user reports

The two original PNGs and a separate existing equipment log are preserved
byte-for-byte in [the archive](user-stops-0.1.109/index.json). Screenshot routes
are reported-only because their input journals are unavailable. Castle entry
needs the shared event/actor/root query selector family; White Magic reaches the
shared spell/category guard. Neither is fixed by this evidence milestone.

## Verification

- Release build and115/115 CTest targets pass, zero failures,536.22s.
- Final rebuilt capture test passes again after warning-output and failed-save
  snapshot refinements; the final Windows executable renders both replay views.
- Genuine0.1.109 active-menu checkpoint restores identical fingerprint
  7005749493773926999 at9154/Map1/gen13, layout10.
- Rolling3/stop5 retention, restart sequence, repeated-stop deduplication,
  strict diagnostic limit, writer exclusion, unmarked-folder refusal and
  asset-directory refusal pass without changing gameplay state.
- Actual failed Right input after the archived108/9147 field state extends an
  RLE run; capture trims the before journal correctly. Before+attempt reproduces
  the exact Poison boundary and partial fingerprint. Failed-state replay and
  frozen unsupported retry preserve state/RNG. Custom seed42 restores exactly.
- The Windows capture path uses a neutral failed tick at9147/Map1/gen13:
  before state3717699080344846890; failed state14337237468567845894;
  asset identity12678790212838797241; layout10; seed1397051969. Both generated
  checkpoints replay through the final frontend. The existing error remains
  `Live walking poison damage is not integrated`. Both PNGs visually inspected.
- All16 previous109 and19 previous108 artifact hashes verify unchanged.

The capture contract is a PC service; no original gameplay handlers or ARM
fixtures were replaced. Assets, exact gameplay/presentation/Item pins and the
frozen conformance source remain unchanged. FFOracle and FFSmith were inspected
at clean committed heads with no new updates; neither was modified.

The full suite preceded only the final warning-to-stderr and failed-save
snapshot-state refinements. The affected capture contract and both final
Windows replay paths were rerun after those changes.

[Pinned evidence](automatic-capture-fixtures.json),
[upstream review](upstream-review-0.1.110.json),
[GitHub Desktop description](commit-0.1.110.txt).
