# Castle Lux → Lux arrival — 2026-11-05

The real retail route advances from the playable Castle Lux courtyard through
the world-map handoff to **Lux, map500**. Its arrival scene reaches a confirmed
generic dialogue-control implementation gap. This is a story evidence and
authority-review milestone; runtime remains **0.1.152** at baseline
`9247be2902171e0bedd83355282da2e84964bba3`.

## Actual route and boundary

The exact source is `npc-wander-next-152.ffs`:13579/map600/generation20/player
23,39. Ordinary keys speak to Wedge, return through the courtyard exit, cross
the world-map entrance and enter town. His current branch is the default gate
denial; this route does not claim castle access. No event/script is dispatched
directly and no actor, flag, party, resource or position is injected. The route
planner reads collision snapshots; movement itself uses the normal keyboard
owner and its native checks.

After256 successful ticks and257 attempted inputs, the route retains:

```text
frame13835 / map500 / generation22 / player33,33
event10 / block15 / payload14792 / opcode0x31 (49)
Unimplemented field opcode 49 at event 10 block 15 at event 10 block 15 offset 14792
```

The preceding state and complete failed state share a frame number. The former
waits for a key; the latter has consumed Enter and reached ResetMessageMode.
Their complete journals/fingerprints differ. The scene has begun and the map
has loaded; playable town control and completion of the arrival scene are not
claimed. The retained map banner is visible in the inspected frames.

An exploratory probe initially supplied a dialogue-confirm boolean without the
Enter key bit. That left the earlier script key wait pending. The final probe
uses the native frontend's Enter mapping (`keys|0x100000`, plus confirm) and
reproduces the actual0x31 boundary. No runtime workaround was needed for input.
The exploratory stall is not classified as an engine defect or RE blocker.

## Integration metrics

- The measured route now reaches **10 distinct maps**, adding500 to
  `[0,1,100,101,200,300,301,400,600]`. Two additional map generations execute.
- **Eight NPC records** show natural automatic-owner state changes:
  map600/event6 and map500/events17,18,19,20,21,22,24. Three show pixel movement;
  there are223 observed actor-changing ticks and47 pixel-changing actor ticks.
  These are observations during the route, not independent full conformance
  packages for every NPC.
- Battle admission remains67 learned IDs/144 bounded, with111 menu entries.
  The previous whole-route battle specimens remain formations1,2,5,150. No new
  battle or natural-magic specimen is claimed here.
- Existing map loading, field handoff, appearance, generic NPC movement, field
  VM and keyboard/key-wait owners execute naturally. The arrival scene is still
  in its synchronous event mode; no new menu/progression subsystem is adopted.

## Authority and diagnosis

Classification: **IMPLEMENTATION GAP**, not NEEDS_RE. Immutable FFOracle
`a966923aae670491b05fa6e6eec4a02ac998b168` already specifies:

- `0x31 ResetMessageMode`: clear field bytes0x5b0/0x5b1 and call the existing
  `SetMessageNextMode(0)` abstraction.
- `0x30 SetSkipMode`: store whether its operand is nonzero in byte0x5b0.
- The newer field-text contract clarifies that byte0x5b0 also suppresses the
  speaker-name window and enables the money window. Treating this as guessed
  fast-forward behavior would miss confirmed presentation behavior.

Twenty upstream ARM-derived vectors (12 reset,8 mode-store) replay successfully
on the pinned executable dialog model. Their frame, field, work and hook
expectations match. These vectors verify opcode-level stores/hooks; the
existing message lifecycle and current text model supply the separate close
and draw contracts. No new original-binary execution is claimed.

The scoped adoption review is:

| Surface | Decision |
|---|---|
| Dialogue control opcode stores/hooks | ADOPT NOW |
| Existing message next-mode/advance lifecycle | ALREADY OWNED; reuse it |
| Speaker/money display gate from the newer text contract | ADOPT NOW as a separately pinned subset |
| Wider presentation machinery | REVIEW ONLY; unrelated to this batch |
| Genuine original uncertainty blocking this boundary | None demonstrated |

Global gameplay/menu/presentation pins remain unchanged. Oracle's dirty
map/tileset work is excluded, and neither sibling repository is modified.

## One next implementation batch

Implement the **generic dialogue/display control family0x30/0x31** through
shared VM, message, map-name and field-text owners. A complete metadata-only
scan of1,679 indexed map records /166,863 command sites finds **387 reset
sites and94 related mode-store sites across296 indexed map records**. Chapter
copies are retained in these site counts; they are neither deduplicated event
bodies nor guaranteed whole-scene unlocks.

This batch outranks unrelated content because it blocks the live Lux arrival
and is reused across hundreds of retail sites. It should touch the field VM
service binding, the persistent control flag/map-name state, existing message
next-mode behavior, the narrow speaker/money presentation gate and named replay
compatibility for this complete old failure. It needs no map/event-ID handler
or broad field-rendering adoption.

Proof should consume the pinned model/vectors, check boolean boundary values,
active and idle reset, reset while paging, correct message-end timing/queue
behavior, unchanged map-name ID/header mirror, speaker/money visibility and
deterministic save/replay. Use this Lux arrival as the deep natural specimen,
then rerun the indexed control-family corpus. Later owners may still bound
individual scenes; no automatic full-scene admission is inferred from a newly
handled opcode. Resume the town story immediately afterward. The known108 NPC
wrap gaps and battle backlog remain separate.

## Reproducibility and preservation

Two independent native runs produce byte-identical complete before/failed
checkpoints and route metadata. Source, preceding state and complete failure
replay with expected fingerprints; a changed final fingerprint rejects.
Read-only before/stop renders use `--tick 0` and are visually inspected. PNGs and
retail-text exploration logs remain in the ignored build directory. Committed
outputs contain input instructions, record IDs, capability labels and evidence;
no retail packets, dialogue transcript or image data are committed.

All **2,980 prior hashes and four real saves** verify. Runtime sources and the
library match the257-test0.1.152 build. Five relevant Release tests pass freshly;
there is no new full-suite run for unchanged runtime/build/test sources.
The unrelated untracked Mobile launcher remains untouched and uncommitted.
Sibling before/after observations record independent external progress honestly.

Build `tools/castle_lux_route_probe.cpp` against the unchanged native library
with MSVC C++17,/O2,/MD and `gdiplus.lib ole32.lib`. Run `run` with assets, source
checkpoint, frozen map-name width metrics, `castle-lux-route-input-152.txt` and
an output directory. `inspect` reads a checkpoint; `census` accepts assets and
an output JSON path. `tools/castle_lux_route_milestone.py` provides preservation,
immutable authority replay, collection and finalization. Keep all old expected
outputs intact; commit this completed milestone locally and never push.

After a later runtime change, reproduce this evidence from this checkout or
with the preserved152 library and exact cached headers. Loading these journals
under a newer runtime is a separate compatibility check.
