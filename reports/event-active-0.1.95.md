# FFSeraph 0.1.95 — actual event-state query and Map1 control handoff

Validated 2026-10-20. Started at clean HEAD
`346eb8381a4e3fdc9eb547e4a115884bee3174d3` (0.1.94). The user selected continuing
the reached actor-state query. The local commit containing this report is titled
`Resolve live event-state queries and reach Map1 player control`.
Resolve with `git log -1 --format=%H -- reports/event-active-0.1.95.md`.

## Result

GetReferenceEvent(_,0,4) now uses the actual appearance, event-stack, actor and
trigger owners. It preserves absent/idle/moving/just-ended/running results0..4,
the original signed comparisons and evaluation order. The player uses its own
actor/trigger path. NPC completion uses the actor's slot word. Known signed -1
is literal; missing IDs/owners and the original unsafe exhausted scan retain
explicit boundaries. No unrelated reference service is acknowledged.

The current event record is popped in the original MoveEventScript. Native
queries exclude that executing top record but retain callers/other roots and
waiting records. External eventActive behavior used by motors is unchanged.
The trigger owner belongs to the current pass and clears on map release.
Copied banks retain the live provider but supply their own appearance flags.

Both actual New Game routes preserve the earlier battle, reload, heal, joins,
Help, member/item and scene-effect checkpoints. At7865/8225 the exact former
packet `3d01020600010000000000040609000000020000000000010034` executes at
Map1/generation12/common267/block49/payload8117. It scans events1..5, each
returning0 from its actual appearance condition, and the script returns.

At **7866 Counter / 8226 established**, Map1 is in mode0x20000, fade0, view1,
minimap110, with zero live event roots and no retained script/service boundary.
An ordinary Right key (0x40000), added after that completed frame, reaches the
existing exact boundary: **`Live player input movement is not integrated`**.
This stop is a field-input service gap, not another unsupported script packet.
Walking has not been implemented or bypassed. Snapshot --right-tick reproduces
the real input; interactive arrow keys use their existing path.

Last load remains [1,0,66,84,1,0], player125/layer0/cell66,84/direction1,
party [0,6,-1,7,-1,-1,-1,-1], Sol HP71/MP21. Battle result/RNG remain
0x100/230 (Counter) and 0x200/144 (established). Retry preserves exact stop,
frame, party, member images, battle words, lifecycle and RNG. The old exact
actor packet/checkpoint is asserted inside the live provider before continuing.

## Original evidence and scope

GetEventActiveState is at decompile112602, CheckEventActive at124891 and
GetReferenceEvent at122063. Original binary/decompile SHA-256 remain:

```text
libjniproxy.so
4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e
libjniproxy_c.c
9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12
frozen 0.13.0 arm_harness.py
8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104
```

The exact new fixture/exporter hashes are in [ARM metadata](event-active-arm.json)
and the [input/artifact manifest](event-active-fixtures.json). 512 separate ARM
cases execute the leaf and wrapper, 1,024 calls. Event ID/table lookup, appearance
flags and stack activity execute natively. All five return values are covered,
including local/common/player/literal signed IDs, signed elapsed/duration edges
and trigger identity. Zero services are stubbed; zero NULL accesses or complete
synthetic heap mutations occur. Native scheduler tests verify current-record
exclusion, retained callers/other roots, suspension, trigger lifetime and release.

The frozen0.13.0 event_refs.py contract is read unchanged. No full mixed evref
family is replayed/promoted by these separate new ARM records, and no original
expected fixture output is changed. Gameplay remains0.13.0 at
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`; presentation remains0.19.0 at
`c0cc6681b255aace4c8695688b418df374d21897`. No newer FFOracle intake; the prior
committed development audit in [0.1.89](help-dialog-0.1.89.md) remains recorded.
FFOracle/FFSmith were not modified or used as moving working-tree authority.

All earlier immutable return/party/Help/zoom/member/audio/scene-effect inputs,
all261 retail audio files and all55 frozen gameplay source files are rehashed.
The previous scene-effect executable/artifact pins matched before rebuilding;
historical executable hashes are not compared against the new version.

## Validation and continuation

Release and all **98 CTest targets pass**, zero failures, **167.38 seconds**; elapsed time and exact
build/test/capture hashes are recorded in the manifest. Both routes with both
soundtracks match silent gameplay every tick through the actual Right-key gap.
No decoder, loading, audio preference or native fade contract changes.
The preview capture is visually inspected at the same Map1 input stop.

Registered native2635/0/1402, field1033/0/3172 across18 transports, 350 separate
effects, presentation200/0/400 and all150 whole actions pending remain unchanged.

Recommended next: integrate actual player walking with existing control,
collision/motor and camera contracts, then follow the story's real destination.
World-map presentation/minimap or menu/configuration work are alternatives.
Let the user choose first. One verified local milestone commit; never push.
[GitHub Desktop description](commit-0.1.95.txt).
