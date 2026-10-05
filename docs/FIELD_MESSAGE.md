# Native field message and sound reservation - 0.1.44

The real opening executes ReserveSE66 at1289/Map100/event1/block6/payload2528,
then SetMessage50 at1349/block8/payload2537, packet `0000320000007200`.
The actual story text is "This noise--I can almost feel it.". It enters mode3,
flags6, one line, timer1 in the same frame. Confirmation1360 schedules close;
1361 closes and queues trigger9; the event wait sees it on the following pass.
The original story then requests`101,0,2,1,0,0` at1395, and the existing
lifecycle loads Map101 at1396. No direct destination construction or skipped op.

## Ownership and protocol

`FieldMessage` owns the original ten MoveMessage words, line strings, speaker,
alignment and show-name state. `FieldMachine` decodes all nine SetMessage
arguments and the wait bit. Generic completion refuses; a real text/font
provider and constants are required. Append remains explicitly unsupported
before message/PC mutation; fresh SetMessage is sufficient for this path.
ReleaseMessage releases the owned lines/speaker and resets original flags6.
The prior initialization-only work arrays remain diagnostic cold work, not a
second active message machine.

Source SetMessage113710 / InitMessageInfo97094 establishes the fresh state.
InitMessageInfo clears style before initial mode selection; the requested/default
style is assigned afterwards. The provider looks up the actual story record and
wraps at396 using the existing ASCII English/font seam. System-message lookup,
substitutions and append ownership remain explicit boundaries.

`advance()` follows frozen `ffd/field/message.py` and canonical events.md:
deferred modes, page count, original typing quirks, minimum input delay, page
turn delay, auto-close, kept mode4, input key injection0x800000 and tap clearing.
Triggers respect32-entry capacity and remain queued until the next MoveEvent.
Message work runs after event/actor/counter work and before sentence work. Root
wait kind8 observes non-consuming trigger9. Native input receives fresh keyboard
edges; held keys do not repeatedly confirm pages. Touch is abstractly tested,
but no Windows touch provider is connected.

All300 frozen `field_message` vectors genuinely pass: every frame's ten words,
new triggers and applet key/tap effects are compared. The event inventory runs
this same native replay before reporting300 passes. This does not promote
whole scheduler/frame/scene or the full dialog/flow families.

SoundCtrl::ReserveSE177234 writes ID+14, pending byte+1, kind2 at+8 and clears
reuse byte+1d. The native logical reservation preserves BGM state; actual audio
playback remains a separate platform seam. Opcode0x38 reserves ID0 identically.
128 native MoveScript/ReserveSE runs preserve unrelated game/field/result memory
without stubs.64 fresh SetMessage runs use prescribed font/message/memory seams
and verify twelve scalars and owned line/speaker references, with clean NULL
guards. Thirty dialog and42 flow operand projections are separate partial evidence.

The Windows inspection draws the retail paged box and speaker/text with its
existing font and solid backdrop. This is not Android pixel parity or map rendering.

## Retained live boundary

**1407/Map101/event7/block9/payload3108/opcode0x68**:
`680604001b250303030303030303030303030303030303030303030303030303`.
Actor6/slot6, owner7, queue27 requests0x25 (frequency increment) then26 right
walks. The property command is not yet implemented; the packet's first-command
setup is refused without committing actor/queue changes. Actor6 remains state2,
owner=-1, queue0/0, z64 at0,21/pixels16,688. Its elevation/appearance/image are
the live original state. The upcoming elevated walking path must be verified
when implemented; no movement is fabricated.

Map101 owns its real11 local+26 common events, nine actors,65 shadows and four
resource textures. Player125/member0 is at2,1/pixels80,48/direction0; wallets[300,0]
persist. There is no battle handover yet. The next issue is ordinary Astra
implementation, not an Opus blocker. [Validation](../reports/field-message-0.1.44.md).
