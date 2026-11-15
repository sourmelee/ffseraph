# Scenario 2 held-input query in 0.1.244

Starting commit `f02d95672082e268f54b614188b35f2f36d14bd0`.
The scenario 2 Map 1 native checkpoint has SHA-256
`2805d5e31a1057e86b14e55282267e57d618ae8b8559597698e651c8e1e6ea86`.
The first movement attempt produces the same stop on Android and
Mobile at frame 387398, common event 267 block 226, offset 10219,
fingerprint `7298741138404150025` and 70886 RNG draws.

The encounter script reads field reference target 11, type 4,
index 0. This is the original `GetReferenceEtc` held-key query.
It now reads the live input owner and uses the same physical-to-script
bit mapping as the existing key-push path, with a copy of the input
word so the query leaves it intact. The older failed input remains
verifiable under the replay compatibility gate.

FFOracle's `ffd/field/references.py` names the original key tables.
The local ARM check matches the original read-only query for 37
profiles covering individual input bits, combinations, and empty
input. The original executable SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

## Live route

The copied scenario 2 save now walks from (78, 27) to Braska's
world-map entrance at (85, 32). Both assets enter Map 300 and return
control at (16, 28), frame 387501, with fingerprint
`18360583271141026377` and 70914 RNG draws. Both render and cold-load
the byte-identical Braska checkpoint, SHA-256
`c00d632f08855ea373371d176f21792537e4e5034a577736ae065eef0f767014`.
The Android branch also enters the Cave to Deist B1F and walks
through real encounters to B2F, Map 401 (20, 4), frame 388773.
It renders and cold-loads the B2F copy. Two Braska interiors,
Maps 303 and 304, also return control and cold-load.

Three focused native tests passed covering field references, input
and the field VM. All 24 active save and replay files matched their
starting hashes. Logs and copied saves are in `build/scenario2-244`.
