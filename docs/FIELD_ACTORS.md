# Persistent field actors — 0.1.27

Update0.1.28: the geometry-aware collision overload now derives flat actor
destinations from saved motor state. Native motor and persistent animation-clock
execution feed the new NPC inspection fixture. See [FIELD_MOTOR.md](FIELD_MOTOR.md)
for current scope; the no-geometry snapshot below deliberately retains its boundary.

`src/field_actors.{h,cpp}` owns the original64-slot actor registry. Each persistent
record retains all50 original32-bit words, with named indices for the fields used
by initialization, commands, appearance and collision. This preserves fields that
later motor and script work must share, rather than recreating actors from headers
on every collision query.

## Implemented behavior

- InitChara defaults use the original field constants and slot IDs. Event actors
  allocate the first slot whose ID is-1; exhaustion returns no slot.
- InitEventDataOfChara reads signed event/image IDs, cell origin plus header
  offsets, layer, direction mapping, image/palette, animation IDs, speed/frequency,
  pattern and flags. It loads/shares the character image through FieldResources,
  enters hidden state5 and issues command0x91 unless already in that state.
- SetCharaAppear sets0x4c00, enters state2, clears event command ownership/queue
  when leaving state4, and issues0x45 for pattern1 or0x0b otherwise. It then asks
  the supplied RNG for Rand(duration), even for duration0. Repeated appearance
  without a transition leaves phase/RNG untouched.
- SetCharaHide clears0x4c00, restoring0xc00 when actor flag4 requires it. It enters
  state5 and issues0x91 only on a state transition. Hiding retains image ownership.
- The three command paths implement native scalar setup and animation selection:
  saved base speed/frequency, action3/6/9, elapsed reset, packed origin, locked
  direction/animation flags, idle/type/hidden sequences and rate/preserve-phase
  arguments to an explicit animation service. This service must execute the
  controller contract; recording it is only a test seam.
- FieldEventLoop accepts an optional borrowed registry. Character events require
  a matching initialized actor. Appearance updates run at MoveEvent entry and,
  using original observation bits, immediately after relevant bank-changing
  instructions. Local/common file order is preserved. Duplicate-ID root dispatch
  remains an explicit existing boundary; standalone appearance updates retain order.
- Collision snapshots retain slot indices, current position, state flags and
  stationary saved-origin destinations. They do not fabricate moving destinations.
  Palette targets receive the actor ID, image reference and active flag.
  Actor-backed loops bind the scene to the registry's live palette for script
  operations, waits and frame-tail synchronization; a separate snapshot is refused.

Neither initialization nor appearance/hide resets the animation controller merely
because the actor leaves event state4. The decompiler's `this + negative_offset`
writes in InitEventDataOfChara resolve to actor command words33/34. This was checked
against original ARM output; treating those writes as controller cleanup was wrong.

## Verification and limits

`tools/export_actor_arm_vectors.py` runs original ARM code using the read-only
FFOracle harness. The pinned binary SHA is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The release NULL guard is enabled for every run; any low-address access or
unexpected external call fails generation. Reference records cover64 initialized
slots,128 event initializations,128 appearances,128 hides and64 indexed updates.
All50 words, RNG bound/count, animation sequence/rate and controller phase behavior
are compared. The controller seam resets phase, allowing the original preserve-phase
branch to be distinguished from ordinary reset. Full MtxAnm controller execution
is not claimed.

Prescribed ARM seams are LoadCharaImage (assigns image-info7), EventIDToIndex
(returns12), SetAnimeID (records sequence/resets phase) and GameClass::Rand
(returns an explicit bounded value). Actual image ownership/decoding is separately
tested with FieldResources, including two actors sharing one image.
Fixture metadata, hashes and seam counts: `../reports/field-actors-arm.json`.

Release validation: all9 CTest targets pass. The actor suite has536 synthetic/
inventory checks and553 retail-inclusive checks, all passing; the latter includes
the former. Native oracle accounting is unchanged at2,137 pass/0 fail/1,740 pending.
See `../reports/field-actors-0.1.27.md` and its raw build log.

The room501 test uses the original event2 header and decoded image19/0. It seeds
flag1/50=true and flag1/61=false explicitly, checks hidden/visible occupancy and
same-pass refresh, and substitutes a tiny flag-setting talk body. Boot1 ignores
bump0x19 and accepts talk0x1e through the native event loop. This does not run the
retail conversation, establish real story flags, or render/move a live NPC.

RNG and animation services must be supplied; unknown services raise Unsupported.
Actor appearance/hide state is committed only after services succeed. External
service side effects are not rolled back. Moving actor destinations, autonomous
movement, queued event commands, full animation-controller execution, rendering,
resource teardown/map transitions and live RNG remain later integration work.
The existing walking preview stays its one-player fixture. Opus's effect7/72
research is separate; real opening acknowledgement remains forbidden at frame659.

## Reproduction

```powershell
./build.ps1 -Retail
./build/Release/seraph_actor_tests.exe tests/fixtures/field_actor_arm.txt ../Android/proper_obb
# Optional regeneration, configured Python with build/arm-oracle-deps available:
python -B tools/export_actor_arm_vectors.py
```

Original source: `../Decomp/Functions/libjniproxy_c.c`: InitChara96972,
SetCharaAppear102947, SetCharaHide102975, SetCharaCommand103118,
SetCharaAction105338, InitEventDataOfChara107214, UpdateEventAppear123902/123960,
MoveEvent125187, MoveEventScript125334, InitEventObserveTarget127764.
The native game executables do not run Python or the original binary.
