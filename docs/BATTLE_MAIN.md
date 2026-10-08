# BattleMain controls and the live startup wait (0.1.72)

Current0.1.76 executes actual TARGET2 and enemy Attack1 request, retaining4357
before ChrActionExec. See [current request scope](BATTLE_ACTION_REQUEST.md).
Earlier checkpoints below remain historical.

Historical0.1.75 continues the actual opening through its first enemy turn, retaining
4356/Map300 atPC6821 TARGET02. See [current turn scope](BATTLE_TURN.md).
The checkpoint described below remains historical.

Current0.1.73 continues these established controls/tails through the initiative
message and wait poses, retaining4351 before BattleScaduleMain. See
[BATTLE_SCHEDULER_START.md](BATTLE_SCHEDULER_START.md). The0.1.72 timing and
results below remain historical evidence.

The real New Game opening continues from **frame 4285 / Map 300 / generation 9 /
game 4**, immediately before BattleMain after the scene caller adopted state 2.
It completes Main frames 4285..4289 and retains **frame 4290 immediately before
BattleScadule/source line 63022**. This is the pending formation 150 encounter from the
live field event, with its existing native scene, actors, party and resources.
The phase 0 initiative message and every scheduler/action/script call remain
unexecuted at this checkpoint.

The last field instruction remains **frame 4238 / common 257 / block 11 /
payload 406 / opcode 0x50**. Packet
`5001000001000101000201000301000401000501000600` supplies
`[150,0,0,2,31,18,2]`. No event instruction is skipped and no synthetic battle or
destination scene is installed.

## Controls and exact gate timing

BattleScene increments scene counter 0x7dbc, reserves soft controls 0,0 and adopts
the requested scene state before Main. BattleMain then clears the blend overlay
work 0xd4..0xe3 and touch bytes 0x6e78..0x6e7a. MenuWidget clears its result/consumed-input
state, performs the reached neutral input path and updates the actual active
list. JobsMenuItemListControl clamps its scroll and decays velocity toward 0;
JobsMenuButton::Update is originally empty. List drag configuration is preserved
and does not become an automatic position animation. Auto comes from the actual
AUTO button selection and controls the Auto Mode button's active/visible bytes.
Auto's GameClass word 0x1c store is a separate service from ReserveSoft 0xa4/0xa8.

Live Auto is off and the opening supplies neutral battle input. Widget touch/key
dispatch remains an explicit boundary. CheckEscape's original phase test returns
zero at phase 0 before reading the escape button. Its phase 2 behavior is still a
native integration boundary; this milestone does not claim a complete Escape
port.

CheckEscape precedes IsBtlWait. The initial wait is timer 5/flags 6: bit 1 is the
timer and bit 2 is object movement. The movement query visits the real used
object list and tests active byte 0x19 plus moving byte 0x178. Auto-release byte 0x18,
object update enable 0x1a, model visibility and unallocated models do not decide
this query. The actual objects are stationary, so bit 2 clears on the first call.

| Main frame | Timer before/after | Flags after gate | Scheduler held | Completed Main counter | Scene counter |
| --- | --- | --- | --- | --- | --- |
| 4285 | 5 / 4 | 2 | yes | 1 | 11 |
| 4286 | 4 / 3 | 2 | yes | 2 | 12 |
| 4287 | 3 / 2 | 2 | yes | 3 | 13 |
| 4288 | 2 / 1 | 2 | yes | 4 | 14 |
| 4289 | 1 / 0 | 2 | yes | 5 | 15 |
| 4290 | 0 / 0 | 0 | no; retain before BattleScadule | 5 | 16 |

A positive timer still suspends the frame that decrements it to 0. The sixth gate
clears bit 1 and reaches the scheduler call. It does not complete another Main
tail, PaletteSync, group preparation or runtime frame increment. At the retained
boundary there are six gates and five completed Main frames. Retried ticks stop
before replaying the scene caller or any completed work.

The native wait routine also represents the original result-window, effect,
screen-layer, timed top-message, unfinished bottom-message and busy-work gates
in isolated contracts. Production movement/effect checks require native owners;
an unconnected owner is never replaced by an idle hook. The reached effect
manager is empty. Nonempty effect check flags remain explicit boundaries.

## Complete reached neutral Main tail

Each held frame still runs the original Main tail. Its order is:

1. StatusDispExec: reset the present actors' object status offset and low two
   display bits, preserving unrelated bits; the party barrier branch is separate
   from object position/shake work. Unported player floating oscillation retains
   its boundary. The original enemy floating branch assigns zero.
2. Execute direct effects at BC+0x28 and BC+0x30 when present. Both are null on the real
   path; a nonnull unported owner stops at that call.
3. Traverse standalone animation owners. The actual standalone list is empty.
4. Traverse the object manager in used-list order 31,30. The real objects cache
   current placement, prior offset, facing and base color before advancing their
   embedded animation clocks. Their execution counters increment once. Enemy
   template controllers remain separate and unexecuted. Moving or unconnected
   objects retain a boundary before partial traversal.
5. Initialize the local effect-event result twice, then traverse the effect
   manager. The actual list is empty and produces no blend or sound output;
   nonempty unported execution remains a boundary.
6. Traverse particles. The actual list is empty; nonempty execution is retained.
7. Execute actor shake 0x100, then assign present objects' offsets from 0x104/0x108 when
   actor byte 0x83d and shake bit 0 permit it, otherwise zero. This follows object
   caching, preserving the original one-frame offset ordering.
8. BtlBgExec executes background shake 0xe4 followed by screen layer A 0x50. Screen
   layers C 0x7c and B 0xa8 follow in their original order.
9. PaletteExec examines its event-mode word independently from PaletteSync's
   change flags. All reached event modes are zero; active unported palette
   events retain their own boundary.
10. Increment BC+0 with 32-bit wrapping and complete the frame. Outer
    GameClass::run then performs PaletteSync. Native draw-side enemy-group
    preparation follows once per completed frame, independently of repaint.

Active battle-message work, pending wait-pose restoration and live command-menu
execution remain explicit callee boundaries. On this startup path all are
inactive. The field tail never runs in game 4. The five complete frames add five
object executions/clocks and five group preparations; no ATB/status scheduler
tick or battle script is run.

The screen implementation consumes 40 existing ARM `shake`/`scrfx`/`bgexec`
records with unchanged expected outputs. Shake retains signed 32-bit counters,
axis order and the shared RNG source; screen layers preserve the original fade
and flash/repeat behavior. Source contracts exercise wrapping and cache-before-
shake ordering separately. Both live shakes and screen layers are inactive,
so the real five-frame continuation consumes no RNG.

## Retained owners and evidence scope

End current/requested 2/2, fade work 0x6df0..0x6dfb zero, phase 0, timer/flags 0/0,
BC+0 = 5 and scene counter 16. Sol remains member 0/actor 0/object 31 with
home/current/cached 400,80,0/flip 1. Enemy 48 remains actor 5/object 30 at 156,140,0/
flip 0. Their embedded clocks and execution counters are 6,6; templates remain 0.
Sol gauge 0/1440, enemy 1568/1568/front row, base 12, escape 59/debt 1 and RNG 0 are
preserved. Group 48/1 and hand-item handle 21 survive.

Installed background texture 12, Sol texture 14 and enemy texture 19 keep their native
owners. The same 21 persistent members, 640 item/512 magic/645 monster definitions,
Map 300 root/33 events, field actors/banks, generation 9 and captured field stage
remain owned. Painting and retained retries do not mutate or replace them. Full
battle HUD/menu/status drawing, playable commands, audio and field return are
still pending; labelled art inspection is the explicit desktop presentation
seam. No whole BattleMain ARM or Android raster parity claim is made.

Authority remains **FFOracle 0.13.0 / 35d1207868f7ef3b072d0d529b5b08a56b4bdb96**,
the canonical battle-core/scripts/resolution contracts and the unchanged original
decompile. The new source manifest pins 28 functions and verifies the already
frozen committed screen.py. No whole-action, AI, Fusion or win fixtures are
imported. All 150 whole-action records remain pending. Measured validation is
recorded in [the milestone report](../reports/battle-main-0.1.72.md);
[source/model pins](../reports/battle-main-source-manifest.json) and
[complete pins](../reports/battle-main-fixtures.json) keep source-derived tests
separate from the 40 existing isolated ARM records. The final Release/all59 CTest run passes (232.33 seconds); native battle2483/0/1554 and field920/0/3085/17 transports.314 hash references verify, and the actual mid-startup/battle/field previews were visually inspected.

## Next ordinary implementation

Recommended next work is phase 0's actual Sneak attack message. Start flags 26
select system message 0x10a. StartTopMessage(text, 30) uses message unit 32, so its
timer becomes 60; BattleMain's later timer update on that same frame makes 59.
The scheduler changes to phase 1 and sets wait flag 0x100. After the message wait,
phase 1 applies original wait poses to present actors before advancing to phase 2.

The first phase 2 script is enemy 48's init hook, not formation 1000. Actual bank 0
record 6787 has hook 0=67, so its entry is **PC 6854**, packet bytes
`07018000000b0100000007018000000b00000000ff`. It sets enemy and Sol no-death
byte 0x62f through BSC bank 1/key 0x8000, reselects enemy 48 and ends the mode 0 frame
through the real EndAction lifecycle. That dependency precedes formation 1000's
mode 100 main entry 108018/opcode 0x09. Canonical frozen `battle_scripts.md` defines the
bank 1 byte exactly. Phase 2 also needs the original CheckEscape integration.
These are ordinary Astra contract implementation tasks;
no new Opus semantic question was found. Original HUD/menu rendering is a
reasonable alternative milestone when choosing the next user-visible step.
