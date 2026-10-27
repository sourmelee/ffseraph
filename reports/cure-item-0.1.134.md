# Common battle status cures — 0.1.134

Started clean at `c94e70970e92da351656f910127d6b6c3efc0ab9` (0.1.133).
Five common battle items are newly owned. No newer upstream update was adopted.

## Result and scope

| Item | Raw ID | Magic effect | Native clear mask |
|---|---:|---:|---:|
| Echo Grass | 430 | 309 | 0x0008 |
| Eye Drops | 431 | 310 | 0x0004 |
| Antidote | 432 | 311 | 0x0003 |
| Sacred Candle | 433 | 312 | 0x4000 |
| Remedy | 434 | 313 | 0xdf7f, signed to 0xffffdf7f |

The item owner keeps raw IDs until the original mapping stage, consumes once,
spends no caster MP, performs the native item pose, plays retail EFD 26 and
restores target palettes. Healthy targets still consume once. Existing stock,
command, equipped-item, playback/enemy and unavailable-stock branches remain.
Curse removal is new; basic ailments and Sleep/Paralysis reuse independently
verified owners. Original ClsStatus order, command/ready-ring cleanup and timers
are retained. Basuna/Esuna can use the same newly owned Curse removal.

A signed request is intersected with actual status before dispatch. Only
removed bits within 0x580f are owned by this cure helper. Actual Stone,
Mini/Frog, Confuse/Berserk or other unowned bits keep a boundary before any
partial removal. Golden Needle, Maiden's Kiss and Mallet are not admitted.
Curse addition and pre-cure status presentation are not implemented here.
No new persistent state or fingerprint fields are introduced.

## Real inputs, adapters and compatibility

Nacht's real Silence is cured by Echo Grass at 7980, stock 99→98, Sol MP 106
unchanged. Another real Silence is cured by Remedy at 8569. A real Poison cast
is cured by Antidote at 9136. An enemy physical hit wakes the first Sleep target
before Remedy arrives; that valid empty use is retained at 9745. A second real
Sleep/cure attempt removes Sleep at 10342. Healthy Eye Drops, Sacred Candle
and Antidote return at 10579, 10888 and 11165. Eight uses consume one item each
without spending caster MP; four real spell casts retain their actual MP costs.
No HP/MP/status/RNG/action/inventory state is injected into these routes.

Nacht completes an actual physical attack. Victory/results hand off to game
mode 3 at 11470, Map 1/generation 14, while field resources are restoring.
A supplementary driver uses 16 neutral inputs and reaches the fully restored,
controllable field at 11486, Map 1/generation 15. That final checkpoint fully
replays; its inspected render shows the field and player. The two lifecycle
points are distinguished in the evidence rather than calling the black
handoff frame a completed visible field.

Three separate isolated adapters cover meaningful Eye Drops/Blind, Sacred
Candle/Curse and mixed Remedy removals. Existing Blind/incapacitation/poison
pending additions use actual runtime reflection; the Curse bit is explicitly
seeded. Then actual item selection, stock mutation, effects and clearing run.
These adapters emit no saved checkpoints and make no saved-input replay or
player-selected Blind/Curse infliction/presentation claim. Their frame/stock/
status evidence is recorded separately from the real routes.

The unchanged old 133 core and matching header/helper independently captured
the real Echo Grass failure 12769923082844876065. Its complete failed image
verifies before rebuilding prefix 6154120735561392782 at 7892, Map 1/generation
14, MP 106, stock 99. The preserved library/header/helper/driver/command hashes
are recorded. Altered checkpoints reject. Migration admits only the exact
owned item context or first owned actual Curse-clear request after old-state
verification; mixed/unowned removals retain their failure.

## Verification

All 190 Release CTest targets pass: zero failures, 2292.12s with four workers.
The new live target fully replays 49 saved files. One additional complete
replay proves field restoration; total 50 files / 27 unique checkpoint
states. The wider 211-spell survey stays at 33 admitted player IDs and 178
explicit family boundaries; real default menus expose 111 spell records.
The five item contexts are recorded separately from learned spell admission.

Original ARM fixtures compare 1,088 item action phases (448 cast, 384 use,
256 effect) and 512 ClsStatus calls. Comparisons include complete normalized
battle images, RNG, ordered inventory/effect requests, command/ready-ring
cleanup, signed cure masks and actual-bit intersection. Zero NULL hits; both
fixtures regenerate byte-identically. The action fixture records AddItem
requests, rather than claiming another native inventory comparison. Actual
stock mutation reuses the independently verified AddItem owner and is tested
by real item uses and full input replays.

Five retail effect probes execute EFD 26, sample visible pixels and release
all owners. Actual Echo Grass effect, successful Sleep-cure return and final
field renders were inspected; source bytes match fully replayed checkpoints.
No Android GPU parity is claimed.

## Exact references and preservation

Runtime gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96`, presentation
`c0cc6681b255aace4c8695688b418df374d21897` and menus
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` remain pinned.
Oracle 0.32.0 `f2b061fcabb7b15fe212040406983e415ed1e5f7` was clean at start
and reviewed only through exact committed blobs. Its five relevant Android
battle modules remain byte-identical to gameplay 0.13.0. Its correction makes
event 0x96 SetScreenFilter a 22-byte packet; its camera/backdrop/fade/wipe/
filter/encounter/frame and GL effect contracts remain future field-presentation
opportunities. Exact review fixture/blob hashes are recorded; none is imported.
Smith `02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` stays clean. Neither sibling
repository is modified. Native binary, decompile, harness, boot data, retail
record, effect asset, exporter and fixture hashes are recorded.

All 1,063 older frozen artifacts and 25 exact manifests are preserved, including
raw Git object verification. All four actual player slots are unchanged.
Normal Slot 3 remains runtime 0.1.128, frame 13360, Map 1/generation 19, state
3246270881843632667. Slot 4 remains the separate Sol/Nacht level 30 lab.
Friendly physical target mode 0, enemy resurrection action 22, unowned item/
spell families and known field/story stops remain separate.

Next choices: Stone/Mini/Frog cure/model restoration, Confuse/Berserk and
command behavior, or separately pinned 0.32.0 field presentation toward story
progression. Local commit only; no push.
