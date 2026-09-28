# Action-vector intake — 2026-09-28

Baseline: clean FFSeraph dbf43ec; clean FFOracle 5f5af6f (0.11.0).
No existing changes were discarded and no commits were made. FFOracle was read
and tested with Python bytecode writes disabled; no upstream files were edited.

Added action_oracle_vectors to the importer, CMake dependencies and native fixture
inventory. The generic FOV1 transport preserves the full document and source hash;
all150 records are pending. No combat implementation or expectation changes.
The importer now reports the fixture count dynamically.

Validation:

- `./build.ps1 -Retail`: Release build and8/8 CTest targets pass; retail totals
  remain327 core,280 field,54 walking and792 collision checks, zero failures.
  Raw output: `action-intake-build.txt`.
- Native conformance: **2,137 passed,0 failed,1,740 pending**.
  `oracle-conformance.txt` and `oracle-vector-manifest.json` refreshed from build.
- Independently decoded all six FOV1 packages: full documents (including expected
  outputs), filenames and SHA-256 values equal the source JSON packages exactly.
- FFOracle: `python -B -m unittest discover -s tests -v`, with the existing
  `FFSeraph/build/arm-oracle-deps` on PYTHONPATH: **174 tests, OK, no skips**.
  Raw output: `fforacle-0.11.0-tests.txt`.
- Release diff confirms the action fixture is unchanged from dd0ae2f. SHA-256:
  `8734c87db143359d8370a119efe51d43ea03dd6c5e9029ffd7a2aecc4113536c`.
  No vector re-export was needed or performed.
- Reviewed the release NULL guard: records low-address data accesses; the action
  oracle distinguishes known presentation reads from faults, requires model refusal
  on detected faults, and excludes fault cases from exported vectors.

After intake, FFOracle's roadmap/unresolved questions still list effect7/72 as
the next Opus research target; effects.md remains viewer-level. No delivered
contract was found in local files or the available chat inventory. Research was
not duplicated. Next implementation task selected: persistent field actors and
appearance transitions, as scoped in HANDOFF.md; implementation not started here.
Opening remains frame659/event3/block3/payload922/opcode0x25, with no effect
acknowledgement or invented duration/completion behavior.

The earlier stabilization report is retained as a historical five-fixture record.
