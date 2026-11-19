# Original field assets and opening route (0.1.18)

Current0.1.19: the readers below are now joined by a bounded native field runtime.
Original map0/event0 executes blocks0->2->3->4; dispatch reaches event1/block0
and stops at the palette-controller service. Read [FIELD_RUNTIME.md](FIELD_RUNTIME.md)
for current banks, calls, waits, source evidence and exact boundary. The rest of
the opening route below remains static evidence; formation150's party is not
established. Historical "next" notes below are superseded by that runtime ledger.

FFSeraph now reads original map archives, the map prefix through its default
spawn, and complete field-event records. These native readers provide the input
for the field interpreter. They do not yet select or execute events.

From the FFSeraph directory, using the existing assets in place:

```powershell
.\build.ps1 -Retail
.\build\Release\ffseraph.exe '..\Android\proper_obb' --inspect-field-map 0
.\build\Release\ffseraph.exe '..\Android\proper_obb' --inspect-field-map 300
.\build\Release\ffseraph.exe '..\Android\proper_obb' --inspect-field-map 10000
```

This command selects scenario 0's map index. It prints map placement metadata,
event headers and raw command bytes, then explicitly stops before execution.
No additional asset copies or configuration are needed. Reproduced outputs are
in `reports/field-map-0.txt`, `field-map-300.txt` and `field-map-10000.txt`.
The source-backed static route is recorded in `reports/opening-event-trace.txt`.

## Reader contracts — high confidence

References use `Decomp/Functions/libjniproxy_c.c` and the supplied ARM64 library.

- `InitMapDataInfo` (149559) reads `mpkh0.dat`. Bytes 4, 5 and 6 select the
  count, map-ID and size integer widths (1, 2 or 4 bytes). Byte 7 is a signed
  pack count. Each pack contains its signed BE count and pairs of signed BE
  map IDs and lengths. Cumulative offsets start at zero within each pack.
- `ReadBuffPackAndHeaderMap` (149899) uses the first matching ID in source order
  and copies the indexed range from `mpk{scenario}_{pack}.dat`. The native
  reader retains duplicate IDs and rejects negative lengths/counts, invalid
  widths, truncated records and cumulative offsets outside the signed range.
- Each map starts with a BE32 offset relative to byte 4. The event count byte
  is at offset +4 and the first header at offset +5. `LoadMap` (98911) and
  `LoadCommonEvent` (96813) read this count as unsigned; ARM64 uses LDRB.
- `LoadMapInfo` (106317) receives the map prefix at byte 4. Width/height are
  signed BE16 at bytes 8/10. Seven environment bytes begin at 18; the unsigned
  layer count is byte 25. All seven-byte layer headers precede tile data.
  An enabled layer has two bytes per cell plus one per cell for each enabled
  attribute plane. Disabled layers have no cell data, even if their other
  flags are set. `RomReadBoolean` normalizes any nonzero byte to true.
- The following six bytes contain unsigned spawn layer, signed BE16 X/Y and
  unsigned direction. `fieldMapStart` stops here; it does not decode later
  map options or produce renderable tile layers. Every read stays before the
  event-count byte, even when the overall chunk has additional data.
- `LoadEventData` (106753) copies a 63-byte header, then reads a **signed BE16**
  command count and unsigned-byte-length command blocks. The native reader
  retains empty blocks and raw header/command bytes, refusing incomplete
  records. Preserving a block is not permission to skip or execute it.
- Event IDs use signed BE16 at header +0. Type/boot bytes at +7/+8 are retained
  without interpreting the remaining appearance conditions. Event offsets in
  the CLI identify the header; `payload_offset` identifies the opcode byte
  after the command's length prefix. The independent static report instead
  records prefix offsets, one byte earlier.
Member appearance is at event-header offset31, with the signed BE16 target
member ID at32-33. It uses live party slots0-4, the control-member position,
and live member count through `FieldBanks::partyReferences`. Empty slots return
-1 and may satisfy native -1 targets. Item appearance remains at offset28 and
timer appearance at offset34; both remain explicit unsupported boundaries.
Story-bank3 Map1000 Event25 is confirmed with member ID10 at32-33 and no
enabled flag, variable or timer appearance condition.

Both global `GetBuffToWord` (ELF VA 0x382114) and
`GameClass::GetBuffToWord` (0x3e1c88) use LDRSB for the high byte followed by
LDRB and BFI. This is signed16 despite the decompiler's misleading CONCAT11
expression. `LoadEventData` calls the global helper. See the binary note in
the static report; never derive signedness from that expression alone.

## New Game and first-battle evidence

**High confidence, static/source evidence:** `FieldMapStart` (97340) passes
layer -1 to `SetMapChange`. `LoadMap` (98980 onward) then substitutes the map's
default spawn. Map 0 is 5x5 with default layer 0, tile (1,1), direction 0.
The raw scenario record's (0,0) fields are not the resulting New Game spawn.

**Candidate route, not an executed run:** local scripts and common event 0x104
connect these map IDs through explicit variable assignments and calls:

    0 -> 101 -> 100 -> 101 -> 200 -> 1 -> 300 -> 1 -> 300

Map 300/event 5 assigns script variables to
`[150,0,0,2,31,18,2,1]` and calls common event 0x101. That common event ends
with `ScriptEncount`, which reads seven indirect operands: formation 150,
background pair 0/0, transition 2, music/comparison values 31/18 and flags 2.
This supports the selected encounter and background as a static candidate;
branch selection, state changes and scheduling still need execution.

No direct party mutation appears in those local route scripts. Character 6/7
additions belong to map 300/event 6 behind a separate flag branch, so they
cannot simply be used to seed the first battle. Common-event side effects and
ambient events remain unresolved. The solo initial leader is a hypothesis for
the battle roster, not established live state.

## Validation and next implementation

321 checks pass: 258 synthetic and 63 retail. New checks exercise integer
widths and signs, pack bounds, per-pack offsets, nonzero layer flags, map/event
boundaries, variable-length packets and original map/common-event records.
Retail checks cover every distinct map in the candidate chain and preserve the
formation-150 call operands. CLI inspections of maps 0, 300 and 10000 exit 0.

Next reconstruct field initialization, appearance/trigger selection, reference
banks, conditions, call/return and waits for this route. Stop explicitly at
unimplemented commands; a static trace with skipped waits cannot establish the
first-battle party. Then connect the observed party to complete member stats
and battle actors. The visible preview and playable-combat status are unchanged.

## Ops 0x2e and 0x71, unlisted specials (0.1.210)

- `0x2e` `[layer, x whole s8, x sixteenths, y whole s8, y sixteenths]` writes the
  layer scroll record's speed words `+0x10` / `+0x14` (`*(FC+0xdba8) + 0x30·layer`,
  `libjniproxy.so_new.c`:140398): `whole << 12 | sixteenths << 4`, in 1/4096
  pixel per frame. It sets `FieldScrollLayer::speed4096`, which `fieldScrollStep`
  already used. HIGH for the decode (decompile); a layer outside the loaded map
  stops. First retail use reached: Map 1500, event 0.
- `0x71` `[flags, side, bag]`: FFOracle `formats/events.md` "Op 0x71" (ARM,
  HIGH). Bit 0 sets the party side and runs `InitControlMember` for the new
  side; bit 1 sets the item bag in use, which is also the wallet and the
  shared ability / magic side. Bags 0 and 1 are owned; bag 2 stops (its wallet
  and shared tables are not reconstructed). Appear bits 3–4 refresh after it.
  First retail use reached: Map 1500, event 6 (`71 03 01 01`).
- `GetVariable` bank 5 (c:133735): an index outside 0, 2–8 reads 0. FFSeraph
  stopped there before; Map 9 event 1 block 11 reads one after the connect pause.

Archived stops at these three opcodes and at "Unspecified field
special-variable read" keep their boundary on replay. Test:
`chapter_gate_contracts`.

## Ops 0x09 and timed 0x43 (0.1.212)

- `0x09` EquipItem `[force, slot, mask, member s16, item s16]`, mask bits 0 / 1
  read member / item from bank-2 words: FFOracle `formats/events.md`
  "Equipping" and `field/progression_ops.py`, decompile `MoveScript` case 9.
  Item 0 unequips; otherwise `Equip` (the field Equip owner); when it fails
  and *force* is set the item leaves the bag and is written to the slot, and
  the two-handed rule empties the other hand. A member ≥ 24 does nothing.
  HIGH for the decode, MEDIUM for the forced path (not reached live yet).
- `0x43` with a frame count: `SetOblique` clamps to `field_constant` 0x9a..0x9b
  and starts a linear tween (words 12..16, the map-zoom arithmetic); with the
  wait byte the script waits (kind 0x13) for `oblique` (0x18), which
  `MoveOblique` queues on the last step (FFOracle `formats/events.md`
  "Oblique, map zoom", ARM). Reached on Map 1708.

Test: `story_ops_211_contracts`.

## Op 0x17: party lineup (0.1.219)

Audit snapshot: 2026-11-12. `[5 × (chara s8, value u8)]`. MoveScript case
0x17 (libjniproxy.so_new.c:139860..140045) calls `RemovePartyMember` on slots
0..7, `SetPartyMember(i, chara, value)` for i = 0..4 (a character already
placed is skipped, so a repeat keeps only its first slot), then
`PartyMemberAway` (a KO / Stone member in the lineup revives everyone at 1 HP
or more). FFSeraph: `fieldPartyLineup`, the same setters as op 0x18. HIGH
(decompile, FFOracle `formats/events.md` op 0x17); `story_ops_211_contracts`.
