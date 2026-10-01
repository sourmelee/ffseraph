# Native field execution (0.1.23)

Current0.1.40: the live actor8 queue is initialized; the opening retains833/Map101/
event10/block7/payload3484/opcode0x69. See [actor command ownership](FIELD_ACTOR_COMMANDS.md).
The previous checkpoint details below remain historical.

Update0.1.39: [view commands](FIELD_VIEW_COMMANDS.md) execute on live Map101,
retaining833/event10/block6/payload3464/opcode0x68. The camera target is separate
from player/control ownership; no actor commands or frame tail are skipped.

Update0.1.38: the live opening enters Map101 at832 through the original
[transition lifecycle](FIELD_MAP_LIFECYCLE.md). Persistent actor visibility and
[scripted position](FIELD_ACTOR_POSITION.md) now run at833, retaining event10/
block2/payload3437/opcode0x1b before camera selection. The event loop requires a
borrowed actor registry and map for position execution; missing owners retain
the request. Earlier opening boundaries below are historical.

Update0.1.34: [map-select bank reset](FIELD_MAP_SELECT.md) clears only the original
local banks and preserves all persistent pages, special metadata and work/page
aliases. It is an independently verified map-initialization prerequisite. The
current opening runs through the [map request](FIELD_MAP_CHANGE.md) at831 and
stops at832 before teardown/initialization. Earlier boundaries below are historical.

Update0.1.27: character roots are supported when FieldEventLoop receives an initialized
FieldActors registry. Original appearance updates run before dispatch and after observed
bank-changing instructions. The registry owns persistent actor/image state; command/RNG
and animation-controller boundaries are explicit. See [FIELD_ACTORS.md](FIELD_ACTORS.md).
The opening still stops at0x25/frame659. The older NPC-boundary descriptions below
apply when no registry is supplied; full live NPC movement/rendering remains pending.

Update0.1.23: opcode0x25 produces a typed effect request and preserves its field
continuation. Native resource preparation resolves the opening title-logo effect,
animation and texture. Playback, live ownership and wait completion remain pending;
generic service acknowledgement rejects it. See [FIELD_EFFECTS.md](FIELD_EFFECTS.md).

Update0.1.22: the runtime now owns narration slots/timing and wait9, with an
optional text/font provider. `ffseraph_narration` attaches the native Windows
provider, presents narration53, and continues after user input to the next
image-effect0x25 at event3/block3/offset922. See [NARRATION.md](NARRATION.md).
The headless CLI described below deliberately supplies no font and retains its
previous boundary; this no longer means the sentence controller is absent.

`--trace-field-start` executes the supported opening passes from original
scenario0, map0 and common-event assets, with native image ownership and waits.
It reaches **map0/event1, block3, payload offset331: narration0x01, message53**
at zero-based frame52. See [FIELD_RESOURCES.md](FIELD_RESOURCES.md) for bootstrap,
image evidence and the fade/frame sequence. This is a headless state
trace, not a rendered opening or a completed route to formation150.

The path actually executed is event0 blocks **0 -> 2 -> 3 -> 4**, then event1
block0. New Game clears the tested flags, so ScriptIf reads bank1/flag109 as
false and selects block2. ReserveBGM(1) updates the logical asynchronous sound
reservation and map music state. The control entity ID comes from byte11 of
`field_constant.dat` (125); its visibility bit becomes false. END finishes the
root and file-order dispatch selects the opening presentation event. The palette
wait now releases from actual initialized controller state; fade30 and timer20
then finish. Common0x105/110/118 execute alongside those waits. Audio is not
played and unknown previous playback state is not invented.

Run from FFSeraph:

```powershell
./build.ps1 -Retail
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start
./build/Release/ffseraph.exe ../Android/proper_obb --trace-field-start ../Android/raw_obb
```

Exit2 is the expected narration layout/timing boundary. The command
retains the current event/block and does not acknowledge the pending service.
`reports/field-start-trace.txt` records the result.

## Native scope

`src/field_runtime.{h,cpp}` owns a bounded field state, a single-root call
machine, a limited file-order root dispatcher and logical scene services.
It has no renderer-owned gameplay state and does not depend on FFSmith's Host.

- Six pages of flags/variables, global banks and verified contiguous work/page
  storage. Work-bank index32 aliases page0/index0; index112 aliases page1/index0.
  The advertised work-bank size is32, but original indirect reads use the
  contiguous region; FFSeraph owns the verified512-word range explicitly.
- New-game bank clearing and base/current page from scenario metadata byte7.
  Global special flag word is cleared by InitGameData. Unestablished special
  variables stay unknown. Page writes >=255 restore the base page; negative
  writes are retained diagnostically but cannot access paged storage.
- Appearance slots for flags and variables, in original order. Item, member
  and timer appearance conditions stop explicitly when encountered.
- Range triggers check appearance, layer byte46 and half-open rectangles.
  Trigger order is always-in, movement-end, then select. Boot0 is call-only;
  boot4/5 use appearance; other boot modes require their matching trigger.
- ScriptIf indirection and signed comparisons; block jumps; reference variable
  assignment/calculation; flag control; atomic validated bulk-variable writes;
  local/common calls with retained continuation; explicit and implicit returns;
  original decrement-first timer waits. Field and BSC arithmetic/comparison
  tables differ and are intentionally separate.
- Synchronous waits gate later synchronous roots. Boot5 parallel roots can
  continue. Services reserve BGM, change control visibility, configure encounter
  effects and remove absent script buttons from a known slot registry. Removal
  of allocated widgets remains pending. Palette/fade services own real waits.
  Unsupported services retain their instruction. NPC appearance, duplicate-ID
  root dispatch and unimplemented references are explicit boundaries.
- Map-change packets resolve their five operands but remain a service boundary;
  completing a map transition must replace the event context, not advance it.
- Map reference family17 reads loaded metadata and current/default music/rate.
  Family6/type0/index4 reads only the owned control actor's movement counters
  and current completion trigger; other actors/reference properties still stop.
- Fade completion triggers are emitted at the frame tail and consumed in the
  following event pass. Direction-specific5/6 precedes generic4; the original
  32-trigger capacity can drop completion. Zero-duration fades do not auto-end.

This is **not complete InitGameData/LoadMap or a full field scheduler**. The
current trace has no party mutation, common0x104 execution, map transition or
encounter invocation. Formation150's actual party, side, member statistics and
encounter flags remain unproven. Historical scenario seeds remain valid seeds.

## Source and binary evidence

Line numbers below refer to `../Decomp/Functions/libjniproxy_c.c` relative to
the FFSeraph repository, not the other decompilation export.

| Routine | Line | Contract |
| --- | ---: | --- |
| LoadScenarioData | 134432 | metadata+7 page table; final base/current page assignment |
| InitGameData | 135010 | flag/variable clearing and global special flag word |
| InitFlagAndVariableOfStart | 113364 | six-page initialization |
| GetFlagValue / SetFlagValue | 120105 / 120152 | global/paged flag storage |
| GetVariable / SetVariable | 120291 / 120362 | bank locations and special fields |
| SetReferenceFlag / SetReferenceVariable | 121176 / 121401 | flag controls and field arithmetic |
| ScriptIf / GetReference | 120869 / 120996 | signed operands, indirection and comparisons |
| CheckEventAppear | 123602 | ordered appearance slots; jump targets checked in ARM |
| CheckRangeEvent / CheckStartEvent | 101223 / 124625 | trigger generation and root eligibility |
| MoveEvent / MoveEventScript | 125186 / 125334 | root order, parallel gating and calls/waits |
| UpdateWait | 111922 | timer decrements before release; N=2 releases on second poll |
| MoveScript | 125492 | packets, including0x03/04/21/27/32/35/3d/3f/41/57/66/6b |
| InitChara / InitPlayer | 96972 / 102327 | initial visible bit and constant-defined control ID |
| ReserveBGM | 177262 | nonblocking reservation; previous track controls restart flag |

`tools/audit_field_binary.py` pins the existing SHA-256, maps ELF LOAD segments,
checks named constant addresses and instruction bytes, and writes
`reports/field-binary-audit.json`. It confirms flag-word sizes4/16/3/16/1/1,
variable sizes128/80/32/24/8/8, operator table0..8 and appearance spans4/4/8/2/2/5.

The palette wrapper's decompilation loses an argument: byte9 is an integer
target mask, **not Boolean**, and byte11 is the extra Boolean argument.
MoveScript ELF0x3d37b0 loads byte9 into w6; SetPaletteChange ELF0x3c0a60
forwards it unchanged to SetPaletteChangeTarget. Byte11 is normalized into w7,
but this wrapper ignores it and passes constant true to PaletteCtrl instead.
The native packet retains both. The retail opening mask7 must not become1.

## Exact next integration boundary

The implemented palette packet at offset303 is:
`27 03 00 00 c8 00 00 01 00 07 01 00`.
It requests mode-index3 (original palette mode2), RGB(0,0,200), duration0,
loop count1, target-kind0/mask7, wait enabled, final Boolean false.

`FieldClass::SetPaletteChangeTarget` selects active character image slots,
loaded map chips and effects. `SetPaletteChange` returns the first selected
controller (or -1); MoveScript waits on that controller when enabled.
`UpdateWait` type13 polls `PaletteCtrlClass::IsPaletteChange` and generates
the completion trigger. The fresh bootstrap supplies controller44, chip108 and
the original sixteen effect targets. Controller44 is first, valid and inactive;
the palette wait releases at frame1. Prior activity still matters for alternate
states; the earlier fixture tests retain that contract.

The25-byte narration packet at offset331 references message53. A provider must
supply decoded text and font-derived lines. The runtime then creates its original
sentence state, yields on wait9 when requested, and consumes shared trigger10
after frame-tail sentence cleanup. Generic acknowledgement remains forbidden.
Without a provider the instruction stays pending. The Windows preview now uses
that path, selects English explicitly and reaches the following image-effect
boundary. Special variable5/4 is language (GameClass+0xc), not main mode; Korean5
uses English1 for this field reference. Other locales remain explicitly selected.

The test suite covers aliasing, signed comparisons/overflow, unknown state,
appearance/trigger edges, calls/returns, timer ordering, synchronous/parallel
dispatch and the exact retail branch/service trace. Retail tests that manually
set flag109 true are labelled alternate-state tests, not fresh-start evidence.
