# FFOracle native conformance (0.1.19)

The test build imports five unchanged synthetic JSON fixtures from
`../Python/tests/fixtures`. The importer executes no Python game model: it
transports every JSON value, expected result and source SHA-256 into a small
typed binary tree. C++ tests read that tree and execute native FFSeraph code.
The transport and reader are test-only; normal gameplay does not load them.

Run `./build.ps1 -Retail`. On a first configure with Python outside PATH, pass
`-OraclePython 'C:/path/to/python.exe'`. CMake caches that interpreter. A
standalone build without the sibling repository can configure
`-DSERAPH_ORACLE_TESTS=OFF`; this disables conformance testing explicitly.
`SERAPH_ORACLE_FIXTURES` selects a different fixture directory.

## Coverage

All **2,137** records in `bsc_vm_vectors.json` pass in native C++:

| Family | Cases |
| --- | ---: |
| if_cmp | 648 |
| calc | 810 |
| if_flag | 8 |
| flag | 8 |
| if_status | 384 |
| random_action | 211 |
| rand_value | 36 |
| select | 25 |
| flow | 7 |

The other **1,590** imported records are inventoried as **not implemented**,
never counted as passing: jobs/AP 480; battle routines 794, equipment 24 and
loaders 18; commands 154; shops 120. The battle fixture includes the scheduler,
status, death/revival/results and automatic-action families needed later.

The BSC fixtures isolate VM behavior. Their queue callee records action choices
and returns false; their action-end callee is stubbed. FFSeraph reproduces those
explicit test services, including the supplied RNG word. Gameplay has no such
fallbacks. This proves recorded VM control flow, arithmetic, status/flag changes,
actor selection and callee arguments. It does **not** prove full BSC coverage,
ATTACK execution, hook scheduling, damage application or the death lifecycle.
The native VM still stops at those services/instructions.

`reports/oracle-conformance.txt` records per-family outcomes and all five hashes.
`reports/oracle-vector-manifest.json` preserves the import inventory. Original
expected outputs have not been edited, regenerated or replaced with model output.

## Implementation

- `tools/import_oracle_vectors.py`: stdlib JSON import, duplicate-key and
  nonfinite-number rejection, deterministic FOV1 output and manifest.
- `tests/oracle_data.h`: bounded typed-node reader with nesting, truncation,
  duplicate-key and trailing-byte validation.
- `tests/oracle_tests.cpp`: fixture adapter, native execution and comparisons.
- `src/battle_script.cpp`: production VM corrections consumed by the adapter.

FOV1 tags are null/false/true (`n/f/t`), signed64 LE (`i`), double LE (`d`),
UTF-8 string (`s`, u32 LE length), array (`a`, count then nodes), and object
(`o`, count then key/value nodes). Numbers are retained without narrowing until
the appropriate native test adapter interprets them. Each package contains the
source filename, SHA-256 and full unmodified JSON document.

## Corrections established by acceptance cases

ABS(INT_MIN) wraps to INT_MIN. Unknown BSC CALC operators preserve the
destination; unknown comparison modes are false; unknown FLAG modes preserve
the flag. Random ranges are inclusive, reversed ranges return their low bound,
and weighted ACTION_RANDOM uses the original biased cumulative boundary (a
zero-weight first entry can win when the roll is zero). IF_FLAG/IF_STATUS clear
after reading when requested. Character search follows actor slot order and
does not itself filter inactive actors; IF_EXISTS applies the active test.
Party lookup requires an explicit active slot count, not a guessed five.

The original binary hash in upstream fixtures matches FFSeraph's pinned ARM64
library. Existing retail formation150/script1000 checks remain separate,
explicit enemy-only fixtures, not a real party/encounter integration test.
