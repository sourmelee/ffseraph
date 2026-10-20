# FFSeraph 0.1.94 — live scene-effect query and Map1 continuation

Validated 2026-10-20. Started at clean HEAD
`1877b50aa3330da11b9328fe77a680f7a6c7833d` (0.1.93). The user selected resuming
the reached scene-effect query. The local commit containing this report is
titled `Connect the live scene-effect query and resume Map1 story`.
Resolve with `git log -1 --format=%H -- reports/scene-effect-0.1.94.md`.

## Result

GetReferenceEtc(_,4,4) now reads the actual scene owners. Its seven-bit result
matches message/selection flags, the original all-sixteen-sentence AND, current
fade state, shake work and signed oblique/zoom timer comparisons. No copied
effect mask, forced return, extra clock tick or generic service acknowledgment
was added. Missing owners and all unrelated Etc leaves retain boundaries.

Both actual New Game routes preserve the former 7852/8212 query checkpoint,
including equipment work31=7, completed member/item loop, exact packet,
current0/requested1 view, zoom3072 and black 12-frame fade. Assertions observe
that checkpoint inside the read-only provider before the existing frame tail.
There are 13 consecutive mask8 queries and then mask0 thirteen frames later.
The original tail completes the fade, commits view1 and loads minimap110.
The preview now shows Map1 through the already existing zoomed raster adapter.
No 3D projection, field-input or minimap-presentation milestone is claimed.

Both routes now stop at:

- Counter frame **7865**; established Attack/cancel frame **8225**.
- Map **1**, generation **12**, common event **267**, block **49**, payload **8117**.
- Opcode **0x3d**, packet `3d01020600010000000000040609000000020000000000010034`.
- Exact reason: `Field event reference requires owned actor/root state: target=1 type=0 index=4 at event 267 block 49 offset 8117`.

This reads actor event1/type0/index4 and remains unsupported. Retrying retains
the exact stop, frame, party, members, battle words, lifecycle and RNG. Last load
is [1,0,66,84,1,0]; player125/layer0/cell66,84/direction1; party
[0,6,-1,7,-1,-1,-1,-1]; Sol HP71/MP21. Battle result/RNG remain 0x100/230
(Counter) and 0x200/144 (established). No extra confirmation or fabricated state
drives either route. All earlier Help/join/reload/battle-return evidence remains.

## Original evidence and authority

Gameplay remains FFOracle0.13.0 at
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`; presentation remains0.19.0 at
`c0cc6681b255aace4c8695688b418df374d21897`. No newer FFOracle intake was adopted;
the committed development audit in [0.1.89](help-dialog-0.1.89.md) remains the
recorded review. FFOracle/FFSmith were not edited or read as mutable authority.

Original decompile GetSceneEffectActive at line110933, IsSentenceActive at115494,
and GetReferenceEtc at122477 agree with the native implementation. SHA-256:

```text
Decomp/Functions/libjniproxy_c.c
9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12
Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so
4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e
Frozen 0.13.0 arm_harness.py
8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104
New field_scene_effect_arm.txt
67649586cb1da3f34be254bfb278abf909fdf13d7a7bb448fc64d512b7bdd631
```

512 separate original ARM cases execute the leaf and Etc wrapper, 1,024 calls;
IsSentenceActive runs natively too. No services are prescribed. Exact returns
match, with zero NULL accesses and zero changes to complete 64-KiB scene images.
All 16 single-empty sentence positions and signed timer edge cases are covered.
[Exporter/evidence metadata](scene-effect-arm.json).

One unchanged frozen subref record compares the original prescribed hook's return,
arity/name/count and zero diagnostics/NULL accesses. Its arbitrary scene_effect=2
is a stub expectation, not a reachable real-mask claim. The complete mixed
subref family remains pending. No original fixture expected output changed.

Previous return/party/Help/zoom/member/audio inputs, all 261 retail audio files,
and all 55 frozen gameplay files were rehashed before implementation. The old
audio-options executable/artifact manifest matched before rebuilding; historical
executable hashes are not compared to the newly built version. Persistent input
pins are rechecked after validation. [Complete pins](scene-effect-fixtures.json).

## Validation

Release build and **97/97 CTest targets pass**, zero failures, **150.37 seconds**. See the pinned
manifest for the full-suite elapsed time and build/test/capture hashes.
The five focused targets also pass (47.19 seconds): original query cases,
both story routes, and both routes with each soundtrack versus silent gameplay.
Audio comparisons retain every frame's clocks, actors, members, party,
battle words, lifecycle and RNG. No decoder, loading, preferences or audio
contract changed. The silent snapshot reaches exactly frame7865 and its
stop report identifies the retail block49 packet. The capture was visually
inspected: actual Map1 terrain/player visible, original fade completed.

Registered native2635/0/1402, field1033/0/3172 across18 transports, 350 separate
effects, presentation200/0/400 and all150 whole actions pending remain unchanged.
The new ARM records and the one query subset are separate evidence only.

## Next choices

1. Recommended: connect event1/type0/index4 to the actual actor/root owner,
   preserving missing-ID and indirect-ID behavior, then continue both routes.
2. Improve world-map presentation/input after establishing its original contracts.
3. Return to audio streaming or broader configuration as a separate milestone.

Present these choices before further implementation. One verified milestone per
local commit; never push. [GitHub Desktop description](commit-0.1.94.txt).
