# BGM loop points and shared preview saves in 0.1.179

## BGM

The Windows output previously looped the entire decoded stream from sample
zero. The retail preview Ogg files carry `LOOPSTART` and `LOOPLENGTH` comments.
Both decode paths now carry that interval to Windows playback. Windows plays
from sample zero to the tagged end on the first pass and repeats from the tagged
start. The original flags still select repeating or one-shot playback.

FFOracle's `ffd/containers/obb.py` identifies the two little-endian words at
offsets 8 and 12 in the original `mtxs` header. The Android decompile identifies
their use in `MtxSoundBuffer::LoadData`, `MtxSoundDataReader::SetAdjustCount`
and `MtxSoundManager::UpdateSource`. The reader clips the effective stream
length at the tagged end or decoded EOF, whichever comes first. Reading the
original archives through FFOracle and inspecting the preview Vorbis comments
matched the start and end of all 78 BGM tracks in each asset set.

| BGM ID | Soundtrack | Loop start sample | Exclusive end sample |
| --- | --- | ---: | ---: |
| 1 | Original | 283196 | 5687782 |
| 1 | Chiptune | 1627932 | 6582178 |
| 31 | Original | 315619 | 1704762 |
| 31 | Chiptune | 536828 | 1926004 |

The archive SHA-256 pins are
`32821a2af97dcbf4b5fbe28838c2281091e6d46fa7035907f2fba59e48510778` for
`main.obb` and
`2db20b948e5b95a0ac116517b61f0d3da47a207167334df667420f5ca8f025e1` for
`main_mobile.obb`. The FFOracle container reference is unchanged between
`514291a1fa350101117c08556bb72025ad24a4f1` and `f1740dff76f32ff875a0c5661ce5b8889468129f`.

## Saves

Both launchers already use the same slot directory. The load gate previously
rejected any different full asset fingerprint before trying the journal. The
Opening Preview loader now accepts the stock Android fingerprint
`12678790212838797241` and stock Mobile fingerprint `12911898339405630654` as a
specific pair. It replays against the selected assets and verifies text layout,
frame, map, generation, retained boundary and complete state before replacing
the active game. New saves use the selected asset fingerprint. Strict evidence
tools keep their exact-asset default.

The Win32 title test exercises Android numbered save to Mobile, then saves from
Mobile and uses that checkpoint with Android's Continue Quick Save. A deliberately
changed state fingerprint is rejected while the current session stays active.
The Android Save 7 copy also replays in Mobile at frame 85350 on map 1, generation
88, with the same verified state. All seven player saves match their SHA-256
intake hashes.

Seven focused Release checks pass across the title, checkpoint and capture
contracts and both audio modes. The Windows device test also passes whole-buffer
and tagged sample looping, mute, pause and independent channel stops.
