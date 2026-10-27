# Battle recovery consumables — 0.1.133

Started clean at `39e4868cc376f2da45895f963a95112b57b4f099` (0.1.132).
Nine compatible battle items now share their original action and eight recovery
effects (297–304). No newer upstream update was adopted.

## Behavior and real inputs

Raw item IDs are preserved until native step1 mapping. A read-only preflight
checks the mapped family before mutation or consumption. The action preserves
command eligibility, stock and equipped-item exceptions, enemy/playback skips,
flag-controlled consumption, original glyph/pose/wait and missing-stock
step 500. Casting spends no MP. Fixed formula 6 handles native HP/MP, element/
undead rules and signed pending values. The MP helper's C8 clamp rather than
D0 clamp is preserved. Elixir sets 9999 HP/999 MP; Megalixir uses the same effect
with its actual party target request. Phoenix Down reuses verified KO clear,
model restoration and ATB ownership. No new persistent state is introduced.

Actual menu inputs use Phoenix Down426, Potion420, Hi-Potion421, X-Potion422,
Ether423, Dry Ether424, Elixir425, Dirty Magazine441 and Megalixir504. Each
stock goes 99→98 once. Phoenix Down revives Nacht from the existing real Comet
KO and returns at 8087 with 111 HP. Potion/Hi-Potion/X-Potion queue 100/500/2000 HP.
Ether queues 50 MP and restores Sol 71→111; full-MP Dry Ether still consumes one
and queues 150 MP. Dirty Magazine's battle effect queues 10 MP. Elixir and
Megalixir queue 9999 HP/999 MP, with Megalixir covering both party members.
Target and list cancellation finish at 10346 with stock and MP unchanged.
The revived Nacht completes an attack; victory/results return to the field
at 10725. No live HP/MP/status/RNG/action/inventory state is injected.

The independent baseline132 failure5930738460993599088 verifies completely
before rebuilding prefix5645238572335102517 at 7987, Map 1/generation 14,
MP 71, stock 99. Library/header/helper/driver/command hashes are recorded.
Altered checkpoints reject. Migration checks the exact stamped failing actor
and mapped family. Unowned weapon/item stops preserve their old partial state.
Other learned/enemy spell contexts do not gain item-only effects.

## Verification

All 186 Release CTest targets pass: zero failures, 1529.59s with four workers.
The new live target fully replays 41 files (22 unique checkpoint states).
The broader 211-spell survey remains 33 admitted player IDs/178 explicit family
boundaries; actual default menus still expose 111 records. The nine new item
contexts are tracked separately from learned spells.

Independent original ARM fixtures execute 1,088 action phases (448 cast, 384 use,
256 effect), comparing complete normalized battle images, RNG and ordered
services. This includes stock/equipped exceptions, command invalidation,
playback/enemy consumption skips, unavailable stock and signed HP/MP queue
edges. AddItem requests are recorded; they are not another native inventory
mutation comparison. Runtime mutation uses the existing independently verified
AddItem owner and is exercised by actual uses and full checkpoint replay.
Zero NULL hits; fixture regeneration is byte-identical. Eight isolated retail
EFD probes sample visible pixels and restore all original effect owners.
Actual Phoenix Down return, Ether HUD and Megalixir party renders were inspected;
their source bytes match full CTest replays. No Android GPU parity is claimed.

## Source, preservation and remaining boundaries

Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96, presentation
c0cc6681b255aace4c8695688b418df374d21897 and menu
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain pinned. Committed Oracle
start3b798b8beb6b3d5b587182600a2aa6cb926a14e8 had external uncommitted work.
During validation Oracle committed 0.32.0 at
f2b061fcabb7b15fe212040406983e415ed1e5f7. That exact commit was reviewed with
new source/fixture blob hashes recorded, without importing or adopting it.
Its correction makes event 0x96 SetScreenFilter a 22-byte packet; its new field
camera/backdrop/fade/wipe/filter/encounter/frame and GL object/effect contracts
are opportunities for a separate presentation batch. Mobile drawing/header
corrections stay separate from Android. The five relevant battle modules are
byte-identical to gameplay 0.13.0. No dirty source was read/imported. Smith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc stays clean. Neither sibling was
modified. Native binary/decompile/harness, boot data, retail record, asset,
exporter and fixture hashes are recorded in the new evidence.

All 986 older frozen artifacts and 24 exact manifests are preserved, including
raw Git object verification. All four actual player slots are unchanged.
Normal Slot 3 remains runtime 0.1.128, frame 13360, Map 1/generation 19,
state 3246270881843632667. Slot 4 remains the separate Sol/Nacht level 30 lab.

Battle cures, raw weapon effects, throw/compound, scripts and unrelated field
item services remain bounded. Dirty Magazine's field service is unchanged.
Friendly physical target mode 0, enemy resurrection action 22 and known field/
story stops remain separate. Next choices are battle status cures, Confuse/
Berserk and command behavior, or separately pinned 0.32.0 field presentation. Local commit only; no push.
