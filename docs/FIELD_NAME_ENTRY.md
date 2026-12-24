# Real character-name entry - 0.1.51

At3817/Map300/event5/block16/payload4902, packet6c003c00140000 asks native
SetMenuNameInput(60,20,0,0): caption60, initial name20, member0, option0.
Actual msg0 record20 is Sol;60 is the original three-line character description.

Persistent member/default names load from system_message section5/language1,
matching GameClass::LoadMessageData132762 and InitGameData135197. All21 original
member names are retained, separate from map-owned actors and future full member
stats. Actual Sol/Aigis/Dusk and record count match chara_set. The names owner
survives bank transactions and map changes.

Source MoveScript126943 decodes two signed16 words and two unsigned bytes,
requests wait kind20/mode0x30003/extra1. SetMenuNameInput108680 parses caption
and initial text, resets target MEMBER_STATUS name to its localized default,
then parses backup text. Native parse callbacks see that exact before/after
state; an unsupported text parse does not advance the PC or partially commit names.
Set_NameInputData165036 owns initial text, backup, member, option and caption.

Native NameInputFunc160143 handles default (widget0x162, ReserveSE1), empty-name
refusal (ReserveSE3), and accept (0x163, ReserveSE2 plus member name copy). The
platform editor accepts up to six ASCII characters; a result longer than six
retains prior text. Non-ASCII editing remains an explicit platform contract
boundary. The logical MenuFunc155583 keeps original five-frame opening/closing
delays, including the opening counter's double increment, and signed32 clocks.
Field simulation is paused while the game-level menu is active.

The player game (0.3.5) shows a letter grid over the same model
(`src/app_name_screen.h`, `Desktop::nameAction`): letters and Back call
`FieldNameInput::edit`, Default sends the restore action and Done sends the
accept, so sounds, the six-character limit and the empty-name refusal stay
the model's. The original accepts on any key (its only key was OK), so the
frontend withholds the directional keys while the screen is open. A keyboard
types directly; `SDL_StartTextInput` opens a system keyboard from the
Keyboard entry where `SDL_HasScreenKeyboardSupport` reports one (HIGH for the
grid, covered by `name_screen_contracts`; the console keyboards are untested
on hardware).

The Windows inspection tool keeps its own caption/name field and widget/editor
input: type/backspace, Enter/Space confirm, F2 restores default. It uses Windows
font/layout and an inspection backdrop. Android widget allocation and portrait/
image/model drawing remain a presentation seam. ReadPlayerJobModel150538 reads
member appearance and changes only presentation textures/controllers; it does not
mutate the member status. No claim of whole MenuInit, original menu visuals or
player battle-model parity. These UI callbacks do not
fabricate actors, party data or field ownership. Main/battle/end services retain
explicit native implementation boundaries.

All256 original ARM records compare NameInputFunc/MenuFunc name/member mutation,
return, stage/timer/frame and sound reservation. Original methods and ReserveSE
execute natively. libc strlen/checked-copy semantics, untouched touch input and
unchanged widget selection are prescribed services; NULL guards are clean.
No menu initialization/render/model/editor verification is claimed by these
isolated records. One grouped case covers real default catalog, parse/reset/backup
order, editing/empty/default/accept/delays, VM ownership, malformed packets and
non-consuming menu waits. Ten unchanged field_dialog name operand projections
pass separately; the whole dialog family remains pending.

Live menu opens3826, input4000 confirms Sol, closes4005, queues end4006 and resumes
root5 on4007. The native scene200 gate verifies pause modes separately. Retain
4056/Map300/event5/block21/payload4944/opcode0x00, packet00003f0000007200.
Actual message63: Always with your head in the clouds, <cha0>! Speaker???;
substitution must use the persistent member0 name before font layout. Ordinary
source-defined Astra implementation; no Opus research question or battle yet.
[Pause modes](FIELD_PAUSE_MODES.md), [validation and hashes](../reports/name-menu-0.1.51.md).
