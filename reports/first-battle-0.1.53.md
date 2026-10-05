# First real opening battle request - 0.1.53

2026-10-05. Starting HEAD **90053c821c98350fad3e19f95e4274508a774416**
(clean0.1.52); ending HEAD is the commit containing this report. Initial turn HEAD
d4c018385635516c61d54a08c11e92d26c53e220; intermediate coherent milestones committed.

Start **4238/Map300/common257/block1/payload240/opcode03**,
0305000000000a00000000000100000001 (actual player X). Finish
**4238/Map300/common257/block11/payload406/opcode50**,
**5001000001000101000201000301000401000501000600**. Same-frame original
instructions execute up to the real battle launcher; no4238 tail/PC acknowledgement.

Native GetReferenceParty uses actual player/map/party/wallet owners and explicit
other game providers. Native running-common previous-event lookup uses the actual
call stack, retaining nested caller/root behavior. Native opcode50 decodes seven
signed BE/indirect operands into a pending request, refusing generic completion.
[Contract/scope](../docs/FIELD_PARTY_REFERENCES.md). No FFOracle research duplicated.

Changed native files: field_party_reference.h/.cpp, field_runtime.h/.cpp,
field_story.cpp and main.cpp; tests: field_party_reference_tests.cpp and
field_map_lifecycle_tests.cpp; CMakeLists.txt adds the native suite/version.
HANDOFF/PROGRESS/CHANGELOG/README/conformance/map-lifecycle/actor-command/runtime
reconciliation sections, the new reference document, pinned battle-doc manifest
and this milestone's reports/commit description complete the reviewable checkpoint.

## Live provenance

Root event5 genuinely calls common257. The launcher saves player1,2/layer0 in
bank0:10/11/12 and caller5 in bank0:60. Seven actual work operands are
**150,0,0,2,31,18,2** (formation/background/variant/forced initiative/BGM/compare/
behavior flags). Native party queries prove active party member0/Sol, count1 and
wallet300. No fabricated party or synthetic battle fixture replaces this request.

Map300 remains generation9, last pending load300,0,1,2,0,0;33 events, four actors
125/0/1/2,65 shadows, resource111/112 images1/2/palette0/ref1. Player125/member0
is hidden/collision disabled, layer0/tile1,2/pixels48,80/dir0/flags0x803. NPC0
is13,24/pixels432,784, NPC1 is13,1/pixels432,48, NPC2 is14,24/pixels464,784.
Names/real party/shared catalog/bag0/stock418=0/wallets300,0 retain provenance.
Boundary retries preserve PC, actors, far work and game owners.

Frozen-model inspection of actual formation150 proves record found/Auto-off,
script1000/enemy48 at140,116/flags0/no party override. This is a decoder inspection,
not native battle initialization. Existing Formation.noEscape's record-byte0
label contradicts the known Auto-off contract; ordinary implementation debt to
resolve before handover. Escape behavior belongs to encounter operand6.

The first genuine battle instruction is reached. **Battle has not been entered or
completed; no field/battle/field cycle is claimed.** ReleaseProcess/InitInit remain
the existing verified lifecycle, with no new teardown/reset phases. Next is native
battle handover/core implementation under the completed FFOracle contracts, not
an Opus research blocker. Reload must rebuild events without surviving scripts.

## Verification

Release/all **38 CTest targets pass**, plus retail327 core/302 field/62 walking/
792 collision/553 actor checks.68 lifecycle cases cover the full opening and
pending battle request.69 focused reference cases comprise66 complete frozen
party-query records+three grouped ownership/caller/battle-decode cases. The66
records compare full declared return/diagnostic/hook effects at the prescribed
game-helper scope. Full subref200/evref300 remain pending. No manually combined
unique total. `git diff --check` clean.

[Build](first-battle-build.txt), [references](first-battle-reference-tests.txt),
[story](first-battle-story.txt), [preview trace](first-battle-preview.txt),
[inventory](first-battle-inventory.txt). Reproduce with
`./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"`;
`seraph_party_reference_tests build/event-oracle/field_subref_vectors.fov`;
`seraph_map_lifecycle_tests tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb`.
Preview uses --tick5000, confirm533 and key ticks700/800/1360/2000/2200/3000/3200/
3600/3800/4000/4200 (option and value separate).

## Intake and hashes

Frozen FFOracle **35d1207868f7ef3b072d0d529b5b08a56b4bdb96/v0.13.0**;
newer sibling8397ea8 excluded. Existing58 field/economy/helper sources,8 battle/
effect files, all local ARM fixtures,7 retail map chunks/catalog/names/messages
and3 unchanged importer manifests verified. Eight **committed documentation-only**
battle contract/canonical sources are additionally frozen in
[battle manifest](battle-core-contract-0.13.0-manifest.json); no vectors imported
or expected outputs changed. Full [fixture manifest](first-battle-fixtures.json).

field_subref SHA256 d3312c4b04d702d1c4bccb114ad3b1d95853b6a0d184b5612752ca90b587feb0;
battle-core contract212e9d2043644a4080c5ea019b2fe2b1f7e7dd75d37ed3afc9484ff83c1e4d4e;
handover contractd0f109ec030294b1af1643b312dc3dda8c9f7045099ac43de4e03c5d5b087b54;
actual form.bin1c435448ac9be9142a3f477e5b4a7e161134b723f56db491eb645fbf8a90f3b6.
Field800/0/3025 and battle2137/0/1900/all150 actions pending unchanged. No AI/
Fusion/win intake, FFOracle/FFSmith edits or push.
[GitHub Desktop text](commit-0.1.53.txt).
