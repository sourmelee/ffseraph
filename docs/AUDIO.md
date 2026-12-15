# Opening preview audio — 0.1.93

Launch **Opening Preview.cmd**. Music/effects use the saved volume, initially
50%. **M** mutes, **+ / −** adjusts volume, **P** pauses gameplay/audio and **R**
restarts. **F3** opens audio settings: Left/Right selects **Original/Chiptune**;
Enter/F3/Esc returns. The panel holds gameplay while music continues, unless
already paused/stopped. Settings keys do not edit a character name.

Soundtrack, volume and mute save atomically in `opening-audio.cfg` beside the
executable. Missing/invalid/future-version settings use safe defaults. A save
failure reports separately without stopping gameplay. These are portable PC
preferences; original game saves/configuration banks remain unchanged.

There are 44 Original and 42 Chiptune BGM files. IDs **27 and 43** keep their
Original version under Chiptune. Effects always use normal bank 2. Selection
follows the original snd/sndc filename and file-existence fallback. The pinned
binary's IsPaymentItemEnable returns 1; no account/purchase service is introduced.
Original loop flags apply to either soundtrack. Bank-1 jingle files support
selection, but no new jingle/gameplay service is implemented.

## Background loading and ownership

One worker reads and decodes music. The caller queues requests and accepts
immutable ready PCM without waiting. Current music continues until replacement
is ready. Newer requests/stops cancel pending work; stale results cannot play.
A changed available variant restarts the current track at its current gain;
reversing a pending switch or choosing an identical fallback keeps the source.

A 96-MiB LRU cache counts allocated PCM capacity, including spare vector space.
Active voices and the single in-flight/oversized handoff own buffers separately.
Eviction cannot free playing PCM. An oversized clip can be handed off without
entering the cache. Low-priority prefetch warms the current track's alternate
version; actual requests can cancel it. Cancellation is checked between bounded
decoder blocks so close/restart does not wait for a full decode. An ongoing OS
file read still follows normal filesystem completion behavior.

The worker touches neither gameplay nor voices/drawing/preferences. PCM/status
handoff and all output calls remain on the caller thread. Failed music loads
keep current playback and report failure; new requests can retry. Handoff updates
the known BGM ID to prevent false same-track restarts. Pumping ready PCM while
paused advances no gameplay/fade clock. Small effects retain their existing cache.

The pinned stb_vorbis source is unchanged. A cancellable pull-API wrapper matches
four complete Original/Chiptune decoder outputs byte for byte (IDs 1 and 31).
Cold tracks may start shortly after a request; warm variants use cached clips.

## Streamed music (SDL output)

Since 2026-12-14 the SDL output (Linux, and later the SDL ports) plays music
streamed. `openVorbisStreamFile` validates the Ogg, reads its length and loop
tags, and keeps only the compressed bytes; the cache then counts those bytes.
Each voice owns an `AudioStreamCursor` that decodes about 4,096 frames at a
time in the audio callback and seeks with `stb_vorbis_seek` at a loop or jump.
The mixing arithmetic is unchanged.

| Evidence | Result |
| --- | --- |
| `audio_stream_contracts` (synthetic clips) | Every frame equal to the full decode, sequentially, across three loop passes and after 64 random seeks |
| `audio_stream_retail` (all 86 Original and Chiptune music clips) | Same checks, every 7th frame; all equal |
| Longest track, `snd0_43` (567 s) | Peak process memory 141 MiB decoded, 19.6 MiB streamed |

Since 2026-12-15 Windows streams music the same way (below). Effects stay
fully decoded and cached.

## One shared mixer (G3, H5)

Since 2026-12-15 every output is a sink of `AudioMixer` (`src/audio_mixer.h`).
SDL fills its device buffer from `mix()`. XAudio2 plays one 48 kHz stereo
source voice that the mixer refills, three blocks of 1,024 frames ahead.
Console backends will do the same. The mixer owns the three voices (music and
both effect channels), their gains, the master gain, loop wrapping and the
played-frame clock that `framesPlayed` reports.

| Behaviour | Rule | Before |
| --- | --- | --- |
| Clip at 48 kHz | Samples pass through unchanged | Same |
| Other rates (22,050 and 44,100 Hz in the retail data) | Linear interpolation; at a loop end the next sample is the loop start | SDL held each sample (no interpolation); XAudio2 used its own resampler |
| One-shot clip with loop tags | Stops at the loop end; the tail after it never plays | Same on XAudio2; SDL played the tail |
| Many voices | Summed with their gains, times the master gain, clamped to 16 bits | Same |

Confidence MEDIUM for how close this sounds to the Android original: its
resampler is not known. The interpolation and the loop seam are exact by
test. (`audio_mixer_contracts`: passthrough, mono, loop tags, interpolation
across the seam, downsampling, gains and clamping, refused formats, and
streamed mixes identical to decoded mixes for both fixtures.)

Cost on x86-64: 60 s of three looping streamed 44.1 kHz tracks, decoding
included, mix in 0.27 s (0.45% of one core). Handheld timings are still to
be measured on hardware.

## Existing contracts and inspection

Three independent mixer voices retain music and both effect channels, repeated
effects, original loop flags, mute without cursor reset, and pause/close cleanup.
The native fade clock remains separate from visual fade and wait11. Logical
requests are accepted once; readiness cannot retick the clock. All 512 unchanged
ARM cases still verify signed mode/clock/float behavior and deferred stops.
Soundtrack changes retain fade/gain; stops prevent late handoff.

Snapshots ignore saved preferences and stay silent by default. `--audio 0|1`
selects output; `--soundtrack original|chiptune` selects a deterministic variant;
`--show-audio-options 1` shows the panel. Snapshot options are temporary and do
not read/write user preferences. The existing 33-ms preview cadence is unchanged.

Gameplay stays at 0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96; presentation
at 0.19.0/c0cc6681b255aace4c8695688b418df374d21897. Decoder 1.22 stays pinned to
1ee679ca2ef753a528db5ba6801e1067b40481b8, with source SHA-256
4c7cb2ff1f7011e9d67950446b7eb9ca044f2e464d76bfbb0b84dd2e23e65636 and its
original dual license. FFOracle/FFSmith and existing fixture expectations remain
unchanged. Source: SoundCtrl::Play (decompile 177026, fallback 177087),
IsPaymentItemEnable (143971), and prior reserve/update/fade evidence in
[0.1.92](../reports/audio-0.1.92.md).

Both real routes with both soundtracks retain identical gameplay and the query
at 7852/8212, Map 1/common 267/block 32/payload 7882. No whole-vector family is
promoted. [Validation](../reports/audio-options-0.1.93.md),
[input/artifact hashes](../reports/audio-options-fixtures.json).
