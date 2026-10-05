# Persistent names in real story dialogue - 0.1.52

2026-10-05. Start HEAD c568806a33f2fc814f2c3aec2b539df67194b1da
(clean0.1.51). Ending HEAD is the commit containing this report. The turn began
at d4c018385635516c61d54a08c11e92d26c53e220; intermediate checkpoints are committed.

Start4056/Map300/event5/block21/payload4944/opcode00,
packet00003f0000007200. Native member-name substitution now precedes body/speaker
font layout and name-entry parsing. Actual message63 displays "Always with your
head in the clouds, Sol!", speaker???. Input4200 permits its real continuation.

End **4238/Map300/common257/block1/payload240/opcode03**,
packet **0305000000000a00000000000100000001**. This is GetReferenceParty
target5/parameter0/type1/index1: actual player X. The frozen field_subref
contract already specifies it. Ordinary Astra implementation, no Opus blocker.
No4238 tail/flag acknowledgement, battle or new map load. Retries preserve exact
PC/actors/far/persistent game owners.

## Evidence and scope

[Source contract](../docs/FIELD_NAME_TEXT.md) records original parse functions,
nested-word/ATOI quirks and explicit remaining providers.192 original ARM cases
compare complete member-name text outputs and unchanged member statuses, with
clean NULL guards. Allocation/libc/concatenation/memory-list markers are prescribed;
font layout and other name-provider families are excluded. One grouped owner/
unsupported/wrapping case passes separately (193 focused cases). Expected outputs
remain exact; no manually summed unique total or portable-family promotion.

All **37 Release CTest targets pass**, plus retail327 core/302 field/62 walking/
792 collision/553 actor checks.68 lifecycle cases prove the whole live opening
through this retained boundary, including earlier release/init/map-select/load,
pause/menu ordering and real pending Map101/100/200/1/300 requests. Existing
ReleaseProcess/InitInit phases are preserved; none newly claimed here.
`git diff --check` is clean. [Build](name-text-build.txt),
[parser checks](name-text-tests.txt), [story](name-text-story.txt),
[inventory](name-text-inventory.txt).

## Proven live state

Map300/generation9, last real load300,0,1,2,0,0.33 events (7 local/26 common),
four actors125/0/1/2,65 shadows, resource111/112 images1/2/palette0/ref1 each.
Player125/member0 is hidden/collision disabled, layer0/tile1,2/pixels48,80/dir0,
flags0x803. NPC0 is13,24/pixels432,784/z0/state2, NPC1 is13,1/pixels432,48,
NPC2 has genuinely moved to14,24/pixels464,784. Actual event5's call reaches
common257; this is not an independent scene fixture. NamesSol/Aigis/etc, real
initial party, shared catalog/bag0/stock418=0 and wallets300,0 retain provenance.
First battle handover has not been reached.

## Pins and reproducibility

Frozen FFOracle **35d1207868f7ef3b072d0d529b5b08a56b4bdb96/v0.13.0**.
58 field/economy/helper sources,8 battle/effect files, all local ARM inputs,
7 actual map chunks/catalog/names/messages and3 unchanged import manifests are
hash-verified. New text ARM SHA256
**e24e5758b8f1bcb732a907f122939ce1e2322ddaac3b7e18d65fa658519b360b**;
original binary4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e.
[Full hashes](name-text-fixtures.json), [ARM scope](field-name-text-arm.json).
Observed sibling HEAD8397ea8b2337f3968dc03f0bcb8e1557f25f8195 is newer and excluded.
No FFOracle/FFSmith edits, pushes, new imports or expectation updates. Field
800/0/3025, battle2137/0/1900/all150 actions pending remain unchanged.

Build: `./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"`.
Parser: `seraph_name_text_tests tests/fixtures/field_name_text_arm.txt`.
Live regression: `seraph_map_lifecycle_tests tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb`.
Preview: ffseraph_narration with --tick5000, confirm533 and key ticks700/800/1360/
2000/2200/3000/3200/3600/3800/4000/4200 (each option/value separate).
[GitHub Desktop text](commit-0.1.52.txt).
