# FFArchitect intake — story-battle sites and an event-op capability request

Date: 2026-12-08. Source: FFArchitect (editor) retail census, FFOracle 0.43.3.
This note offers data and asks for one machine-readable file. It does not change
FFSeraph code, pins, fixtures or admission.

## 1. Where each formation is started (data offered)

[`reports/ffarchitect-battle-sites.json`](../reports/ffarchitect-battle-sites.json)
(`ffarchitect.battle-sites/1`, IDs only: map keys `group:pack:map`, event and
block indexes, formation IDs). It was generated from the owner's Android 1.1.9
and 1.2.0 extracts; both give identical results.

- Every retail battle runs the game's single `0x50` Start battle packet in common
  event 257 (map 10000 of each group), with all operands read from bank-2
  variables 0..6. Story events set those variables (mostly `0x6B` BulkSetVars)
  and `CallEvent(257)`.
- 421 calls to event 257 across all maps (per map instance; FFOracle's census
  deduplicates the 15 common-event copies to 386). A branch-aware data-flow
  resolves 374 to constant formations; 14 weighted-random sites list 5–6
  candidates (`alternatives`), some marked `partial` where one path is
  unresolved. 47 calls stay unresolved, mostly the random encounter.
- **Formation 158** (current stop: retained effect texture at battle teardown):
  started at `8:3:1140` event 17 block 210 (story bank 8, Castle Burtgang), and
  also at `0:5:2625` event 3 block 2 and `7:5:1105` event 2 block 4.
- Caveat: `bank` is the map's pack group, a candidate only. The runtime bank
  is the active scenario; see section 4.

Two related FFOracle 0.43.2 facts: retail `0x50` packets are **23 bytes** (one
trailing byte `ScriptEncount` never reads; ARM on 1.1.9 and 1.2.0), and
`system_message.msd` §1 is the system-text table (GameClass+0x4de00).

Regenerate with the owner's extract:
`python tools/battle_sites.py <extracted OBB folder> --out battle-sites.json`
in FFArchitect (`--areas` adds the 8,154 random-encounter areas).

## 2. Request: an event-op capability manifest

**Implemented (2026-12-08, owner-approved):** `ffseraph --field-capabilities` prints
`ffseraph.field-capabilities/1` JSON — `handled` and `unimplemented` opcode lists
and `notes` — probed from `FieldMachine::step` itself (`fieldOpcodeCapabilities()`
in `src/field_runtime.cpp`): every opcode steps once as the only command of an event
with zero operands, and only "Unimplemented field opcode" counts as missing. It
covers step-level dispatch; a dispatched opcode can still stop later in its service
owner, so the richer `status`/`lengths`/`evidence` shape below remains a possible
extension. Contract test: `field_capability_manifest`. At 0.1.307 it reported 80
dispatched opcodes; of those in retail use, 0x0d, 0x14, 0x16, 0x28, 0x40, 0x54,
0x55, 0x6f and 0xaa were unimplemented (248 packets in 1.2.0).

**0.1.308 (2026-12-09, owner-approved):** all nine are dispatched (89 opcodes).
The manifest adds `pending_owners`: opcodes whose command runs while a later owner
is still absent, so the story stops there. These are 0x16 (`MenuInit(7)`, party
select), 0xaa (`MenuInit(0x10)`), 0x55 (`StartSaveScene(5)`) and 0x54 (field end
mode 0x100000). FFArchitect should keep marking those sites as stops. Evidence:
[field-owner-ops-308](../reports/field-owner-ops-308.md).

**Battle scripts (0.1.310, owner-approved 2026-12-09):** `ffseraph --battle-capabilities`
prints `ffseraph.battle-capabilities/1` JSON: `interpreted` / `not_interpreted` opcode lists
probed from `ScriptMachine::step` (every live-owner hook trapped, so a case counts even when its
owner is gated), `notes`, and `bank1_admitted` — the bank-1 action scripts that run through
admitted owners (`shared`, `physical`, `strikes`, `boost_jump`, `dragoon_jump`, `mega_raise`).
Every opcode a retail battle script uses is interpreted; the six that are not (0x1D, 0x3C,
0xF1, 0xF3, 0xF7, 0xFD) have no retail use apart from one debug F3. A script can still stop at
a gated owner: per-script verdicts need `tools/battle_capability_census.py` with retail data.
Contract test: `battle_capability_manifest`.

**0.1.309 (2026-12-09, owner-approved):** the four pending owners are in place
and `pending_owners` is empty (95 opcodes dispatched). 0x16 opens Formation,
0x55 runs the clear save, 0x54 ends the field in TitleScene, and 0xaa opens the
World Map. The six ops no retail script uses (0x06, 0x1a, 0x29, 0x52, 0x53,
0xab) also run. FFArchitect can drop its stop markers for these sites. Evidence:
[field-owner-ops-309](../reports/field-owner-ops-309.md).

The original request follows.


FFArchitect can list every retail site FFSeraph would reach with an operation it
does not implement yet, and open the editor or a playtest at that site. It needs a
machine-readable statement of FFSeraph's event-VM coverage, similar in spirit to
`tools/battle_capability_census.py` for abilities. A suggested shape, to adapt as
FFSeraph prefers:

```json
{
  "schema": "ffseraph.event-op-capabilities/1",
  "ffseraph_version": "0.1.307",
  "commit": "<HEAD>",
  "event_ops": {
    "0x50": {"status": "implemented", "lengths": [22, 23], "evidence": "oracle",
             "notes": "trailing byte ignored"},
    "0x25": {"status": "partial", "evidence": "approximation", "notes": "..."}
  },
  "battle_script_ops": {},
  "references": {}
}
```

`status`: `implemented`, `partial`, `stub` (accepted, no effect) or `missing`;
`evidence`: `oracle`, `runtime`, `approximation`. FFArchitect will only read the
file; generating and maintaining it stays FFSeraph's decision.

## 3. Also available on request

- Minimal reproduction builds (FFSeraph target): a one-room test map whose event
  starts a chosen formation or op, for isolating a stop.
- Playtest at a site through FFSeraph's existing `--map` / `--spawn` flags.

## 4. Story bank decoded (2026-12-08, FFOracle `ab77923`)

- `LoadFormation` takes its `form.bin` bank from variable 5:0
  (GameClass+0x19fe0). `FieldClass::LoadData` copies the pending scenario 5:3
  (FieldClass+0xe464) into 5:0 on map load when it differs from the loaded
  story ("MoveScenario", then `LoadStoryGameData`). The bank therefore follows
  progression, not the map (decompile, HIGH; FFOracle `formats/battles.md`
  § Formations).
- **FFSeraph already matches this.** `FieldStoryRuntime::loadMap` calls
  `loadStoryData(*banks.story)`, which sets `banks.messageBank` (5:0) from
  `banks.story` (5:3) when the scenario changes, and battles pass
  `banks.variable(5,0)` to `applyBattleService`. No code change is requested.
- What this means for the site table: its `bank` field (pack group) fits the
  runtime bank on 929 of 946 maps whose references constrain it. The other 17
  (mostly pack 0:5, plus `12:4:2000`, `14:1:1424`, `14:1:1426`, `14:2:1440`,
  `9:4:830`, `7:2:340`, `9:3:731`, `6:2:1125`, `14:1:1101`) only fit
  another bank. When FFSeraph reaches one of them, the battle's formation comes
  from whatever scenario is active then. Formation 158's `0:5:2625` site fits no
  single bank (best banks 0, 4, 5 cover 7 of its 8 formations); its `8:3:1140`
  site fits pack bank 8.
- 43 maps carry encounter areas with header encounter ratio 0. Common event 262
  reads that ratio, so those areas never roll unless a script changes it.

Per-map details: FFArchitect `tools/decode_census.py` (local output).
