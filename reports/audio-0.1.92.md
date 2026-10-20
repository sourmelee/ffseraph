# FFSeraph 0.1.92 — original music and sound effects

Validated 2026-10-20. Starting clean HEAD:
`4f06252878f6735e94c353033fde0b43aad4f332` (0.1.91). The user changed priority to
audio and selected music plus existing sound effects, including looping, fades
and mute. The local commit containing this report is titled
`Add original music and sound effects to the opening preview`.
Resolve it with `git log -1 --format=%H -- reports/audio-0.1.92.md`.

## Result

**Opening Preview.cmd now plays original audio by default.** Music and the two
existing field/battle/menu effect channels follow their real reservations. Music
retains its position on equal non-forced requests; repeated equal sound effects
play again. Original loop flags, music fades, deferred stops and scene-change
requests are connected. The default master volume is 50%. M mutes/unmutes,
+/- changes volume, P pauses the engine with simulation, and R restarts while
preserving volume/mute. Name entry keeps those text characters. Close and restart
release all source voices before freeing their PCM buffers.

The service runs after completed preview ticks, independently of field drawing
and field wait11. Headless tests retain their existing logical state; snapshots
default to no output. `--audio 0|1` controls the adapter explicitly. Audio errors
appear separately from gameplay errors and do not manufacture a decoded clip,
complete a service or replace a retained story boundary.

[Full ownership and timing scope](../docs/AUDIO.md).

## Authority and dependency pins

Gameplay remains FFOracle 0.13.0/
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`; presentation remains 0.19.0/
`c0cc6681b255aace4c8695688b418df374d21897`. No newer FFOracle model, moving
sibling tree or FFSmith source is consumed or modified. All original expected
outputs remain unchanged. Prior input entries verify: 82 field-return, five
party, 15 Help, 17 zoom, 19 member-reference; all 55 frozen gameplay source files
also verify. Historical build artifacts retain their historical hashes; their
executable paths can now contain the new build.

Original SoundCtrl source provides resource tables, reserve/update order, fade
arithmetic and deferred stop behavior. The already frozen 0.13.0 ARM harness
executes the original binary for new evidence. Only the platform sound-manager
and volume output owners are prescribed in those tests; zero NULL accesses.

PC decoding uses official **stb_vorbis 1.22**, commit
`1ee679ca2ef753a528db5ba6801e1067b40481b8`, SHA-256
`4c7cb2ff1f7011e9d67950446b7eb9ca044f2e464d76bfbb0b84dd2e23e65636`.
The original dual MIT/public-domain license is retained in the vendored source.
[Source receipt](../third_party/stb/SOURCE.json).
Windows XAudio2 provides three source voices and a mastering voice. Its system
resampling/output timing is a PC adapter, not claimed Android mixer parity.

[Input manifest](audio-fixtures.json) pins all 261 original Ogg files, both loop
tables, the binary/decompile/helper, fixture/exporter/dependency receipts and the
new executable/capture/device-log artifacts. The 512-case fade fixture hash is
`1ae7584003af9a7807c39811042c876a93594156c0903e1645b1b5cba03e1b08`.

## Validation

| Check | Result |
| --- | --- |
| Release build | Passed; `build/audio-final-compile-0.1.92.log` |
| Complete CTest | **94/94 passed**, zero failures, **141.05 seconds**; `build/audio-ctest-0.1.92.log` |
| Complete CTest detail | `build/audio-ctest-detail-0.1.92.log` |
| Original ARM fade evidence | **512 passed**: mode/clock/return, exact float volume bits and stop flag/kind/ID; zero NULL accesses |
| Original Ogg assets | **261 decoded**, **297,729,136 PCM frames** in total, original rate/mono/stereo retained |
| Ownership/channel tests | Same/forced music, repeated effects, independent voices, loop flags, fade cancellation/deferred-stop replacement, mute/volume/pause, malformed/missing assets and retained source on failed decode pass |
| Audio/silent Counter corridor | Exact gameplay agreement at every tick; frame **7852**, Map 1/generation 12; **24 PCM submissions**, **105 fade updates** |
| Audio/silent established corridor | Exact gameplay agreement at every tick; frame **8212**, Map 1/generation 12; **26 PCM submissions**, **105 fade updates** |
| Real Windows output | Music progressed **18,081 frames**; primary effect **2,959 frames** and secondary **8,576 frames** completed; pause/resume, muted cursor progression, loop wrap and stop pass |
| Actual preview with output enabled | Exit 0, audio available/error-free at frame 7852; `build/audio-preview-0.1.92.log` and copied stop report |
| Desktop capture | `build/audio-map1-0.1.92.png`, visually inspected; volume/control labels fit; original pending black fade remains intact |
| Frozen inputs/whitespace | Verified before local commit |

Windows resets SamplesPlayed at END_OF_STREAM completion, so the two short
effect voices correctly report zero remaining counter and empty buffer queues
after finishing. The device test verifies queued PCM before starting its wait,
then either processed frames or one-shot completion. A muted short loop proves
actual wrapping beyond the submitted frame count. See the
[official voice-state contract](https://learn.microsoft.com/en-us/windows/win32/api/xaudio2/ns-xaudio2-xaudio2_voice_state).
Device log: `build/audio-device-0.1.92.log`.

Original fade edge tests exposed only the platform sign of invalid-operation
NaNs in five cases; the native adapter now canonicalizes those ARM bits without
editing any fixture expectation. Ordinary signed-clock/float behavior remains
the original calculation, including nonstandard modes and negative durations.

## Story and remaining scope

Both schedules request original music IDs **1, 18, 21, 31** and effect IDs
**1, 2, 8, 9, 19, 66**. No soundtrack is keyed to hardcoded story frames. Tests
compare silent and attached-output executions for every simulation tick: frame,
map/generation, all battle words, persistent members, party, field actors, RNG
and lifecycle count remain identical.

Both routes retain the existing unsupported query:

```text
Counter 7852 / established 8212
Map 1 / generation 12 / common 267 / block 32 / payload 7882 / opcode 0x3d
3d00020b00000004000000040609000000070000000800060022
Field reference target 11 requires an unimplemented service at event 267 block 32 offset 7882
```

The pending visual fade and current-0/requested-1 view change remain deferred.
Party, Sol HP 71/MP 21 and battle result/RNG 0x100/230 or 0x200/144 survive.
Audio does not resolve GetSceneEffectActive or advance the stopped event pass.

This milestone uses whole decoded buffers and the existing 33-ms PC preview
cadence. Streaming/preloading, sample-exact Android mixing/resampling, alternate
chiptune/configuration ownership, volume persistence, new jingle/menu services
and wider sound/gameplay coverage remain future work. Loading a music track can
briefly occupy the preview thread. Existing unsupported gameplay boundaries stay
explicit. Registered native **2635/0/1402**, field **1033/0/3172** across 18
transports, 350 separate effects, presentation **200/0/400** and all 150 whole
actions pending remain unchanged. Local audio groups do not promote whole-vector
families or define a game-completion percentage.

## Reproduction

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_audio_tests.exe ../Android/proper_obb tests/fixtures/audio_fade_arm.txt --device
./build/Release/seraph_audio_story_tests.exe ../Android/proper_obb
git diff --check
```

The optional device check emits a short low-volume playback. Ordinary CTest
requires no output device. `tools/export_audio_fade_arm.py` regenerates the
independent ARM evidence from the pinned local binary/harness only.
[GitHub Desktop commit description](commit-0.1.92.txt).
