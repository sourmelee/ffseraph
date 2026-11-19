# Actor-owned script commands

Current0.1.53: the real opening reaches its first battle instruction at
**4238/Map300/common257/block11/payload406/opcode50**. Packet
5001000001000101000201000301000401000501000600 resolves actual work operands
**150,0,0,2,31,18,2**. Native party/player queries and immediate-caller lookup
preserve real player1,2/caller5/Sol's party/resources/inventory/300 gil. The typed
battle request remains pending; no4238 tail/battle entry/return is claimed.
[References](FIELD_PARTY_REFERENCES.md), [validation](../reports/first-battle-0.1.53.md).
All38 Release CTest targets/retail checks pass;66 frozen party-query records and
three grouped cases are separate. Field800/0/3025, battle2137/0/1900/all150 actions
pending unchanged. Eight battle contract documents are now pinned from the same
FFOracle35d1207 release. Next is battle handover/core implementation, no Opus blocker.

Historical0.1.52: persistent member names substitute before body/speaker layout and
name-entry prompts. Actual message63 displays Sol4056; input4200 continues to
**4238/Map300/common257/block1/payload240/opcode03**, packet
0305000000000a00000000000100000001. GetReferenceParty target5/type1/index1
needs actual player X, covered by frozen field_subref. No4238 tail/battle/new
Opus question. [Text ownership](FIELD_NAME_TEXT.md),
[validation](../reports/name-text-0.1.52.md). All37 Release CTest targets/retail
checks pass;192 ARM+one grouped parser cases are separate. Field800/0/3025 and
battle2137/0/1900/all150 actions pending remain pinned.

Historical0.1.51: the real name-entry menu suspends the field, confirms Sol4000,
closes4005, queues its end trigger4006 and resumes the original root4007.
Retain4056/Map300/event5/block21/payload4944/0x00, packet00003f0000007200, before
message63 <cha0> substitution. [Name ownership](FIELD_NAME_ENTRY.md),
[pause modes](FIELD_PAUSE_MODES.md), [validation](../reports/name-menu-0.1.51.md).
Scene200 now passes at its prescribed-callee scope; whole scheduler/frame remain
pending. No battle, lifecycle teardown rewrite or new Opus question.

Historical0.1.50: the real NPC0 jump queue runs at3436; two stationary jumps end
3449/3463, owner releases3465, wait resumes3466. Retain3817/Map300/event5/block16/
payload4902/opcode0x6c, packet6c003c00140000, before original name-entry ownership.
[Jump contract](FIELD_ACTOR_JUMP.md); [validation](../reports/actor-jump-0.1.50.md).
No portable family promotion, battle or new Opus question.

Historical0.1.49: the actual story returns through Map1/Map300 pending requests.
Retain3436/Map300/event5/block9/payload4834/opcode0x68, packet680004000430313031:
NPC0 first jump0x30 remains unimplemented before actor/queue commit. Source-defined
native actor work; no Opus blocker. [Screen/live evidence](FIELD_SCREEN.md).

Historical0.1.48: real Map300 event4 starts NPC0's eight-down queue after native
player collisionflag clearing. The existing queue/motor completes2616 at13,24;
retained2618/event4/block6/payload4574/0x2c needs original screen shake.
[Collision/live evidence](FIELD_ACTOR_COLLISION.md). No new queue semantics.

Historical0.1.46: the real Map1 event pass executes map flags, actor19 offsetX16,
camera selection, teleport66,80 and14 upward commands. Retain2255/common280/
block6/payload18693/opcode0x3d before item418 stock lookup; the2255 tail has not
run. [Camera offsets](FIELD_CAMERA_OFFSETS.md) and
[validation](../reports/camera-offset-0.1.46.md) give exact evidence and hashes.

Current0.1.45: native speed commands0x25..0x29 and elevated walking let the
actual opening enter Map200 at1616 and Map1 at2254 through pending requests.
Retain2255/Map1/event0/block3/payload44295/opcode0x64, packet6401401000.
[Speed/elevation evidence](FIELD_ACTOR_ELEVATED.md) covers320 ARM cases;
[validation](../reports/actor-elevated-0.1.45.md) covers all28 CTest targets.
The0.1.44 phrase "frequency increment" for command0x25 below was a label error:
original ARM writes the speed word. Historical trace outcomes remain unchanged.

## Current continuation - 0.1.44

After the real Map100 dialogue, Map101 is requested1395 and loaded1396.
Retain1407/Map101/event7/block9/payload3108/opcode0x68 before actor6's27-entry
queue:0x25 frequency increment then26 right walks. First-command setup is
refused before actor/queue commit. Actor6 remains state2/z64/tile0,21 with its
original image/controller. Property and elevated walk are ordinary implementation;
no Opus blocker. [Message/live evidence](FIELD_MESSAGE.md).
Earlier checkpoints below are historical.

## Current continuation - 0.1.43

The actual Map100 event awards300 gil, then executes `680203000411014286`.
NPC2 faces down and walks to13,10; pose2 selects sequence15 at1242. The final
0x86 command sets animation lock0x200 at1287, with action0 scalar changes.
By1289 the owner/queue are cleared and the event resumes to ReserveSE66 at
block6/payload2528/opcode0x36. Read [money/pose ownership](FIELD_STORY_MONEY.md).

Pose rows0x40..0x44 and flag rows0x80..0x8d retain controller/image ownership,
restore temporary speeds, preserve unrelated words and use the original phase
rules. Consecutive action0 commands execute within one SetNextCharaCommand call.
256 direct native commands plus64 native actor queue ticks pass; all50 words
and controller scalars, no helper stubs or NULL accesses. Whole scheduler/frame
families remain pending. The0.1.42 and earlier boundaries below are historical.

## Current continuation — 0.1.42

Native [view/far/minimap work](FIELD_VIEW_TAIL.md) lets the actual Map101 tail
run. Actor8 finishes its fourteen original commands at1028, tile12,20/pixels400,656.
The owner wait resumes; the story requests Map100 at1081 and enters it through
the same lifecycle at1082. Retain1083/Map100/event1/block0/payload2490/opcode0x07.
Earlier setup/wait checkpoints below retain their historical evidence limits.

## Wait integration — historical0.1.41

Opcode0x69 now polls flag0x800/state4/owner=current executing event ID. The root
wait suspends calls too. An inactive owner produces trigger0x15 in the same pass,
subject to32-entry capacity; matches do not consume it. The actor tail's0x14(slot)
is a separate next-frame producer. Synchronous waits request0x20100 with root
index, while boot5 parallel common events continue. Later synchronous top records
are discarded. These have focused tests, not whole `field_sched` conformance.

The live opening waits on event10's actor8 at833; common261 then sets player125
speed=-1 and its global animation duration via packet `1f7dff`. The next retained
packet is0x5e at261/block13/payload2591. No destination tail has run. Original
MoveScript0x1f/CalcCharaAnimeSpeed evidence covers unsigned bytes,0xff, clamp order,
player-global mutation and unrelated-word preservation.128 native ARM records
and64 stationary elevated motor records use no stubs and clean NULL guards.
The latter permits hidden actor6's stationary z64 without dropping its actor tick.
Special walking-speed indices128-255 read
`field_constant.dat[0x11e + (speed & 0x0f)]`; native zero values remain valid.
Sentinel-1/-2 durations continue to require the live cached player duration and
do not gain a constant fallback.

Live actor/view tail integration remains partial and throws on unsupported
state paths, elevated movement, far/BG behavior or player input. Read the
[field-runtime reconciliation](FIELD_RUNTIME_RECONCILIATION.md) before expanding it.

## Historical setup milestone — 0.1.40

The real opening enters Map101 through its pending request, then executes packet
`680804000e0000000000000000000000000000` at frame833/event10/block6/payload3464.
Actor8/slot7 receives14 command-zero entries owned by event10. State4, frequency4,
index1/count14, action2, direction0, duration14/elapsed0 prove the first negative-Y
walk was initialized inside the opcode. Tile12,34/pixels400,1104 remain unchanged.
The retained next instruction is0x69 at block7/payload3484; no destination frame
tail or action wait has executed in this checkpoint.

## Storage and ordering

Original source `libjniproxy_c.c`: MoveScript0x68 at126846, GetCharaCommands at98663,
InitCharaCommands at106185, SetCharaEventActionStart at103081, SetNextCharaCommand
at103208, IsValidCharaCommand at105061, SetCharaState at102392, MoveCharaEvent
at103533. Command0's original table row at ELF0x318d40 is0xe4555002.

- Fixed64×32 signed-word queues belong to the actor registry. InitChara clears
  them; leaving event state clears owner/index/count without freeing storage.
- Target is an unsigned byte, optionally bank2-indirected by flag4. Lookup is
  first literal match, including-1; missing target completes without changes.
- Clear queue, copy unsigned bytes, write owner/frequency/index/count, OR the
  two action flags. Entering state4 immediately initializes its first command.
  Replacing an already-state4 actor preserves the current action/controller.
- Reuse the original-backed cardinal command/motor and appearance command code;
  retain the actor's image, palette and animation controller ownership.
- Cardinal walks, facing commands and existing idle/appearance commands are
  supported. Collidable map-edge deltas, jump continuation, unported commands,
  packets exceeding32 entries and passive-hit production without a queue owner
  remain explicit before actor/queue mutation. Nothing is truncated or skipped.

`FieldActorCommands::tick` implements the actor-local event update and is tested
for short native traces. It is not yet connected to the live whole-frame tail.
Queue completion's state/RNG branch is source-backed and is not included in the
128 ARM records; do not claim whole-queue or whole-frame conformance from those.

## Evidence and next integration

128 original ARM runs execute0x68 and0–3 native MoveCharaEvent ticks without helper
stubs, with clean NULL guards. Compare every actor word, all32 command words and
controller sequence/float phase/rate. Two additional local cases cover missing
ownership, malformed/unsupported packets, reset and immediate setup.

Opus's scheduler/frame contract is pinned at FFOracle
`5df8266d3e9ac0b4f6f335fc50aeb92a26f0aadb`; see the
[source manifest](../reports/event-vm-source-manifest.json). The old dirty-tree
audit is superseded by this committed intake. Eight field families are preserved
losslessly as1,825 pending records. They do not count as native implementation passes.

Next0x69 checks flag0x800/state4/eventOwner, with wait0x12 and trigger0x15. Consume
the pinned scheduler contract for timing, sync record drop, queue lifetime and
MoveChara placement. Do not independently research them. All active actors must
receive their actual state path, including hidden elevated actor6; never tick
only actor8 to manufacture completion. Source files and native fixtures remain
separate from a future whole-event conformance claim.

## Commands 0x0c / 0x0d: rise and descend (0.1.212)

`SetCharaCommand` rows 0x0c / 0x0d (ELF 0x318d40: e4555127 / e4555128) start
actions 7 / 8. `SetCharaAction` gives them the walking duration and walking
animation; `MoveCharaAction` (libjniproxy.so_new.c:115950) moves z by one cell
(32) over the duration, up for 7 and down for 8, with the same clamped
time steps as a walk. `tools/export_actor_fly_arm.py` runs 256 original
command + 0–16 tick sequences; all match (`field_actor_fly_contracts`). First
retail use reached: Map 1708.

## Commands 0x1a / 0x1b: random turns (0.1.219)

Audit snapshot: 2026-11-12. The original command table (`DAT_00418d40`, read
at vaddr 0x318d40) gives both the same entry as face 0x10..0x13 except the
direction nibble, so they face in place. `CommandToMoveDir`
(libjniproxy.so_new.c:118146) chooses the direction from the look word `+0x60`
with one `GameClass::Rand` draw:

- `0x1a` (case 6): `Rand(2)` picks one of the two side directions,
  `{(2,3),(3,2),(1,0),(0,1)}[cardinal(look)][r]`.
- `0x1b` (case 7): `u = Rand(3)`; 0 → down; else `b = (0xae >> look) & 1`,
  `u == b` → up, else `(u - b == ((0x5d >> look) & 1)) ? left : down`. Looking
  down, a draw of 2 gives down again.

HIGH: 40 original ARM runs (looks 0..7 × every draw value, `Rand` stubbed)
match `fieldRandomTurnDirection`; `field_actor_fly_contracts` holds the table.
An archived "Actor queue command 26 / 27 is not implemented" stop keeps
replaying to it (`retainLegacyRandomTurnBoundary`).
