# FFSeraph 0.1.130 — Basic battle ailments and cures

Started clean at `2f1e753ac7e321dc2008b46dc0c8cd8be85a64fe` (0.1.129),
2026-10-26. Silence 5, Poison 28 and Esuna 20 now complete bounded native casting,
effects, status work and return. Two compatible enemy records 374/429 share the
owner; their individual encounters are not claimed as completed. Existing
Poisona 3 retains its archived execution. No newer upstream update was adopted.

## Behavior and live evidence

Basic addition/clear owns Poison/Venom, Blind and Silence. Hit/immunity rules,
source attribution, native queue bits and target order match the original.
Venom takes priority over Poison; native poison timer arithmetic is reused.
Silence clears singing/Runic/chant words. Persistent effect payloads retain a
pre-mutation release boundary. Esuna's retail mask 0x5f7f clears only owned
actual ailments; other removed bits retain their boundary. Basuna's 0x5e00
contains none of the basic bits and remains guarded. The original poison cure
quirk clears both poison bits without resetting countdown words.

Eight real casts pay original MP costs exactly once: Silence 5 MP, Poison 2,
Esuna 15 and Poisona 3. Silence against Nacht returns at 7745; the ready menu
keeps Attack enabled and seals White/Black magic. Esuna returns at 8075 and
restores actual spell rows. The route reaches real victory/results and field
return at 8383. Poison returns at 7765, deals its first native interval loss at
7885, and Poisona returns at 8066. No further poison loss occurs after cure.
The enemy route preserves an actual Poison miss at 7761, then a successful
retry at 8068, Silence at 8356 and Esuna cleanup at 8641. Enemy status changes
0→1→9→0. Failed additions do not receive eligible-target palettes.

Static enemy tints follow original strength 64 and Silence/Blind/Poison priority,
with Stop retaining precedence and cure restoring neutral. The GUI draws the
original sysanm 3 overhead markers using borrowed images. Native busy/visibility
rules, signed clock arithmetic, position truncation, flip and color have direct
original-engine request coverage. Poison/Venom's local flip 7 uses a bounded
raster adapter. Read-only screenshots inspect actual Silence, Poison and enemy
states. No live HP/MP/RNG/status/action/formation is injected. Blind/Venom
coverage is native/isolated, without inventing a learned player spell.

The old129 Silence failed state17253081525968859693 verifies before rebuilding
independent successful prefix10153024035450902404 at frame 7648, Map 1/generation 14,
MP 111. Altered captures reject. Family migration is limited to newly owned IDs
5/20/28/374/429. Earlier generic status stops reproduce their old partial image
first, then migrate only if the first failing actor has a newly owned request.
Unowned/mixed requests retain their stop. Earlier Poisona image contracts stay
on their existing path.

## Verification and preservation

All 173 Release CTest targets pass, zero failures, 1131.33s with four workers.
The new live target fully replays 33 saved files (23 unique checkpoint
states). The broader 211-spell survey admits 29 player IDs and retains 182 family
boundaries; actual default menus still contain 111 entries. Six isolated EFD
asset probes execute original Silence/Poison/Esuna/Poisona effects, raster sample
them and restore object/animation/controller ownership. These probes are
separate from actual player input, native numeric comparisons and full replay.

Four native fixture families compare 5,680 original ARM calls with zero NULL hits:
1024 spell phases, 768 AddStatus/ClsStatus calls, 3,696 palette calls and 192 read-only
status drawing calls. The palette matrix covers 6,496 controller/texture frame
states, 224 actor images and 224 restored states. Drawing compares 127 complete
animation requests; 960 retail raster samples are separate adapter coverage.
All four fixtures regenerate byte-identically. Whole Android GPU pixel parity
is not claimed. Source, asset, exporter and fixture hashes are pinned.

All 778 earlier frozen artifacts/21 manifests and all four actual player slots
match their initial bytes. No player save is written. Normal Slot 3 remains
runtime 0.1.128, frame 13360, Map 1/generation 19, state 3246270881843632667; Slot 4 stays
the separate Sol/Nacht level 30 lab. The original capture, new checkpoints,
validation logs and retail asset/record inventory are frozen in the manifest.

Gameplay0.13.0 commit 35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentation0.19.0 commit c0cc6681b255aace4c8695688b418df374d21897,
menu commit b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b,
Oracle commit 3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and
Smith commit 02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc remain fixed.
Twelve immutable source blobs show relevant Android code unchanged; only Mobile
documentation differs. Both sibling trees stay clean and untouched.

Fixture SHA-256:

- Spell phases: `289e06c0495645687d1d498f6b8f36a8e8b869b2e87876515173ffcb68e80248`.
- Basic status owners: `ee49c5f556c66014c32812ca5cf45cd11e4c941433a6b702d13622069526877e`.
- Palettes: `955c20e0f5251faf4f38a312b26d5f0c17e75250fff7e4d095c722ca773259ec`.
- Overhead draw requests: `0f25cd14085513d0ac0d75ddf991568e4dac65152d9f66235154a3ce2f00e7cb`.

Further ailments, transformations/revival, Reflect/Runic interception/refund,
scripted commands and persistent wait effects retain explicit boundaries.
Recorded story stops at Map 500 automatic movement and Map 600 opcode 2 remain
for a separately chosen milestone. Local commit only; never push.
