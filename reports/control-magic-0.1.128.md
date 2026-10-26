# FFSeraph 0.1.128 — Sap, Stop and Doom

Started clean at `e07ea28335d70fd49f2aa4d599e2f2fa4b4662c5` (0.1.127),
2026-10-26. This bounded battle-status batch runs Bio 36 and Stop 38 through
actual player menu input and complete expiry in the separate Sol/Nacht lab.
Compatible enemy records 334/400/426/485/492 share the owner. Normal story and
all actual player saves are preserved.

## Behavior and verification

- Stop preserves immunity and duration extension, cancels pending commands in
  both native rings and clears owned guard work. It blocks actual ATB/menu
  readiness, consumes450 status passes and restores the gray status palette.
  The real menu route returns at 7794 and expires at 8449, Map 1/generation 14.
- Bio applies original HP damage and Sap. Sap refreshes remaining ticks without
  restarting an existing period, directly subtracts max(1,maxHP/128), refreshes
  critical display and uses the native death owner if lethal. Single/all-party
  routes complete 16/8 ticks and expire at 8170/7987. Each Bio costs 20 MP once;
  Stop costs 11 MP once. All 20 distinct saved checkpoints replay fully.
- Doom preserves its shorter countdown and 99 cap, consumes actual speed and
  pauses under Stop. Its queued duration is never halved for multiple targets.
  Native count 0 becomes death on the next due interval. The shared runtime
  death adapter now supplies actual party model reconstruction. An explicit
  isolated setup on Nacht verifies KO at 7659, HP0, sequence 9 and 47 borrowed
  digit draw requests. This is not a live player-selected Doom route, input
  replay or saved checkpoint. Last Resort 98 still requires BSC 97.
- Bio visual bit3 staggers each target's effect by three frames and gives its
  palette the same delay. Stop's gray static color has priority over Sap/Regen/
  factors. Sap uses original green strength96/duration6. Final status colors
  restore normally; active work enters the fingerprint without changing old
  neutral fingerprints. Actual runtime Stop/Bio renders are inspected.
- The old127 Stop capture at 7667, Map 1/generation 14, MP111 verifies failed state
  17372660423928543550 before rebuilding independently captured prefix
  13633095166594726117. Altered captures reject. Migration is restricted to the
  seven newly owned record IDs.
- The211-spell survey admits24 player IDs and retains187 explicit family
  boundaries; default menus still expose111 records. Its earlier six live
  representatives,21 saved checkpoints and15 distinct full replays pass.
  Live UI routes inject no HP/MP/RNG/action/formation/status data.

## Validation

All 162 distinct Release CTest targets pass across the full suite and corrective
rerun. The initial full run passed 161/162 in 1117.80s, four workers.
The new isolated Doom test requested the guarded default renderer mode; its
harness now requests the existing startupInspection mode. The corrected target
passes 1/1 in238.66s. No production behavior or original expected
output changed for that correction. Both original and corrective detailed logs
are preserved. Complete Release builds and missing-dependency guards pass.

| Original ARM evidence | Calls | Compared output |
| --- | ---: | --- |
| Control spell queues/actions |782|270 queues;192 cast;192 use;128 effect; complete normalized battle images, RNG and ordered services |
| Control setters/intervals |1120|288 setters;576 direct timers;256 complete intervals; both rings, complete images and service order |
| Control palettes |1584|48 profiles;2784 complete controller/texture states;96 actor images and96 restorations |
| Doom digit drawing |192|122 ordered DrawImageEx requests, eight float arguments, flip/color/priority and unchanged battle image |

All 3,678 original invocations have zero NULL hits. Four fixtures and reports
regenerate byte-identically. Death is a record-only seam in the numeric interval
fixture; the separately labeled runtime adapter verifies real party KO. Source
identity, pointer normalization and all callback seams are explicit. No whole
GPU/widget parity claim is made. Integer nearest-neighbor scaling is preserved.
All 658 prior frozen artifacts/19 manifests match their starting hashes.
Slots1/2/4 also match. Slot 3 advanced externally during verification; its newer
0.1.128 save at frame 13360, Map 1/generation 19, state 3246270881843632667 is
preserved and fully replayed from an isolated read-only copy. No player save
is written, restored or downgraded by this milestone. Exact before/after hashes
are recorded in the preservation audit.

## Pins and retained scope

Gameplay0.13.0: `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
Presentation0.19.0: `c0cc6681b255aace4c8695688b418df374d21897`.
Menus: `b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Oracle: `3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith: `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Twelve immutable source blobs confirm relevant Android code unchanged since the
gameplay pin; only Mobile documentation differs. Siblings remain clean and
untouched. No newer update adopted. Binary/decompile/harness/exporter hashes
are recorded with exact fixture hashes:

- Actions: `c5046c45c8f815f2de2433b67607f8620ae8d6fa2cd51f8961a36fd965519765`.
- Intervals: `73596cf5a26d0cd054a64ba767fcff04be6162468ca2817eeda607f85fa6829c`.
- Palettes: `7440ebb7f375ab27485f929287555965a865760ea10b93cf5164daeead4d2e16`.
- Doom drawing: `d072b2388ad2113d68027a110c7b58dec36839de8baf50c93ae957216627f92a`.

Other timed statuses, automatic bits, Reflect/Runic/chant refund, scripts/Fusions,
shared group/extra/shake effects, drain/MP/high-cap formulas, field-element expiry
and lethal periodic HP changes retain explicit boundaries. Next reasonable
batches are Quake/Comet effect routing or remaining timed status owners.
Preserve normal Slot 3 and the Slot 4 lab. Local commit only; no push.
See docs/BATTLE_CONTROL_STATUS.md, validation/live/survey JSON and manifest.
