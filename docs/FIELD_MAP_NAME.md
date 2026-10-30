# Field map names and Castle Lux entry — 0.1.150

Entering Castle Lux (map 600) now completes the former `ShowMapName` stop.
The original localized name appears over the field, survives the arrival fade,
closes on the original input/step rule, and leaves the player free to walk.
This is the first bounded field-presentation/story milestone selected after
the command-47 review. Wider camera, backdrop and screen-filter work stays separate.

## Original owners

Event opcode 0x02 is a four-byte block: opcode, replace byte, signed BE16 name ID.
Any nonzero replace byte stores that ID at FieldClass+5b4; zero keeps the current
ID. Both paths set the show byte at +5b1 to 1. The event does not wait or change
unrelated frame/field work. The map header already supplies the initial name ID
and show flag. Existing map load/reload behavior is retained.

After message and sentence advancement, `MoveMapName` closes a shown name when
`KeyTrigger(0xdf0174)` is true, or when a player-step-end trigger 13/0 is present
and variable bank 0/index const[2f] equals const[87]. Equality is exact; there is
no invented elapsed-time timeout or greater-than comparison. The flag clears,
while the name ID remains intact. Existing script, camera and movement owners
continue normally.

`DrawMapName` draws only when the flag is set and the ID is positive. Its native
call plan requests a window at (0,8), size 640x36, alpha 200, then the first line
of GameClass's localized map-name table at (320,26), flags 0x12, white. The table
comes from system_message.msd section 2c, one field/six languages, using the
runtime's existing English language selection. Invalid positive IDs retain the
original empty-string behavior. The PC uses its existing window skin and embedded
pixel font, with opacity applied once to the composed window. Font/window raster
and Android GPU parity are not claimed.

Map names also follow the existing display controls: an expanded map reveals
extra scenery, while the banner keeps its original centered 640x384 UI area.
Drawing the banner or field does not advance the runtime.

## Native and committed authority

The independent native matrix runs 640 original ARM calls: 256 MoveScript02
store cases, 256 MoveMapName close cases and 128 DrawMapName plans. It covers
literal Boolean bytes, signed ID extremes, untouched field/result bytes, keys
inside/outside the mask, exact step equality, inactive/invalid draw gates and
positive out-of-table name IDs. Native KeyTrigger and GetMapName execute; step
and variable providers, MesCut, font/window/string callbacks are observed seams.
The exporter reads X5/X6 directly when capturing DrawWindow's height and alpha;
the frozen harness's generic log records only its first five argument registers.
Zero NULL accesses occur. Fixture and metadata regenerate byte-identically in
a separate output directory.

Seven immutable Git inputs pin gameplay dialog/frame models at
35d1207868f7ef3b072d0d529b5b08a56b4bdb96 and opcode identity, presentation order
and specifications at f2b061fcabb7b15fe212040406983e415ed1e5f7. The earlier
250-case dialog fixture is reviewed authority; this milestone does not claim
all 250 portable dialog cases as newly executed. Exact Git object IDs and
SHA-256 hashes, original library/decompile/harness hashes and retail asset
hashes are archived. No sibling working module or moving fixture is imported.
Existing gameplay, presentation, menu and Memorandom owners retain their pins;
the map-name intake is scoped separately.

## Genuine failure and live continuation

The actual Slot 3 file is read-only. Its 0.1.128 checkpoint verifies at frame
13360, map 1, generation 19, tile (68,69), using its original desktop layout.
The capture harness measures the same Segoe UI 16-pixel replay metrics and
records them for deterministic headless replay. Rendering still uses the current
embedded pixel font; the legacy metrics preserve the old dialogue journal.

Ordinary collision-safe walking enters real world event 12 at (67,66), whose
existing script selects map 600. The unchanged committed 0.1.149 library and
114 exact committed headers capture the original failure at frame 13407,
generation 20, event 30/block 0/payload 27980, packet `02 00 00 00`.
No setup overlay, actor/position/stock/HP/status/RNG injection or player-save
write is used. The one-off capture executable is explicitly a harness linked
to that unchanged library, not a claim of an unchanged whole game executable.
The older user diagnostic at frame 8557 identifies the same map/event/packet;
the new capture starts from a later verified checkpoint and has different timing.

Four original files are archived and verified: world, entry, successful prefix
and complete failed tick. Entry and prefix are byte-identical complete files,
so they represent three distinct original journals. Full failed state must
verify before successful-prefix reconstruction; checksum-valid state tampering
rejects. The old stop is enabled solely during that validation.

Resumed and independently walked routes both execute the real packet, preserve
the header's name ID 307 and display **Castle Lux**. The name first appears at
13408, remains through the fade to 13420, survives a no-input tick, dismisses at
13422 and resumes actual walking at 13424. Both routes reach the controllable
castle field. Read-only field renders and banner plans are checked repeatedly.
All twelve output files are read/checksummed; all five distinct complete journals
replay. Deduplication uses complete byte-identical files, never just final hashes.

The new scripted visibility/ID owner enters the checkpoint fingerprint after
ShowMapName executes. Earlier journal kinds and pre-existing fingerprint shapes
are retained. Runtime 0.1.150 accepts earlier compatible saves, including 149.
All four actual files remain byte-identical and no player slot is rewritten.

Five exact saved-frame captures are visually inspected with `--tick 0`: visible,
held, expanded, dismissed and walking. Their source checkpoint and PNG hashes,
frame numbers and render logs are archived. Final Release totals are recorded
in reports/map-name-validation-150.json.

## Boundaries and reproduction

Opcode 0x96's 22-byte screen filter, other wipes, wider camera/backdrop changes,
remaining story opcodes, general Auto-battle, remembered-target cursor selection,
command 47 and persistent wait-effect release retain their boundaries. This
milestone does not claim whole field-frame, menu/save-gating or GPU conformance.
FFOracle/FFSmith remain read-only; earlier frozen artifacts retain their bytes.

```powershell
cmake --build build --config Release --parallel 8
ctest --test-dir build -C Release -j 8 --output-on-failure
./build/Release/seraph_map_name_story_tests.exe ../Android/proper_obb reports build/map-name-reproduction
python tools/verify_map_name_evidence.py
```

The live test writes only to its separate output folder. Native regeneration
uses tools/export_map_name_arm.py with an explicit separate output directory
and the enforced private harness/original library hashes. One verified milestone
is committed locally; the GitHub Desktop description is reports/commit-0.1.150.txt.
Nothing is pushed. The next story or presentation target is chosen by the user.
