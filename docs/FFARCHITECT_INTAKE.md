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
- Caveat: `bank` is the map's pack group. 114 references name formations
  absent from that bank but present in others, so some packs run under another
  story bank. Treat bank as a candidate until FFOracle decodes the per-map
  story bank.

Two related FFOracle 0.43.2 facts: retail `0x50` packets are **23 bytes** (one
trailing byte `ScriptEncount` never reads; ARM on 1.1.9 and 1.2.0), and
`system_message.msd` §1 is the system-text table (GameClass+0x4de00).

Regenerate with the owner's extract:
`python tools/battle_sites.py <extracted OBB folder> --out battle-sites.json`
in FFArchitect (`--areas` adds the 8,154 random-encounter areas).

## 2. Request: an event-op capability manifest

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
