# FFSeraph 0.1.85 — FullHeal and live post-battle continuation

Validated 2026-10-14. The user chose continuing the actual post-battle story.
FullHeal now executes on persistent current-party members, and the same rebuilt
event root advances from frame 5306 to a retained party addition at frame 7870.

## Repository and frozen authority

- Starting HEAD: `fdc315840edb3c625103b6edca43b97d3fab6cd0`, clean.
- Ending checkpoint: the commit containing this report, titled
  `Implement FullHeal and continue the real post-battle story`. Resolve its full
  hash with `git log -1 --format=%H -- reports/full-heal-0.1.85.md`; the final
  delivery also records it. The commit cannot embed its own hash.
- Gameplay remains FFOracle 0.13.0:
  `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
- Presentation remains FFOracle 0.19.0:
  `c0cc6681b255aace4c8695688b418df374d21897`.
- The [82-file frozen input manifest](field-return-fixtures.json) from 0.1.84 is
  unchanged and was reverified. No newer sibling state, new fixture family or
  changed expectation was consumed. FFOracle and FFSmith were not edited.
- No whole-vector family promotion or new independent ARM execution is claimed.

## Exact live corridor

Starting boundary: **frame 5306 / Map 300 / generation 10 / event 6 / block 5 /
payload 5146 / opcode `0x13` / packet `13ff`**. The preceding live opening,
selected Attack, original scripted battle ending, scene teardown and pending
Map 300 reload remain part of the regression, not a synthetic starting state.

FullHeal executes in that frame. Sol's persistent HP changes **10 → 71**,
MP stays **21**, status stays **0**. The regression compares all 21 persistent
member images: only the expected current-party HP/MP/status fields may change.
The lineup is still `[0,-1,-1,-1,-1,-1,-1,-1]`. Event 6 immediately continues
to its original fade at block 6 in the same event chain. Parallel roots remain
permitted by the existing scheduler; FullHeal adds no wait or extra frame.

The same event runs the actual fades, name entry, dialogue, actor commands and
waits. It then retains:

```text
frame       7870
map         300
generation  10
event       6
block       112
payload     5900
opcode      0x18
packet      18030006010101
```

The packet requests character **6 (Diana)**, on **1**, party value **1**, explicit
slot **1**, with flags **3** and indirect mask **0**. It remains unexecuted and
unacknowledged. The following original packet is `18030007010003`, requesting
character **7 (Glaive)**, party value **0**, slot **3**; it has not been reached
or executed. The retained root is the freshly rebuilt post-battle event, not
an old battle-start script.

Proven final state:

- Game mode 3, Map 300 generation 10, one retained event root.
- Sol HP 71 / MP 21 / status 0; only Sol occupies the party.
- 21 persistent member records; names for members 6/7 are Diana/Glaive.
- Player event 125, layer 0, cell **(13,26)**, requested direction 1,
  image slot 0, look actor slot 0.
- Battle result remains `0x200`; battle RNG use remains 144. No new victory,
  rewards, encounter or fabricated party member was substituted.
- Retrying the unsupported boundary preserves frame, lifecycle evidence,
  battle words, every persistent member image and the lineup.

## Implementation and source evidence

[FIELD_PARTY_HEAL](../docs/FIELD_PARTY_HEAL.md) describes the native contract.
The runtime borrows current-side slot IDs and resolves each slot to the existing
persistent member owner. A missing production member owner is an explicit
boundary. Opcode 0x13 sign-extends its byte operand. `-1` processes slots 0–7;
any other value selects the first matching character ID. A null selected member
does not fall through to later duplicate IDs. Each real member receives:

1. `status(+0x120) &= 0xffffdf02`.
2. HP 0 is repaired to 1 before the original absolute setters.
3. HP becomes `min(9999, signed maxHP(+0x1f0))`.
4. MP becomes `min(999, signed maxMP(+0x1f4))`.

Other bytes, party membership, nonparty records, banks and event scratch remain
unchanged. Signed maximum behavior is preserved, including zero/negative
maximum fields in focused edge tests. Generic acknowledgement refuses FullHeal;
only the owned implementation advances the PC. Dispatcher completion is
synchronous, so the actual story uses the same code as focused tests.

Evidence: frozen `ffd/field/party_ops.py:136–146`, `docs/formats/events.md:188`,
original `MoveScript` lines 125942–125990, `GetMemberPosition` 108062,
HP helper 123317, MP helper 127311 and `GetPartyMemberData` 138254 in the pinned
`Decomp/Functions/libjniproxy_c.c`. A separate read-only review found no semantic
discrepancy between the native implementation and these sources.

The fixtures independently stub slot IDs and member pointers. The adapter
preserves this distinction rather than forcing production table relationships
onto fixture inputs. All-slot FullHeal can therefore target a nonnull synthetic
slot whose fixture ID is -1, and a null first duplicate match remains null.

## Validation

| Check | Result |
| --- | --- |
| Release build | Passed; `build/full-heal-compile3.log` |
| Complete CTest suite | **86 / 86 passed, zero failures**, 141.52 seconds; `build/full-heal-ctest-final.log` |
| Focused FullHeal tests | **8 grouped tests**, zero failures |
| Frozen FullHeal projections | **50 complete member/selector projections**, zero failures |
| Actual New Game continuation | Passed; `build/full-heal-story-final.log` |
| Existing retail regressions | 327 core, 302 field, 62 walking, 792 collision, 553 actor checks; zero failures in each |
| Existing frozen inputs | 82 distinct files reverified, unchanged |
| Diff check | `git diff --check` passed |
| Desktop capture | `build/full-heal-preview.png`, visually inspected at the same 7870 boundary |

The focused groups cover status masking/caps/raw signed maxima, full unrelated
member-byte preservation, first matching/null/duplicate selectors, independent
fixture slots, signed operand decoding, absent ownership/acknowledgement refusal,
truncated packets, dispatcher continuation and aliased borrowed records.

The initial story test correctly reached the new boundary before its old 5306
expectation was updated. A newly added assertion also incorrectly required only
one active root immediately after FullHeal; the existing scheduler permits
parallel roots. That assertion now verifies adjacent FullHeal/fade instructions
in the same event and a retained root, without forbidding parallel activity.
No runtime bypass or scheduler alteration was introduced. The final live test
and complete suite pass.

All **200 field_op vectors remain pending** in the whole-vector inventory.
The 50 FullHeal projections compare full member images and native selector,
bank, scratch and continuation behavior, but do not represent the fixture's
entire raw 16-word script frame and pre-seeded scratch. They are not promoted
as complete vector passes. Inventories stay:

- Native: **2,635 passing / 0 failures / 1,402 pending**.
- Field: **920 / 0 / 3,085**, 17 lossless transports.
- Effects: 350 separately reported cases.
- Presentation: **200 / 0 / 400**.
- All 150 whole-action vectors remain pending.

These counts overlap different evidence categories and are not summed into a
claimed unique total or full-game completion percentage.

## Reproduction

Use the existing frozen directories from the FFSeraph working directory:

```powershell
python -B tools/verify_field_return_inputs.py
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_full_heal_tests.exe build/event-oracle/field_op_vectors.fov
./build/Release/seraph_battle_end_story_tests.exe ../Android/proper_obb
git diff --check
```

Final validation used the bundled Python runtime, the existing compile-only
helper, then the parallel complete CTest suite and the five retail executables
separately. `build.ps1 -Retail` is the equivalent complete build/validation route.

The live regression uses confirmations at 533, 700, 800, 1360, 2000, 2200, 3000,
3200, 3600, 3800, 4000 and 4200; Attack 4500, cancel 4504, Attack 4508, target
4512; then confirmations every 120 frames from 5400 through 7800. The user-facing
capture uses direct Attack/target without the cancel/reselect and reaches the
same final boundary:

```powershell
$captureArgs = @('../Android/proper_obb','--snapshot','build/full-heal-preview.png','--tick','8000')
$ticks = @(533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200,4500,4512) + @(5400..7800 | Where-Object { $_ % 120 -eq 0 })
foreach ($tick in $ticks) { $captureArgs += @('--key-tick',[string]$tick) }
./build/Release/ffseraph_narration.exe @captureArgs
```

The capture shows the actual forest map and the retained-party-operation footer.
No characters are drawn at this specific stop. The reached actor queues at
event 6 blocks 107 and 110 end with the already implemented hide command 0x89,
before the pending party additions. This is not a new rendering change or a
claim of full original pixel parity. Full field control is still unproven.

## Exact hashes

The full unchanged input list is in [field-return-fixtures.json](field-return-fixtures.json).
Selected authority, transport and generated artifact SHA-256s:

| Input/artifact | SHA-256 |
| --- | --- |
| Full 82-file input manifest | `4bf18b0cc0b371dbc1dc585457e3d1f5f2cc932416875bb03d6bb4191cc41b75` |
| `ffd/field/party_ops.py` | `afb9ff084123f05e59c175e5317511a02ec77ecd8f073c666c13d9c6324e9512` |
| `ffd/field/hazards.py` | `6ad4f80e946982a343f6e5d2a51025edbb87c4aaf741b3d5c64c24c22ffa82ef` |
| `field_op_vectors.json` | `e400d35a5e2a6d925bc324f8f730a5d64ebdd57a13ad9faf0d4ca8f090be8206` |
| `field_op_vectors.fov` | `c773198269bdb72578b1d8606ed46f11cd965158a131e9d817d23068c9b620a3` |
| Original `libjniproxy_c.c` | `9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12` |
| `action_oracle_vectors.json` | `f779d8efcdcc5ad55bddc28841d3553f58b4b6d97349f38b190ec223dabd6228` |
| `build/Release/ffseraph_narration.exe` | `6c0e8a4d44a45021bc1257eac36a40d232fd4cdadfce518312a7d810761d7af8` |
| `build/full-heal-story-final.log` | `aab1a79064afd7b9435e41ec819dd7d8c8d88ab645190eabb3418591f2258507` |
| `build/full-heal-ctest-final.log` | `3b74c713a2ca909d61ce19174b6cf350803b5d1b64b4a039323f1c457dd1462f` |
| `build/full-heal-preview.png` | `0b1ee347d4838cd24e393e91b0afc392f7881e5a0d9ec015950bcb43a80b1da5` |
| `build/full-heal-preview.log` | `9413a734dd133e729cbcb6a85c3bc83ae1ba763c2a4391866fd85ece8f5916ae` |

## Files changed

- Native implementation: new `src/field_party_ops.h/.cpp`,
  `src/field_runtime.h/.cpp`, `src/field_story.cpp`.
- Build/version: `CMakeLists.txt`, `src/main.cpp`, `src/narration_preview.cpp`.
- Tests: new `tests/field_full_heal_tests.cpp`,
  `tests/field_full_heal_replay.h`, updated `tests/battle_end_story_tests.cpp`.
- Documentation: `HANDOFF.md`, `CHANGELOG.md`, `README.md`,
  `docs/CONFORMANCE.md`, `docs/PROGRESS.md`, `docs/ROADMAP.md`,
  `docs/NARRATION.md`, `docs/BATTLE_RETURN.md`, new `docs/FIELD_PARTY_HEAL.md`.
- Report and reusable commit description: this file and `commit-0.1.85.txt`.

## Next implementation target

Implement the reached **party addition 0x18** from the frozen party-table contract.
For the retained packet: zero ten scratch words and populate the first four with
`6,1,1,1`; resolve explicit slot 1 (fall back to first empty if occupied);
reject duplicates; write the member's party value at `+0x134`; preserve or update
control appearance according to the original occupied-slot ordering; and execute
PartyMemberAway's condition repair. Follow the same root to the subsequent Glaive
request and further story execution. This is **ordinary Astra implementation**,
not waiting for an existing contract or asking a new Opus question.

Repeat battle initialization remains explicitly guarded until its owners are
rearmed. Broader party operations, free movement/interactions, other battle
commands/outcomes, HUD/audio, saves and later story routes remain outside this
checkpoint. No unsupported instruction was skipped to advance the PC.
