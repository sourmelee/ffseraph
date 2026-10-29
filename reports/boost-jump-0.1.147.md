# Boost Jump — 0.1.147

Started clean at `da44c8886f89e7da8d3b88a4ad57a293cb4964f1`.
The user selected this milestone. No newer upstream update is adopted.
All binary, source, retail record, private harness and fixture hashes are
pinned in the accompanying manifest and metadata.

Boost Jump is retail magic 162, F-Ability category 16, base cost 10 MP,
casting timer 75. Its bank 1 record is [121903,121938), entry 121911.
Seven executed packets resolve TARGET FB, start the exact self fade
(color 0, strength 128, duration 3), play EFD 1:30 on the caster, wait,
reset the self palette, set bank-1 flag 0x100A (actor B8 bit 0x400), and
transfer with COMMAND 0x68/id 45. The trailing FF is not executed: the
transfer retires that frame without the ordinary END_ACTION callback.

Command 45 is Boost Jump's dedicated landing, with action 0 and script
845. Its exact retail body and hash are in boost-jump-retail-records-147.json.
It is separate from Dragoon Jump commands 22/23 (scripts 822/823, 200% landing)
and command 47 (script 847). Neither separate family is enabled here.

The transfer clears the native battle flag, flushes the actual pending actor
actions, calls existing SetCommand/CalcMyTimer and queue services, then forces
the actor BC command-result word to charging and clears its queued bit. It
does not write the separate C0 ability word. This distinction is verified by
whole native battle images, including zero charge timers. Nonzero persistent
effect handles retain their existing ownership guard. Party members, pending
identity and an eight-record action stack are checked before mutation; record
8 would overlap stack bookkeeping at actor+0x608 and is rejected. No older
generic action API is broadened or changed for malformed inputs.

Landing record [145813,145867), entry 145821 executes 13 packets: TARGET FB,
ATTACK sub-operation 0 at power 230/status 5, self reversed black fade
(strength 255, duration 8), EFD 1:29 on the resolved target, WAIT 5, SHAKE
1/1/frequency 1, WAIT 5, SHAKE_STOP, effect wait, self palette reset, airborne
flag clear, F5 damage phase and FF. Original hit/row modifiers, source, damage
and HP clamp owners are reused. There is no synthetic F6: the existing parent
action continuation completes application and return. SHAKE_STOP clears all
seven native shake words E4 through FC. The existing screen owner executes
shake and RNG normally.

New callbacks bind only inside exact live bank 1/mode 4 records 162/845.
The separate magic-family predicate checks the original dependency shape.
COMMAND and SHAKE elsewhere keep their old unsupported diagnostics. Field
spell use, other Jump commands, Auto-battle, Runic/refunds, unrelated effect
layers and existing render boundaries remain explicit.

Retail takeoff EFD 1:30 lasts 60 frames; landing 1:29 lasts 36. Takeoff uses
animation orientation 7. Original MtxGraphics3D::Flip/CalcFlipMatrix produces
the exact basis (0,1,-1,0); eight native matrices compare independently.
The two Boost bindings and the actor executing magic 162/command 45 receive
the additional orientation range. Field
effects, other battle bindings, custom images and per-part sprite flips
retain their existing guards. Raster sampling is the desktop's existing
integer nearest-neighbor path; geometry evidence is not original GPU parity.

Four independently regenerated native fixture/metadata pairs cover 4,272
top-level calls with zero NULL accesses: 1,024 landing/command/shake cases,
352 MP/casting cases, 2,784 palette calls and 112 geometry calls (56 orientation/rotation profiles).
Palette evidence spans 96 profiles and 4,800 controller/texture frames.
Whole normalized images, RNG and ordered services compare where applicable.
Casting records the exact external StartBattleScript request; actual input
separately proves stack entry and continued scheduling. Debug _sprintf and
external animations remain observed seams, never full live or GPU claims.

The original failure was captured before implementation with the unchanged
146 library, 113 frozen headers and unchanged previous live helper. Source,
before and stop files plus all build/source hashes are archived. Original
frame 7713 has 111 MP and the explicit missing-family boundary. Full failed
state checks before reconstruction; an altered saved state rejects.

All 248 Release CTest targets pass (2472.52s, eight workers). All 19
saved files are read/checksummed; all 18 distinct complete journals replay.
All 887 continuation battle frames render. Two actual casts spend
111→101→91 MP, each with seven takeoff and 13 landing packets, real airborne
charge, damage, shake cleanup and restored standing pose. Results return to
the field at 8601, controllable at 8617.
Original ARM evidence compares 4,272 calls, zero NULL hits and byte-identical
regeneration of four fixture/metadata pairs. Both complete retail effect
probes and seven canonical visually inspected captures pass. The 211-spell
survey has 67 admitted IDs, 144 family boundaries and 111 actual menu entries.

During development, the inherited fixture label S selected TARGET_SAVE rather
than SHAKE; the new shake label B fixes that exporter dispatch. The first
command comparison exposed and corrected the BC/C0 write. An initial depth-24
synthetic input aliased native bookkeeping; the final matrix covers valid
depths 0/1/2/7 and adds a before-mutation rejection for depth 8. Initial logs
are preserved as development diagnostics, not passing conformance evidence.
All earlier frozen fixtures and outputs remain untouched.

Gameplay commit 35d1207868f7ef3b072d0d529b5b08a56b4bdb96, presentation commit
c0cc6681b255aace4c8695688b418df374d21897 and menu commit
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b stay pinned. Oracle 0.32.0 commit
f2b061fcabb7b15fe212040406983e415ed1e5f7 has no newer committed development.
The field screen-filter 0x96/22-byte correction, field camera/backdrop/screen
models and Memorandom reset correction remain separate future opportunities.
Discovery paths action.py and bsc_exec.py were verified against exact immutable
blobs before use; no dirty upstream module/fixture or moving-tree import was
consumed. FFOracle and FFSmith are read-only. No newer update is adopted.

## Reproduction

From FFSeraph's configured build environment:

```powershell
cmake --build build --config Release --parallel 8
ctest --test-dir build -C Release -j 8 --output-on-failure
./build/Release/seraph_boost_jump_story_tests.exe ../Android/proper_obb reports build/boost-jump-reproduction
```

The live test reads the archived original stop, uses normal menu input, writes
only its separate output folder and replays every distinct complete journal.
Frozen native fixtures run through CTest. Regeneration additionally needs the
pinned original Android library and private ARM harness recorded in metadata.


## Final verification

All 248 Release CTest targets pass (2472.52s, eight workers). All 19
saved files are read/checksummed; all 18 distinct complete journals replay.
All 887 continuation battle frames render. Two actual casts spend
111→101→91 MP, each with seven takeoff and 13 landing packets, real airborne
charge, damage, shake cleanup and restored standing pose. Results return to
the field at 8601, controllable at 8617.
Original ARM evidence compares 4,272 calls, zero NULL hits and byte-identical
regeneration of four fixture/metadata pairs. Both complete retail effect
probes and seven canonical visually inspected captures pass. The 211-spell
survey has 67 admitted IDs, 144 family boundaries and 111 actual menu entries.

All 2,542 prior artifacts and 38 manifests retain working and raw Git bytes.
All four actual saves remain exact. No FFOracle/FFSmith write or push occurs.
Development logs include rejected synthetic setup, the corrected BC/C0 write,
initial rendering boundaries and a test-only duplicate type name; only the
final full suite is passing regression evidence. Automatic approval review
temporarily failed because of an account usage limit, then normal reviewed
commands resumed after the user's instruction to continue. No bypass was used.

Next choices: ordinary Dragoon Jump22/23, separately pinned field presentation/
story, or Memorandom. User chooses before implementation.
