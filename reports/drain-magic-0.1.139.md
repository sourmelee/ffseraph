# Drain and Osmose — 0.1.139

Started clean at `460d154c5ad8efc70b62a124df6471a4758def94` (0.1.138).
No newer upstream code or fixtures are adopted. Binary, decompile, copied
harness, exact source commits, assets, records and fixture hashes are frozen
in the native report, original capture, source review and manifest.

## Original behavior

Pure Black-magic HP/MP drain records now pass their bounded family gate.
Run the original damage math, reverse donor/recipient for undead targets,
limit negative deltas to current plus delayed resources, apply donor then
recipient pending deltas and preserve result/draw flags. HP uses its native
cap; MP deliberately clamps pending HP C8 instead of pending MP D0. Preserve
self-target aliasing and source 630 draw suppression. Other modes, formulas,
statuses and scripts stay bounded. Existing reflection and effect owners
are reused. Retail Drain 34 costs 15 and flags 0x0203 make it reflectable;
Osmose 37 costs 1 and flags 0x0002 make it unreflectable.

Both spells use EFD entry 25, 50 frames, their actual variants and separate
target palettes. The existing nested 279 interpreter is reused. Actual retail
probes produce pixels, execute all 50 frames and restore resource ownership.
No graphics owner is replaced and no original GPU parity is claimed.

## Original capture and actual commands

Preserve the unchanged 138 library, all 110 headers and the frozen 138 helper
before implementation. Actual casts to Nacht each stop at the old family
gate with MP 111 before payment. Complete old failures verify before their
successful prefixes are reconstructed; altered states reject. Captured bytes
are never resaved. Library, header/helper, driver and command hashes verify;
source comparison permits only recorded CRLF/LF normalization. The unchanged
record-capture command wrote its compile log to the inherited ignored build
path utility-records-build-138.log; the actual drain_records_139.cpp output is
archived as drain-records-build-139.log. The frozen command retains its exact
original bytes and the earlier committed138 log remains unchanged.

| Spell | Frame | Successful prefix state | Original failed state |
| --- | ---: | ---: | ---: |
| 34 | 7674 | 11985846836017438132 | 9136872681635057085 |
| 37 | 7665 | 11716448135167453251 | 7147425861773351188 |

Both are Map 1/generation 14. Each resumed cast pays exactly once. Real Fire
lowers Sol from 1010 to 906 HP, and Drain restores him to 1010 while reducing
Nacht's HP. Haste spends MP, then Osmose raises Sol from 95 to 104 after paying
one and drains Nacht from 91 to 81. The first enemy Osmose drains the Goblin's
actual 2 MP to 0, with caster 104 to 105 after cost. A second cast returns no MP
and pays one, 105 to 104. Enemy Drain then restores HP and removes available
enemy HP. Victory/results handoff is 9700; controllable field is 9716, Map 1/gen 15.

The first smoke test incorrectly assumed the Goblin already had zero MP.
Its native transfer correctly restored MP. The test now uses real Osmose
commands to deplete that pool before checking zero; no runtime or native
expectation was changed for that assumption. Both logs are retained, and
the final successful smoke files match the complete replay files exactly.
No live HP/status/RNG/stock/command injection or real-slot writes.

## Verification

All 214 Release CTest targets pass (0 failures, 1721.22s, eight workers).
New fixtures compare 4,224 original ARM calls, zero NULL hits, and regenerate
byte-identically. All 39 saved files are read/checksummed; all 22 distinct
complete files are fully replayed. The 211-spell survey now has 43 admitted
player IDs and 168 family boundaries; actual menus expose 111. Five inspected
renders match fully replayed checkpoint bytes.

Native breakdown: 512 raw-math, 512 HP-drain, 512 MP-drain and 512 full target-
damage calls; 896 cast, 768 use and 512 effect phases. Complete normalized
images, RNG and ordered service requests are compared. Both actor partitions,
undead reversal, self-target aliasing, resource exhaustion, pending deltas,
high-cap HP, draw suppression and reflection are isolated original inputs.
External effects/activation/wait services are recorded and checked through
existing runtime owners and the live route. Native inputs are not PC goldens.

All 39 saved files are read/checksummed, with 22 globally distinct complete
files fully replayed. Only byte-identical entire files within each session
are deduplicated; no partial-file/journal truncation is used. All five inspected
renders match fully replayed bytes. HP, MP, group, shared, status and utility
compatibility checks also pass. The earlier mutable HP preflight test selects
its retained old family boundary for the newly owned drain flag; old expected
states and all frozen fixtures remain unchanged.

All 1,593 earlier artifacts / 30 manifests and all four real saves remain exact.
Slot 3 remains runtime 128/frame 13360/Map 1/gen 19/state 3246270881843632667 and
loads read-only in the updated desktop build. Slot 4 remains the level 30
Sol/Nacht lab. No save-format change and no push.

## Source review, limits and next work

Gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` (0.13.0), presentation
`c0cc6681b255aace4c8695688b418df374d21897` (0.19.0) and menu
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` stay exact. Reviewed Oracle 0.32.0
`f2b061fcabb7b15fe212040406983e415ed1e5f7` has no relevant battle-module
correction relative to gameplay. Its Memorandom correction and the 22-byte
event 0x96 SetScreenFilter/camera/backdrop/screen work remain separate review-
only opportunities. Smith's reviewed commit is
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc`. Oracle was already dirty;
only immutable blobs and the pinned binary/private harness are consumed.
Neither sibling is written and no newer update is adopted.

Live tests cover ordinary party/enemy transfers and empty resources. Native
isolated cases cover undead reversal, self-targeting and reflected drain
phases; no live undead/reflected-Drain encounter is claimed. Ordinary non-
drain MP damage, set-HP/MP modes, remaining formulas, mixed families,
Runic/refunds, field-magic activation, general Auto-battle, Memorandom and
known story stops remain explicit. The player chooses the next batch:
remaining damage formulas starting with Tornado, separately pinned field
presentation/story, or Memorandom.
