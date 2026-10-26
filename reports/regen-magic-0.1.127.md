# FFSeraph 0.1.127 — Regen and periodic battle updates

Started clean at `35342a9d2270a2c873e7105db417997e3058fe33` (0.1.126),
2026-10-26. Regen 17 now completes its original casting, black-background
prelude, effect 77, target palette, timed application and healing lifecycle in
the separate Sol/Nacht lab. Its actual record costs 12 MP and requests 32 ticks.
Normal story and all actual save slots are preserved.

## Verified behavior

- Native timed immunity, queued duration scaling and reapplication semantics
  are retained. First application initializes the countdown; reapplication
  replaces the count without restarting that countdown. Each native healing
  tick queues max(1, maxHP/64), requests original bank 0/entry 3 numbers and
  consumes one tick. The final tick heals before clearing Regen.
- Existing damage/reflection work applies and caps actual HP. Native interval
  order, including simultaneous poison overwriting queued Regen, is retained.
  The caller returns before ATB whenever healing is queued.
- Regen's red pulse uses native strength 96, duration 6 and priority over the
  owned speed/defense colors. The existing bottom HUD reads the actual Regen
  bit/count. Final palette restoration follows the original waiting lifecycle.
- Periodic HP/MP updates own native signed word arithmetic, minimum changes,
  caps, timer reloads and critical-display callbacks. HP loss requiring native
  death handling, invalid side identities, field-element expiry and other
  statuses retain explicit boundaries before mutation. Live song activation is
  a separate unsupported spell family; numeric interval checks do not claim it.
- The old 0.1.126 Regen stop at frame 7652, Map 1, generation 14, MP 111 is
  captured with a preserved, hashed baseline library. Loading verifies failed
  state 16852470729521234429 before rebuilding independent prefix
  6863364962437724560. Altered states reject. Migration is restricted to the
  newly owned spell 17 boundary.
- Two real UI routes resume that stop and separately create an actual surviving
  injury with Fire before casting Regen. Each completes 32 healing queues and
  32 original number effects, observes actual HP gains and reaches full expiry.
  Normal route return/expiry: 7768/10018; injured route: 8008/10291. Actual HP
  healing observed is 19 and 142 respectively, with normal max-HP capping.
  All 17 saved before/effect/palette/healing/return/expiry states replay fully.
- The broader 211-spell survey admits 22 player IDs and retains 189 explicit
  boundaries; actual default menus expose 111 records. Its earlier six live
  representatives, 21 checkpoints and 15 distinct full replays still pass.
  No live HP/MP/RNG/action/formation/status data is injected.

## Validation

All 157 unique Release CTest targets pass, zero failures, 940.85s with
four workers. Complete Release builds and focused dependency guards pass.
Earlier native spell/timer/palette outputs, save migrations, battle results,
field return, walking, menus, audio and presentation regressions pass.

| New original ARM evidence | Calls | Output compared |
| --- | ---: | --- |
| Regen queue/actions | 602 | 90 queues, 192 cast, 192 use, 128 effect; full normalized battle images, RNG and ordered services |
| Regen/periodic interval | 496 | 96 setters, 144 pending-heal timers, 256 complete intervals; full images and ordered wait-animation requests |
| Regen palettes | 4,752 | 144 profiles; 8,352 complete controller/texture frame states, 288 actor images and 288 restored states |

All 5,850 invocations have zero NULL hits. All three fixtures/reports regenerate
byte-identically. Callback seams and normalized pointer identities are explicit;
expected numeric output comes only from the pinned original binary. There is no
whole GPU/widget parity claim. Actual runtime renders are visually inspected;
integer nearest-neighbor scaling remains intact. All four actual saves and all
606 previous frozen artifacts/18 manifests match their starting hashes.

## Pins and next scope

Gameplay 0.13.0: `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`.
Presentation 0.19.0: `c0cc6681b255aace4c8695688b418df374d21897`.
Menus: `b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b`.
Oracle: `3b798b8beb6b3d5b587182600a2aa6cb926a14e8`.
Smith: `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`.
Twelve immutable source blobs confirm relevant Android code unchanged since the
gameplay pin; only Mobile document additions differ. Both siblings remain clean
and untouched. No newer update is adopted. Binary/decompile/harness/exporter
hashes are recorded in the new evidence.

New fixture SHA-256:

- Regen actions: `d97b3df181d8ae833ec3c6fdcf276f1198cd9536f2d323056a0421014177c7c0`.
- Intervals: `3bdaa5976922bc80f17b2c2847fde35e32b1dbeb541d71851c8b08200673eb56`.
- Palettes: `d631a2d0e29e5e842680e6b9514178f663161e8555a703af3c668ed483ca17fe`.

Sap, Stop, Doom, periodic HP death, field-element expiry, other timed ailments,
Reflect/Runic/chant refund, scripts/Fusions, shared group/extra/shake effects,
drain/MP/high-cap formulas and item consumption retain their boundaries.
Next reasonable batches are the remaining timed status owners, or Quake/Comet
effect routing. Preserve normal Slot 3 and Slot 4 lab. Local commit only; no push.
See `docs/BATTLE_REGEN.md`, validation/live/survey JSON and the artifact manifest.
