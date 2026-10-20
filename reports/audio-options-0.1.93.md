# FFSeraph 0.1.93 — smooth music loading and soundtrack options

Validated 2026-10-20. Started at clean HEAD
`b7b286440f7ca342dc9fc6f40087efe96dffed8d` (0.1.92). The user selected both
background music loading and soundtrack options. The local commit containing
this report is titled `Load music in the background and add saved soundtrack options`.
Resolve with `git log -1 --format=%H -- reports/audio-options-0.1.93.md`.

## Result and scope

A single cancellable worker reads/decodes music; the preview thread only queues
requests and accepts ready PCM. Current music continues through a cold load.
Newer requests/stops supersede old work; cancelled results cannot start later.
The worker never touches gameplay or voices. All gain/status/output handoff
remains on the caller thread. The 96-MiB LRU budget includes allocated PCM
capacity, with active/in-flight buffers owned separately. Oversized handoffs
bypass the cache. Eviction preserves live PCM. Low-priority prefetch warms the
current track's other version. Close/restart cancels between bounded decoder
blocks; an OS file read still follows normal filesystem completion.

F3 opens saved audio settings: Left/Right Original/Chiptune, +/- volume, M mute,
Enter/F3/Esc return. Gameplay holds while music continues unless already paused
or stopped. Preferences save atomically beside the executable in opening-audio.cfg.
Missing/invalid/unknown versions use safe defaults. Save failures report separately.
Original game saves, configuration banks and name-entry text remain untouched.

44 Original and 42 Chiptune BGM files are present. IDs 27/43 fall back to Original;
effects keep bank 2. An available changed version restarts when ready at current
gain. Reversing a pending choice or choosing the same fallback preserves position.
Snapshots ignore saved preferences, default silent, and accept --soundtrack and
--show-audio-options for deterministic inspection. The native fade clock and
existing 33-ms preview cadence remain unchanged. Effects keep their existing cache.
[Detailed controls, ownership and limits](../docs/AUDIO.md).

## Authority and pins

Gameplay remains 0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96; presentation
remains 0.19.0/c0cc6681b255aace4c8695688b418df374d21897. No newer model or moving
sibling tree is consumed. FFOracle/FFSmith and original expected outputs remain
unchanged. Registered native 2635/0/1402, field 1033/0/3172 across 18 transports,
350 separate effects, presentation 200/0/400 and all 150 whole actions pending
remain unchanged. Local audio checks do not promote whole-vector families.

Original source: SoundCtrl::Play (decompile 177026; snd/sndc fallback at 177087)
and IsPaymentItemEnable (143971), which returns 1 in this pinned binary. The PC
preference introduces no account/purchase service or new gameplay acknowledgment.
The unchanged official stb_vorbis 1.22 source/license remains at commit
1ee679ca2ef753a528db5ba6801e1067b40481b8, SHA-256
4c7cb2ff1f7011e9d67950446b7eb9ca044f2e464d76bfbb0b84dd2e23e65636.

All previous input/source hashes and all 261 original asset hashes verify against
[0.1.92's manifest](audio-fixtures.json). The new
[input/artifact manifest](audio-options-fixtures.json) pins that receipt, source
authority, unchanged fade fixture/decoder and new executable/capture/device logs.

## Validation

- Final Release build passed: build/audio-options-final-compile-0.1.93.log.
- Final full CTest: **96/96 passed**, zero failures, **142.97 seconds**.
  Summary: build/audio-options-final-ctest-0.1.93.log; details:
  build/audio-options-final-detail-0.1.93.log.
- First full run: 96/96 passed, zero failures, 156.63 seconds. Final cache review
  added allocation-capacity accounting plus a spare-capacity regression; the full
  suite is rerun after this correction.
- Worker checks: nonblocking caller with gated decode, actual worker thread,
  latest-request priority, stale returned data discarded after cancellation,
  LRU budget/cache hits/prefetch, shared PCM lifetime through eviction, oversized
  handoff and cancellation on shutdown. Output doubles reject worker-thread calls.
- Runtime checks: current source survives loads; handoff cannot cause a false
  same-track restart; rapid reversal/identical fallback; stop/fade cancellation;
  preserved gain/fade clock; failed-load reporting with old playback retained;
  responsive mute/volume controls during loading.
- Settings checks: defaults, round trip, atomic replacement, malformed values
  and unsupported version. Tests use a separate build-local file.
- Four complete cancellable PCM outputs equal the previous full decoder exactly:
  Original/Chiptune IDs 1 and 31, including rate, channels and all samples.
- All 261 existing Ogg decode checks and all 512 original ARM fade records pass
  with unchanged expectations.
- Four actual story corridors (two routes × two soundtracks) compare gameplay
  every tick against silent runs: clocks/map/generation, battle words, members,
  party/actors, lifecycle count and RNG. PCM filenames match the selected style.
  Accelerated inspection can coalesce intermediate music requests.
- Final Windows check: cold submission **19 microseconds** on this run; both
  variants process PCM, current output survives a pending switch, switching back
  hits cache, and stop cancels output. Warm cached capacity **64,570,072 bytes**,
  within 96 MiB. build/audio-options-final-device-0.1.93.log. This observation is
  not a universal device/filesystem latency guarantee.
- Final Chiptune preview exits 0 at the exact retained Map 1 boundary with no
  audio/settings error: build/audio-options-preview-0.1.93.log and copied
  build/audio-options-stop-0.1.93.txt. Capture: build/audio-options-map1-0.1.93.png.
- F3 panel visually inspected: build/audio-options-panel-0.1.93.png. Text and
  controls fit; snapshot preferences are temporary.
- Frozen input hashes and whitespace are checked before local commit.

## Retained story and next choices

```text
Counter 7852 / established 8212
Map 1 / generation 12 / common 267 / block 32 / payload 7882 / opcode 0x3d
3d00020b00000004000000040609000000070000000800060022
Field reference target 11 requires an unimplemented service at event 267 block 32 offset 7882
```

GetSceneEffectActive remains unsupported. The pending view change (0 to 1) and
original black visual fade remain deferred. Party [0,6,-1,7,-1,-1,-1,-1], Sol
HP 71/MP 21 and result/RNG 0x100/230 or 0x200/144 survive. Audio settings do not
execute gameplay frames or bypass a boundary.

This remains full-buffer background decoding, not Android streaming/mixing
parity. Cold music can begin after a short delay; changed variants restart the
track when ready. Wider audio/gameplay services, saves, 3D presentation and later
story remain open. Recommend returning to the reached scene-effect query;
audio streaming or broader configuration are alternatives. Present choices before
the next implementation; one verified local commit, never push.
[GitHub Desktop description](commit-0.1.93.txt).
