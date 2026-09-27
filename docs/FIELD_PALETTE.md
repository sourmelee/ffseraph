# Native field palette controllers (updated0.1.21)

The SetPaletteChange / PaletteSync lifecycle, target selection and field wait13
are implemented in native C++. This is a logical controller implementation;
the actual startup resource state is now connected through native image ownership.
The production opening trace advances to narration53 at map0/event1/block3.
Intermediate rendering is still pending. See [FIELD_RESOURCES.md](FIELD_RESOURCES.md).

## Implemented contract

`src/field_palette.{h,cpp}` owns 512 bounded controller slots, explicit image
validity and texture-manager reference counts. An explicit image load disposes
old controller state even if loading fails. Work reset preserves the image;
SetOriginalPalette resets a valid image's color and controller. Resource decoding,
character image reference ownership and live field actor allocation are separate.

SetPaletteChange preserves the original mode table, multiply/add color vectors
and blend constants. Missing textures ignore the request. Unknown low-level
modes retain the previous target. A nonpositive duration writes the color
immediately but does not clear earlier timing, loop, direction or pause state.
A positive duration resets elapsed, stores the duration/loops and sets active;
it does not remove pause. Mode -1 forces the forward direction.

PaletteSync runs after the game main function, separately from field dispatch.
It increments before the signed duration comparison, reverses between loops,
leaves zero-loop transitions endless and preserves final counters. It only writes
the target color on forward completion. Paused changes report not changing,
although GetPaletteTime still sees their active flag. ResetPaletteChange schedules
the last tick and unpauses; it does not immediately clear activity. Time arithmetic
wraps at32 bits, including the original duration-plus-duration-times-loops formula.

The separate PaletteExec effect controller and intermediate rendering are not
implemented here. There is no guessed linear interpolation in this component.

Field target selection preserves:

- Active character image-info slots0..63, mapped to controllers44..107.
- Map-chip controllers108/109 when their original image ID is not -1.
- Effect controllers111..126 unconditionally when mask bit2 is set.
- Controllers127..511 only when texture-manager references exceed one.
- Event-specific targeting by the first actor with that event ID.
- Numeric controller order when choosing the first selected slot, even if it
  lacks a valid image. Controller110 is not part of the all-effects mask.

The field wrapper always passes true to the controller; packet byte11 is unused.
The wait is created only when a target exists, loops is nonzero and byte10 is
nonzero. It yields even for an instant color change. Subsequent MoveWait polls
IsPaletteChange and generates trigger0x0e with the controller ID. The native
dispatcher shares that trigger across roots in the current pass, including its
32-entry capacity: a matching earlier trigger can release a later wait even if
another root has since restarted the controller. Parallel roots keep executing.

`FieldSceneServices::palette` remains absent by default. The fresh-start CLI now
supplies the actual native bootstrap; other callers must supply known state.
`FieldMachine::completeService` still
rejects generic palette acknowledgements; `applyPaletteService` performs the
actual selection/change and retains the wait. Frame callers must invoke
`PaletteControllers::sync` after the field pass, not inside each event root.

## Evidence

Primary source is `../Decomp/Functions/libjniproxy_c.c`:

| Routine | Line | Detail |
| --- | ---: | --- |
| color4f::FromRGBA | 34748 | float channel division by255 |
| BattleClass::IsImgWorkSet | 77482 | texture manager +0x60 reference count >1 |
| FieldClass::SetPaletteChange | 110713 | apply all targets, return first selected controller |
| SetPaletteChangeTarget | 110754 | mask/actor/chip/effect selection |
| MoveWait / UpdateWait | 111818 / 111923 | per-root polling, shared trigger0x0e, wait13 |
| GameClass main loop | 129342 | PaletteSync follows MainFunc |
| DisposeImage / InitPalChgWork | 171091 / 171156 | controller reset and texture lifecycle |
| PaletteSync / IsPaletteChange | 171193 / 171241 | timing, flags and completion |
| SetPaletteChange / GetPaletteTime | 171252 / 171352 | mode/timing and original time formula |
| Pause / Restart / Reset | 171381 / 171392 / 171403 | flags and delayed reset |
| SetOriginalPalette | 171433 | valid texture and work reset |

ARM audit additionally pins PaletteSync at ELF0x413c98 and IsPaletteChange at
0x413d68, with byte assertions for increment, signed comparison, endless-loop
branch and flag mask. Existing mask7/extra-Boolean argument proofs remain.

## Historical 0.1.20 validation and source chain

The following describes the fixture-only checkpoint before0.1.21. Bootstrap and
fades below are now implemented for the fresh script-only opening map. Scene
transitions, NPC ownership and field rendering remain to connect.

59 new synthetic checks exercise controller edges, all target families,
wait creation/polling, trigger capacity/reuse and synchronous/parallel dispatch.
Three additional retail-packet checks use an explicitly supplied image fixture:
the real opening packet colors controller44 blue and advances its saved block to
1/offset316 while waiting; an idle controller releases on the next poll; an
earlier five-tick transition remains active. These are **not retail startup
execution claims**. At that checkpoint the production trace stopped at offset303.

The remaining dependency is resource ownership and bootstrap, not an unknown
palette formula. The source chain for the next implementation is:

1. InitGameData's existing native scenario party seed, then ReadStartData.
2. LoadMapInfo reads the two signed-byte map-chip IDs and palette bytes directly
   after its six-byte default spawn; the current map reader stops before them.
3. InitChara / InitPlayer and local InitEventData create field actors.
4. LoadMap calls GetControlMemberPos then SetControlMember (108253).
   The latter reads member image short+0xb6, palette+0xb8 and animation+0xb9.
   ReadStartData (135327 onward) stores rawAppearance[0] as that image short,
   then rawAppearance[1]/[2] as palette/animation bytes.
5. LoadCharaImage (107312) shares image/palette pairs in a64-slot reference
   registry, releases the previous owner and loads new pairs in the first free
   slot. GameClass::LoadCharaImage (150471) requests fldchrID_palette.dat,
   falls back to palette0 if the requested file is absent, then disposes/reloads
   the assigned palette controller. FieldImageDispose (97454) and ReleaseOfInit
   (98075) provide the scene cleanup paths to connect.

Port that verified lifecycle and actual image decoding before supplying the
production scene snapshot. Then integrate field fades and narration, continue
common events/warps, and establish the party at the real encounter. No player
combat actor or formation150 roster is derived from these palette fixtures.
