# Map 1803 campaign verification

The verification used FFSeraph 0.1.221 at
`c5d860bb03a4fee8b687d9634bd339204d37cf0a` and the Mobile launcher
asset tree. No gameplay code changes were needed.

A copy of the Crystal Temple native Save 1 loaded into field control
on Map 1005. The party menu drew before a battle ran in the session.
Its Save command opened the native save request and wrote a fresh
file in the test directory.

## Chapter 1 route

Two independent runs from a copy of native Save 4 on Map 1802 entered
Map 1803 by ordinary walking at frame 168286. The route waited for
ready actors and used Right on the command list. Menu ownership
passed from slot 0 to 3 at frame 168528 and from slot 2 to 1 at
170638. Both runs won formations 18, 217, 216, 216 and 180.

Killer Mantis's ACTION at BSC PC 5129 completed and queued its
attack at frame 172490. Formation 180 reached victory and returned
to Map 1803 at frame 172828. The two native checkpoints have the
same persistent fingerprint, `871217905214772460`, and the same
SHA-256, `1d77428e653a071acf89f9ecbb8e5ae6c8fbddc00c1f4d138cca39bc5067e52ac`.
The resulting checkpoint loaded into field control at layer 1,
tile (23, 12). Continue the ordinary route from there.

## Stop history

Seventeen entries were removed using the existing milestone evidence.
The full intake log is in `build/resume-221/stop-history-before-prune.log`.

| Entries | Verification |
| --- | --- |
| 290 | Battle Orders sweep in 0.1.216 |
| 291 | Burning Slash sweep in 0.1.207 |
| 292 | Bahamut sweep in 0.1.212 |
| 293 | Capoeira sweep in 0.1.208 |
| 298, 299, 300, 323, 332, 333 | 0.1.208 mirror fix and Windows `mirrored_effect_canvas` |
| 310 | Watchbeast archived replay in 0.1.209 |
| 375 | Map 9 chapter gate replay in 0.1.210 |
| 383, 395, 396 | Map 1708 descent and Map 1603 chapter title replays in 0.1.212 |
| 388 | Formation 6 archived replay in 0.1.213 |
| 400 | Slot 14 replay beyond Map 1701 in 0.1.219 |

Entry 331 remains. Its old rolling slot has been reused. The current
technique predicate admits the retail spell 368 payload, but its
formation 5 action still needs end-to-end evidence before pruning.

Four focused Windows tests passed (battle menu, action request, mirrored
effects, party join). All 20 player save files matched their intake
hashes. The copied saves, probe source, logs and resulting checkpoint
are under `build/resume-221`.
