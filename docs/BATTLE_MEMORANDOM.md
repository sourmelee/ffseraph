# Memorandom remembered-command correction — 0.1.149

When a command is confirmed with command memory exactly 1, original EndBattleMenu
first resets the persistent member record. A Memorandom pick (actor C0 bit 30)
keeps that reset, so the remembered command stays -1. Ordinary choices then copy
their command, kind, pass count and per-pass data into the record as before.
Cancellation, closed menus, non-battle phases and other memory settings preserve
the record. This does not implement general Auto-battle or remembered-target
cursor selection.

The exact native stores are a 16-bit -1 at member 0x494, a 64-bit zero covering
0x498/0x49c, and three 64-bit -1 stores at 0x4a0, 0x4ac and 0x4b4. Hand bytes
0x4a8..0x4ab, padding 0x496..0x497 and entry IDs 0x4bc..0x4c3 are not reset.
SetCommand executes before these stores; the six menu lists release after the
menu actor and selected command clear. No new RNG draw belongs to this commit.

## Authority and boundaries

The older frozen gameplay helper wrote command 0x494 before testing bit 30.
The separately pinned FFOracle commit f2b061fcabb7b15fe212040406983e415ed1e5f7
corrects that helper and contains the native-verified EndBattleMenu model. Its
exact auto.py, menu.py, battle_menu.md and battle_menu_vectors.json Git blobs
and SHA-256 hashes are recorded in upstream-review-0.1.149.json. The 918-case
committed fixture contains 44 EndBattleMenu cases; it is reviewed authority,
not claimed as 918 executed FFSeraph menu cases. Automatic-command code outside
record_last_command is verified unchanged. No sibling working module is imported.

The independent native matrix executes original EndBattleMenu with native
SetCommand, timer and queue work. It compares complete normalized battle and
member images and ordered external wait/pose/list calls across 768 cases.
Memory settings -1/0/1/2, bit 30 clear/set, confirmation/cancellation, menu/phase
gates, valid pass data and ignored Memorandom pass counts are covered. NULL
accesses are guarded and must remain zero. The fixture and metadata regenerate
byte-identically in a separate output directory.

The former discrepancy stop remains an explicit replay-validation service.
It is enabled only to reproduce an archived old failed state, then disabled for
the independently reconstructed successful prefix. Other unsupported owners,
including remembered-target cursor selection and persistent wait-effect release,
retain their existing boundaries. Existing expected fixture outputs are unchanged.

## Recorded live proof

A separate journal input (kind 11) changes only the idle Sol/Nacht lab to profile
3: Sol's compatible mastered Light-side Memorist job 13 and command memory 1.
Native slot/stat refresh only clamps existing HP/MP to the new maxima. Ordinary
story loads, profile 1, the Dragoon profile and all four actual saves are untouched.
This profile's command-memory setting enters a scoped checkpoint fingerprint.

Real Equipment input removes both characters' automatic-status gear. Ordinary
collision-safe walking reaches formation 1. Sol first confirms normal Defend,
which stores command 3. He then selects Memorandom and its always-available Change
command 4, choosing his real self target. Different choices avoid the separately
unsupported remembered-target cursor branch. No native command, stock, HP/status
or RNG injection supplies a result.

The original failure at frame 8097 preserves remembered command 3 with actor
flags 0x60000000. It is captured using the unchanged committed 0.1.148 combat
library plus two explicitly archived setup-only translation units for the new
journal input and profile fingerprint. This is not an unchanged whole executable.
All eight original setup/menu/failure checkpoints are archived and replayed.
Complete failed state verifies before prefix reconstruction; altered state rejects.

The resumed and independently selected routes verify the cleared record, preserved
hand/entry bytes, completed Change action, a next real command menu without the
stale cursor, and a subsequent normal Defend memory write. Existing Attack/Fire
owners finish the battle, results and controllable field return. Every distinct
complete output journal replays and every continuation battle frame renders.
Final counts and Release results are in memorandom-validation-149.json.

Only this memory correction is adopted from the newer commit. Gameplay 0.13.0,
presentation 0.19.0 and existing menu pins retain their other owners; the memory
exception is pinned separately. FFOracle/FFSmith remain read-only, all earlier
frozen artifacts retain their bytes, and no actual save slot is written.

## Reproduction

```powershell
cmake --build build --config Release --parallel 8
ctest --test-dir build -C Release -j 8 --output-on-failure
./build/Release/seraph_memorandom_story_tests.exe ../Android/proper_obb reports build/memorandom-reproduction
```

The live test writes only to its separate output folder. Native regeneration
requires the exact original library and private harness hashes in the metadata.
Pass a separate output directory to tools/export_memorandom_arm.py to compare
regeneration without replacing the frozen fixture. No Android GPU parity claim.
