# FFSeraph 0.1.86 — real party joins and Map 301 entry

Validated 2026-10-16. The actual post-battle story now joins Diana and Glaive,
then enters Map 301 through its pending map request. It retains the next
unsupported actor-motor operation at frame 7937. No event opcode was skipped.

## Repository and authority

- Starting HEAD: `93d7f7ebe42d9be6a414bb8208391e8104ec95a1`, clean 0.1.85.
- Ending checkpoint: the commit containing this report, titled
  `Join Diana and Glaive and enter Map 301 through the live story`.
  Resolve it with `git log -1 --format=%H -- reports/party-join-0.1.86.md`;
  the delivery message also records its hash. A commit cannot embed its own hash.
- Gameplay stays FFOracle 0.13.0:
  `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
- Presentation stays FFOracle 0.19.0:
  `c0cc6681b255aace4c8695688b418df374d21897`.
- New intake is only frozen `field_party_vectors.json`, already present in the
  recorded 0.13.0 source snapshot. Its 200 expected records are unchanged.
  The new transport and manifest are separate from the existing 17 families.
- All 82 prior inputs reverify against the unchanged field-return manifest.
  No newer sibling-tree state was consumed; FFOracle and FFSmith were not edited.
  No new ARM execution or whole-family promotion is claimed.

## Live start, mutation and destination

The same New Game regression still runs the opening, first encounter, actual
Attack/cancel/reselect/target input, scripted battle ending, teardown and reload.
Old battle-start event roots do not survive. The rebuilt root executes FullHeal
at 5306, restoring Sol from HP 10 to 71, MP 21/status 0 preserved.

Starting retained boundary:

```text
7870 / Map 300 / generation 10 / event 6 / block 112 / payload 5900
opcode 0x18 / packet 18030006010101
party 0,-1,-1,-1,-1,-1,-1,-1
```

In that frame the native implementation executes both original packets:

| Event/block/payload | Packet | Actual result |
| --- | --- | --- |
| 6 / 112 / 5900 | `18030006010101` | Diana/member 6 enters slot 1; +0x134 becomes 1 |
| 6 / 113 / 5908 | `18030007010003` | Glaive/member 7 enters slot 3; +0x134 becomes 0 |

The resulting party is **[0,6,-1,7,-1,-1,-1,-1]**. Sol stays control member 0.
The regression compares all 21 persistent member images: only the two intended
party values may differ. Sol's image slot, bound animation data and texture list
remain unchanged by these joins. Both instructions are adjacent in the same
frame/root; neither creates a yield or a fresh synthetic scene.

At frame 7936 the real pending **301,0,0,0,1,0** request executes the existing
ReleaseProcess → InitInit → MapSelectReset → LoadMap lifecycle. The regression
observes the request before transition and the destination owners immediately
after it. Map 301 is generation 11, with **2 local / 28 total events and zero
active roots before boot evaluation**. Requested direction **1** is preserved;
the destination header default is **0**, not substituted.

The lifecycle reuses the implemented release of map/event roots, character/far/
background animations, filter/message/sentence owners, character/resource images,
and related initialization/reset phases. No new teardown subsystem or fresh-start
replacement was introduced in this milestone. The same verified map-select reset
runs after release/init and before destination load.

Destination ownership proven:

- Actual 2×2 Map 301, four disabled tile layers, no wrapping or attribute planes.
- Chip image 2/palette 0 and a real decoded chip owner.
- Player actor event 125, slot 0, layer 0, cell (0,0), direction 1, image slot 0,
  look slot 0, control member 0, real character image and animation bindings.
- Diana/Glaive remain persistent party members; no destination NPCs are fabricated.
- Sol HP 71 / MP 21 / status 0, battle result 0x200 and RNG consumption 144 survive.
- Game mode 3; the first actual field → battle → field cycle remains intact.

## Exact retained ending boundary

```text
frame       7937
map         301
generation  11
phase       MoveChara / actor motor, after the MoveEvent pass
error       Walking requires an enabled flat nonwrapping layer
player      event 125 / slot 0 / state 3 / action 1 / elapsed 0 / duration 0
roots       2
```

Last completed dispatch: **common 280 / block 2 / payload 18619 / opcode 0x57 /
packet 57 (Return)**. It has completed; this is not a pending field opcode.
The runtime stops in `fieldActorMotor → sameLayer → fieldCellCollision` when the
actor's layer query encounters a disabled tile plane. Retrying the live host
preserves frame, lifecycle history, battle words, every persistent member and
the joined lineup. The existing retained-boundary latch prevents replay.

The inspected preview capture reaches the same stop. It is black at this actual
blank transition map, with the precise stop reason and Map 301/Tick 7937 footer.
This is not a claim of pixel parity or free player movement.

## Native contract and review

[FIELD_PARTY_JOIN](../docs/FIELD_PARTY_JOIN.md) documents exact flags, operands,
slot selection, duplicate handling, value retention, condition repair, ownership
and appearance timing. The shared control-image helper uses persistent member
appearance fields and respects the original 0x8000 guard for both image and
animation work. Generic service acknowledgement refuses opcode 0x18.

Authority: frozen `ffd/field/party_ops.py:189–281`; original `MoveScript` 126026,
`SetPartyMember` 108000, `PartyMemberAway` 108161, `SetControlMember` 108253,
`MoveEventScript` 125332 and `IsUpdateEventAppear` 123848 in the pinned decompile.
A separate review caught the required post-service appearance refresh. It now
runs after mutation/repair and before PC advance, only for observer bit 0x10.
The test proves ordering before the next visibility instruction. Member
appearance condition evaluation itself remains unsupported if reached.

A second review finding was resolved by looking up the incoming member owner
before writing the table entry: an absent production owner cannot leave a new
ID that turns a retry into a duplicate no-op. Failure after a control/appearance
callback has partially executed is retained by the live host; no transactional
rollback is invented. Tests distinguish null fixture records from throwing
ownership providers. The control-refresh callback's complete production effects
are source-backed; portable vectors compare its ordered call, not its internals.

## Conformance and validation

| Check | Result |
| --- | --- |
| Release build | Passed; build/party-join-compile-final.log |
| Complete CTest | 87/87 passed, zero failures, 137.06 seconds; build/party-join-ctest-final.log |
| Focused party checks | 10 grouped tests, 113 complete frozen records, zero failures |
| Field inventory | 1033 passing / 0 failures / 3172 pending, 18 lossless transports |
| Actual New Game through Map 301 | build/party-join-story-final.log; final destination assertions checked separately after complete suite |
| Existing retail regressions | 327 core, 302 field, 62 walking, 792 collision, 553 actor checks; zero failures |
| Prior frozen inputs | 82 distinct files unchanged |
| New party input | Exact frozen JSON and lossless transport hashes recorded below |
| Diff check | git diff --check passed |
| Desktop capture | build/party-join-preview.png, visually inspected at frame 7937/Map 301 |

The 113 opcode-0x18 records compare all seven expected outputs: both tables,
all member HP/status/value entries, entry list, all ten scratch words, ordered
control hooks, diagnostics and null count. Full member byte images and bank2
preservation receive additional assertions. No raw-frame output exists in these
records, and none is claimed. This is complete replay of this subset, not merely
a member projection. The 56 opcode-0x17 and 31 opcode-0x14 records stay pending.

Ten grouped native tests cover occupied-slot fallback/force/value retention,
duplicates, Away repair, removal/control order, full party/null records, missing
callbacks, throwing ownership/retry, signed indirect operands and scratch,
truncation/pending opcodes, inactive side/dispatch, and appearance timing/failure.

Inventory after this import:

- Native: **2,635 passing / 0 failures / 1,402 pending** (unchanged).
- Field: **1,033 / 0 / 3,172**, 18 lossless transports.
- Effects: 350 separately reported cases (unchanged).
- Presentation: **200 / 0 / 400** (unchanged).
- All 150 whole-action vectors and all 200 field_op records remain pending.

Standalone party tests and field inventory replay the same 113 records; they
count once. Categories overlap and are not summed into a unique total or a
full-game completion percentage.

## Reproduction

From FFSeraph, with the existing frozen directories and retail assets:

```powershell
python -B tools/verify_field_return_inputs.py
python -B tools/import_event_oracle.py --source build/field-runtime-0.13.0/tests/fixtures --source-manifest reports/field-runtime-0.13.0-manifest.json --output build/party-oracle --family party
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_party_join_tests.exe build/party-oracle/field_party_vectors.fov
./build/Release/seraph_event_oracle_tests.exe build/event-oracle build/party-oracle
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
git diff --check
```

The old verifier's message about no new vectors describes only its unchanged
82-file manifest. This milestone separately imports the party transport above.
The importer hash-checks every source against the pinned source manifest;
it reconstructs absent snapshots only from the recorded commit, not dirty state.

Final validation used bundled Python, the compile-only helper, complete CTest
and the five retail executables separately. The live regression confirms at
533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200; then Attack 4500,
cancel 4504, Attack 4508, target 4512; then every 120 frames from 5400 to 7920.
The capture uses direct Attack/target without cancel/reselect and reaches the
same ending boundary:

```powershell
$captureArgs = @('../Android/proper_obb','--snapshot','build/party-join-preview.png','--tick','8000')
$ticks = @(533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200,4500,4512) + @(5400..7920 | Where-Object { $_ % 120 -eq 0 })
foreach ($tick in $ticks) { $captureArgs += @('--key-tick',[string]$tick) }
./build/Release/ffseraph_narration.exe @captureArgs
```

## Frozen hashes and artifacts

[party-join-intake.json](party-join-intake.json) pins the new source and transport;
[field-return-fixtures.json](field-return-fixtures.json) retains all prior input
hashes. No expected output was edited.

| Input/artifact | SHA-256 |
| --- | --- |
| `build/field-runtime-0.13.0/tests/fixtures/field_party_vectors.json` | `654099e329a986cc07e43075f668a57c1833d3decc36934df5928e258c48c812` |
| `build/field-runtime-0.13.0/ffd/field/party_ops.py` | `afb9ff084123f05e59c175e5317511a02ec77ecd8f073c666c13d9c6324e9512` |
| `build/party-oracle/field_party_vectors.fov` | `319455e6fc9d46fa98f08e9c6d4bb903fb679af5cf17679bafd0a4a660ede8f3` |
| `build/party-oracle/manifest.json` | `fd103078a02d4f3d2ac35502f448e9642ef5624f176f7f8b4aaf1ceb66a69328` |
| `reports/field-return-fixtures.json` | `4bf18b0cc0b371dbc1dc585457e3d1f5f2cc932416875bb03d6bb4191cc41b75` |
| `build/Release/ffseraph_narration.exe` | `bc51f965d1fa0d0c2d202f5e04c39a9c7c1ccd56d8fe0ca348c0e49651474bdc` |
| `build/party-join-story-final.log` | `72bb7fe8f387b49bd72724b86632fb478a1c00a37183491a1a9cb7fdbaff1d09` |
| `build/party-join-ctest-final.log` | `018a30e166b8bd5d4b1af56780055da1c6274c0fabc458062ec77e2a23640f3e` |
| `build/party-join-preview.png` | `8355462436e844e04be3db67e8569c6399238d5d6447e40bf0c44882f0f024e5` |
| `build/party-join-preview.log` | `563f667bf9f9604c648a73dff04dab527dc844530ba1c23f95387437d1f1feaa` |

## Files changed

- Native: src/field_party_ops.h/.cpp, src/field_runtime.h/.cpp,
  src/field_story.h/.cpp.
- Import/inventory: tools/import_event_oracle.py, tests/event_oracle_tests.cpp.
- Tests: new tests/field_party_join_tests.cpp, tests/field_party_join_replay.h;
  updated tests/battle_end_story_tests.cpp.
- Build/version: CMakeLists.txt, src/main.cpp, src/narration_preview.cpp.
- Docs: HANDOFF.md, CHANGELOG.md, README.md, docs/PROGRESS.md,
  docs/CONFORMANCE.md, docs/ROADMAP.md, docs/NARRATION.md,
  docs/BATTLE_RETURN.md, new docs/FIELD_PARTY_JOIN.md.
- Reports: this file, party-join-intake.json, commit-0.1.86.txt.

## Next target and limits

Implement the original **disabled tile-plane / chip-0 fallback** in the reached
layer query and resume this same Map 301 story. The retail map's actual chip 0
has A=0x1000800f/B=0; the original query preserves layer 0. Source is already
available: MoveCharaAction 103595, GetLayerOfPosition 104743,
GetChipAttributeInfoOfPosition 106249 and GetChipIDOfPosition 107032.
Existing enabled-flat motor fixtures remain valid; focused disabled-layer tests
can extend the established ARM harness. Keep unsupported wrapping, attribute
planes and other layer changes explicit until their own paths are implemented.
This is **ordinary Astra implementation, not a new Opus research question**.

Broader party entry/whole-lineup operations, member appearance conditions, free
movement/interactions, repeat encounter rearming, remaining battle commands and
outcomes, full HUD/audio, saves and later routes remain incomplete. The completed
first cycle and these real party joins do not imply a complete playable game.
