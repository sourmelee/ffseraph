# Actor movement frequency — 0.1.155

The shared actor command owner now implements `0x20..0x24` through the original
`CommandToFrequency` abstraction. These commands change actor word16, preserve
alpha word27 and use the common action0 state transition. They work within
ordinary queued actions and the existing airborne continuation owner.

| Command | Frequency result |
|---|---|
| `0x20` | wrapped current +1, capped at constant `0x40` −1 |
| `0x21` | wrapped current −1, floored at constant `0x3f` |
| `0x22` | constant `0x40` −1 |
| `0x23` | constant `0x3f` |
| `0x24` | actor base frequency, word42 |

Retail constants specify levels0–4. Their ordinary pause durations are
180,90,45,21,0 frames. Queues containing this newly adopted family use the
original current-parameter wait behavior. Existing unrelated queue profiles
retain their historical compatibility seam.

## Authority and corrected label

Scoped Oracle HEAD is `10d02645de06db1880a7a95488c8aeeff42ece88`. Its changes
since the previous reviewed HEAD concern map/tileset reconstruction and conversion
tooling and do not alter the consumed actor contract, harness or drawing authority. The broader gameplay,
presentation and menu pins remain unchanged. Oracle and Smith are read-only.

Oracle's event-VM contract delegates ordinary actor commands to the decoded
source. `docs/formats/events.md:48` incorrectly calls `0x20..0x24` alpha and
`0x2a..0x2d` animation frequency. The decoded original and named ARM64 calls to
`CommandToFrequency`, `CommandToAlpha`, `SetCharaCommand` and `MoveCharaEvent`
agree: `0x20..0x24` are movement frequency, and `0x2a..0x2d` are alpha.
The earlier154 reports remain intact; this document supersedes their label.
This is a resolved documentation contradiction, not a missing original behavior.

The exporter records1,600 complete50-word actor cases,128 coupled queue passes,
125 retail-domain scalar cases and9 cross-checks of the two named conversion
functions. Each export makes1,871 top-level original calls. Two sealed exports
match byte-for-byte. Every called helper executes original code; no NULL hit or
prescribed native service occurs. Controller preconditions, source/dependency
hashes and original binary SHA are in the authority report. Fixtures contain
synthetic scalars, not retail scripts or resources.

## Replay compatibility

The old Lux journal used the earlier wait behavior before its first frequency
command. Switching that behavior across the whole journal changes its timing.
The loader therefore reproduces the complete archived failure with the old
profile and checks its exact location, boundary and state checksum first. It
then independently reconstructs the successful prefix and resumes the failed
tick under the new owner.

When that prefix encountered the affected wait seam, the upgraded journal
records two zero-time compatibility markers: input kind12/amount1 before the
historical inputs, then kind12/amount0 at adoption. They configure the replay
owner; they do not set actors, flags, resources, positions or story progression.
Old kind numbers remain unchanged. Unresolved old checkpoints retain their real
failed tick as the last record. Current-runtime checkpoints replay their explicit
profile epochs. No checksum field or actor word is omitted from verification.
Tampered archived and current states reject before adoption or load completion.
The serialized journal checksum covers the epoch markers. An upgraded route
starts from its verified historical state; fresh sessions use the original
wait behavior from queue start. The retained old prefix makes no claim of
original-game timing.

## Coverage and reproduction

The existing all-map scanner visits1,679 indexed map records and166,863 field
command sites. All317 frequency-bearing queues, containing617 occurrences on73
indexed map records, pass3,170 isolated property contexts. The same queues are
also executed literally on a prescribed flat synthetic map. Before:0 complete;
after:231 complete,86 bounded by other command capabilities. These execution
projections do not admit whole maps, scenes or battle abilities.

The retained census/delta identify every site and its earliest remaining
boundary. Whole-battle outcome arrays remain identical across512 magic records,
50 commands,840 distinct BSC records and4,580 contexts. Learned admission stays
67/211, with111 actual menu entries. No battle predicate changes.

With the original local assets and Python oracle dependencies installed:

```text
python -B tools/actor_frequency_contract.py
cmake --build build --config Release
ctest --test-dir build -C Release -R actor_frequency_contracts --output-on-failure
build/actor_frequency_probe_155.exe frequency-census ../Android/proper_obb build/frequency-census.json tests/fixtures/actor_frequency_arm_155.txt
build/actor_frequency_probe_155.exe run ../Android/proper_obb reports/field-flash-stop-154.ffs reports/map-name-desktop-widths-150.txt reports/actor-frequency-route-input-155.txt build/frequency-route
build/Release/ffseraph_narration.exe ../Android/proper_obb --test-checkpoint reports/actor-frequency-arrival-155.ffs --menu-tick 0 --tick 60 --snapshot build/frequency-menu.png
```

The probe uses the existing `tools/castle_lux_route_probe.cpp`, linked to the
tested Release core. The baseline probe uses the preserved154 core and118 exact
committed headers. `actor_frequency_milestone.py collect` compares independent
runs and collects metadata; `finalize` also requires the complete260-test suite,
unchanged preservation hashes, real saves, sibling state and inspected captures.

Lux's arrival now completes at15181/map500/generation22/player33,31. Eight new
dialogue records and309 successful frames lead to idle player control. A separate
12-frame walk out/back ends at15193 with control intact. Current checkpoints
retain both compatibility epochs and replay exactly. Continue actual town/story
and menu/progression integration next; choose another capability only from an
observed route gap or the broader ranked census.
