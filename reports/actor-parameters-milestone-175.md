# FFSeraph 0.1.175 — packed field actor parameters

`0x7a SetCharaFlags` now resolves direct and script-variable actor IDs
through the field actor table. Its descriptor selects individual flag
bits and optional actor properties. The shared actor owner applies these
in original order, including the facing lock and previous-direction
update. Missing actors leave the actor table unchanged. Visibility
continues through the existing control and palette mirrors.

FFOracle identifies the instruction in `ffd/events/opcodes.py` and
its ownership in `docs/development/contract_ffseraph_event_vm.md` at
`ec80d0f7f84cd532279928f28603cbd9cc8b14a7`. Original Android
`MoveScript` and its native lookup, flag, and facing helpers supply
the executable reference. The original library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

The 128 ARM cases exercise direct and indirect IDs, absent and duplicate
IDs, the free-slot sentinel, independent flag masks, and every optional
field. Each case checks all 64 actor records and the 10 script work words.
The native field event loop also checks visibility mirrors and advancement
past the instruction. A separate malformed-packet case verifies rejection
before publishing the service. The fixture SHA-256 is
`c3b930e2599808015af11b3d2834b8efbcffb9d7cad766f6d019b1af478c0d07`.
Regenerate with `tools/export_actor_visibility_arm.py --parameters-output
tests/fixtures/field_actor_parameters_arm_175.txt --harness <arm_harness.py>`.
The exporter pins the helper from FFOracle
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`, `tools/arm_harness.py`.

FFOracle's Android map iterator and event-pack parser find 4,405 distinct
sites in 256 map IDs in each local asset set. Sites are deduplicated by
map ID, event ID, block and command bytes across chapter copies. All 4,405
match the descriptor-selected packet length. Nineteen use an indirect ID.

## Android route

- The original Save 1 route stopped at map 900, event 8, block 0, frame
  72539. The standard non-Mobile Opening Preview retries the archived
  down input and renders explorable Northern Cave 1F at frame 72571.
  The route probe confirms field control at (6, 10) by frame 72560.
- Ordinary inputs take the party from map 900 through Northern Cave 2F
  (901) and map 904 to the next Northern Cave 1F section (902). The
  party has field control at (3, 17), frame 75995, generation 84.
- The western approach reaches (8, 18). Interacting with event 10
  runs the story scene and starts Manatoise, formation 151. The
  automated Fight-only route loses at frame 77599 and retains
  `BattleScaduleLose`. The pre-interaction checkpoint is in
  `west-approach/route-before.ffs`, with the loss in
  `story-encounter/route-next.ffs`.
- The earlier automatic world-map stop 201 at common event 268, block 56,
  passes the same owner using an indirect actor ID. The next stop is
  common event 267, block 262 at frame 62465, offset 10692. Its conditional
  reads the menu result via `GetReferenceEtc` type 4, index 5.
  FFOracle's `ffd/field/references.py` models this leaf. It is an
  implementation gap.

The cave input comes from
`build/field-layers-174/cave-route/route-next.ffs` (SHA-256
`a1c4b84c0c68bc7ac52af59748eb64395802e0cd2a3b98ee45407db43e9879f2`).
The world-map input comes from
`build/lux-shops-170/manual-stop-intake/stop-01.ffs` (SHA-256
`b4f5cf5b3aaf041dadd63bf0bccf29816acf2223911141c2e4825ba91fa2d4e9`).
The route scripts, output checkpoints and preview artifact are in
`build/actor-parameters-175`.
Versioned replay validates the old failed fingerprint before trimming the
failed tick for retry. Both routes replay the source, before and final
checkpoints and reject a tampered fingerprint. The live save slots keep
their original contents.

## Next boundary

The generic defeat path is an implementation gap. The scheduler already
detects party defeat and reaches phase 4. FFOracle supplies the defeat
message, fade, and return-mode behavior in `ffd/battle/victory.py`
and `docs/formats/battle_resolution.md` sections 8.6 and 8.17–8.18,
including separate ordinary and defeat-allowed returns. Formation 151's
story packet selects the ordinary defeat branch. Use the Manatoise loss
as the story regression and resume the cave from the pre-interaction
checkpoint for the victory route.

## Regression checks

Seven focused Release checks passed. The full 4,580-context battle census
matches 0.1.174 for magic, commands, scripts, metrics and failure groups.
The learned survey still has 67 admitted IDs, 144 unsupported IDs and
111 menu entries. The preservation check verified 3,901 historical
artifacts and all four current player save slots.
