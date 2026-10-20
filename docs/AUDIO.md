# Opening preview audio — 0.1.92

The opening preview now plays original music and the two existing sound-effect
channels. Launch **Opening Preview.cmd** as usual. Audio starts at 50% volume:
**M** mutes/unmutes; **+ / −** changes volume in 10% steps. **P** pauses both
simulation and audio, **R** restarts while preserving the selected volume/mute,
and closing releases the voices and sample buffers. The retained unsupported
story boundary pauses audio together with gameplay. Name entry keeps M/+/- as
text rather than intercepting them as audio shortcuts.

Music/effects come from the user's original `Android/proper_obb` Ogg files.
The original `bgm_loop.dat` and `se_setting.dat` tables determine looping. Normal
music uses bank 0; effects use bank 2. Bank 1 jingle assets can be decoded, but
this milestone does not implement any new jingle/menu/gameplay service. Alternate
chiptune configuration and its payment/configuration logic remain outside scope.
The original New Game default is normal music (GameClass+0x1a144 = 0).

## Ownership and timing

`seraph_audio` is a separate PC output library. An attached sound service consumes
the existing music and primary/secondary effect reservations once after each
completed preview tick. Sound effects with the same ID can be explicitly
requested again; consumed requests are not replayed. Same-track BGM requests
preserve position unless restart is forced. Each effect channel replaces only
its own voice; zero stops its channel. Map/field/battle transitions use existing
reservations rather than a new hardcoded soundtrack.

Decoded 16-bit PCM retains its original rate and mono/stereo layout. Windows
XAudio2 owns three independent source voices and a mastering voice; the clip
stays alive until its voice is destroyed. Effect buffers are cached. Music is
decoded when requested and released when replaced. Whole-buffer loops follow
the recovered flags. This PC implementation does not emulate Android's mixer,
streaming/cache machinery, resampler/filtering or device timing sample for sample.
Decoding music currently occurs on the preview thread; streaming/preloading is a
future performance task. The existing 33-ms preview timer remains unchanged.

The native sound fade clock is separate from the field's visual fade and field
wait11. It advances at the audio synchronization point, including while Help
owns the menu. Original mode -1 suspension, signed wrap, mode-1 fade-in,
other-mode fade-out, duration boundaries, exact float arithmetic and deferred
mode-0 stop are retained. At completion, the stop applies on the next sound
update and can be superseded by a new music request. Starting a new BGM cancels
the previous fade. ARM invalid-operation NaNs are explicitly canonicalized for
x86 parity. Unsupported scene-effect/query/gameplay boundaries are not completed.

Mute acts on master gain and does not reset playback. Preview pause suspends the
engine without losing its cursors. Device/decode errors are reported separately
as **Audio unavailable**, with detail in the console/stop report; they do not
replace a gameplay boundary or claim successful output. Missing clips remain
unacknowledged in the sound adapter. No silent substitute asset is synthesized.

Headless gameplay tests keep their existing logical sound owners. Snapshot mode
defaults to audio off; `--audio 1` explicitly enables it, and `--audio 0` disables
interactive output. Existing gameplay/render expectations remain unchanged.

## Evidence and sources

Gameplay authority stays at FFOracle 0.13.0,
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`; presentation at 0.19.0,
`c0cc6681b255aace4c8695688b418df374d21897`. No FFOracle/FFSmith source is adopted
or changed. Original decompile routines: SoundCtrl Init (176338), resource tables
(176389), BGMFadeFunc (176749), SyncUpdate/Update (176825/176878), Play (177026),
ReserveSE/SE2/BGM (177234/177248/177262), plus the global sync point at 129381.

The bundled decoder is **stb_vorbis 1.22**, pinned to official commit
`1ee679ca2ef753a528db5ba6801e1067b40481b8`; its original dual MIT/public-domain
license remains in the source. SHA-256:
`4c7cb2ff1f7011e9d67950446b7eb9ca044f2e464d76bfbb0b84dd2e23e65636`.
[Dependency source and license](../third_party/stb/SOURCE.json).
[XAudio2 buffer contract](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/ns-xaudio2-xaudio2_buffer)
and [voice state contract](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/ns-xaudio2-xaudio2_voice_state)
describe the Windows adapter. SamplesPlayed resets when a one-shot END_OF_STREAM
buffer completes; the device check also observes completion of those buffers.

512 original ARM fade cases compare mode/clock/return, exact float volume bits
and deferred stop fields. All 261 Ogg assets decode. Both actual story schedules
compare audio-enabled and silent executions at every tick: battle words,
member/party/actor state, lifecycle count, clocks and RNG remain identical.
The same Map 1/common 267/block 32/payload 7882 query remains retained at
7852 (Counter) / 8212 (established). The pending black visual fade remains intact.
These local groups do not promote any registered whole-vector family.

[Validation](../reports/audio-0.1.92.md), [asset/fixture hashes](../reports/audio-fixtures.json),
[original fade evidence](../reports/audio-fade-arm.json).
