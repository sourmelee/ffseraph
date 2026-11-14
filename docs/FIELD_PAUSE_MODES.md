# Original field pause modes - 0.1.51

Continuation0.1.54: the real [battle handover](FIELD_BATTLE_HANDOVER.md) now supplies
ModeBattlePause's native callback. Actual effect6/45 owns32 ticks, releases4273,
requests game4/return3/Map300 and retains4274 before BattleSceneInit/InitBtl.
Full pause fixture link snapshots and battle return remain pending; field_scene's
prescribed-callee scope below is unchanged.

Authority: frozen FFOracle35d1207868f7ef3b072d0d529b5b08a56b4bdb96/v0.13.0,
contract_ffseraph_event_vm A.2 and modes.py, with all200 unchanged field_scene
records. Source SceneMain97582, UpdateMode, ModeMenuPause99929,
ModeConnectPause100244 and ModeScenePause100317. No duplicate Opus research.

Native field_modes owns previous/current/next mode protocol, parameters, per-mode/
field/main/pause counters and menu hold scalars. Family changes reset original
pause counters; menu family writes variable0:[constant28], battle family clears
its two start words, init family clears field/main counters. Signed32 counters
wrap. SceneMain calls softkey presentation, current-family routine, deferred
minimap synchronization, three counters and the hold countdown in original order.

Menu pause waits seven frames before entering sub-state1. The next call invokes
MenuInit using the original binary table0x318d04 =0,7,13,15,11, or the appropriate
save/other-menu provider, then requests0x31000. Game-level menu frames run instead
of SceneMain. On return, end mode sets flag0:[constant24], queues type0x20/parameter0,
refreshes the control member, resets menu wait/hold work and requests main_main.
The end trigger remains queued until the next main MoveEvent; waits do not consume
matches and the whole event-pass queue is discarded afterward.

Connect and scene pause native branches follow the existing contract, including
connect title/result selection and message/BGM wait with the150-frame bound. Live
providers for those services are still absent: their actual invocation refuses.
Init/main/battle/end routines are explicit callbacks, not silently acknowledged
unsupported phases. The real host uses the existing map lifecycle/main runtime;
battle/end remain explicit boundaries. Android softkey widgets are a PC
presentation seam; native simulation does not invent their input or effects.

All200 complete frozen scene records pass native replay:17 state words, hold byte,
flag/variable banks, ordered/capacity-limited triggers, prescribed helper calls and
arguments, and exact diagnostic counts. The original gate prescribes menu/save/
connect/message/sound/minimap/softkey/main/init/battle/end callees; replay retains
that scope. It is not whole field_frame, full MenuInit/render or battle-return
verification. Only scene is promoted; field800/0/3025, message+screen+scene pass.

The actual name entry at3817 invokes this protocol. Menu opens3826, default Sol
confirms4000, game-level menu closes4005, pause end executes4006, root resumes4007.
Actor words/controllers, field counters and far work freeze during menu frames.
The player image/animation is refreshed from real active-party position0 on end.
GetControlMemberPos150330 selects the first occupied group slot (or0 when empty).
Read [name ownership](FIELD_NAME_ENTRY.md) and [validation](../reports/name-menu-0.1.51.md).

## Chapter-end connect pause (0.1.210)

Event op `0x61` is `SetConnect(type = byte 2, scenario = byte 1)`
(`libjniproxy.so_new.c`:140822, 124322): connect mode `+0xfbb0` = 0, next mode
`+0xfbb4` = 1, wait kind 0xa, field mode 0x50000. The pause then runs
`MoveConnect` each frame until it reports done and queues `connect_end` (0xb);
the next mode is main when `+0xfbb0` is 0xb, otherwise the title
(`ModeConnectPause`, c:111819; FFOracle `formats/events.md`). Confidence HIGH
for the op, the wait and the mode sequence (decompile plus the FFOracle ARM
trigger table).

`MoveConnectCertify` (c:124364) is the retail chapter-end menu: list items
"Next chapter" and "Save" (system messages 0x215 / 0x216), system buttons
"Shop" and "To title screen". "Next chapter" succeeds when
`IsPaymentItemEnable` is true, otherwise it offers the store.

FFSeraph 0.1.225 presents the two list choices on Map 9. **Save** displays the
localized notice (0x213 with chapter label 0x219 + scenario), enters state 7
and opens the numbered native save scene after confirmation. Returning from
the slot scene leaves the current choice selected. The native file loads
through retail init_load. At the saved tile (1,1), the same boot-7 root runs
the lead-in and reopens the gate. **Next chapter** enters state 0xb and lets
the suspended field root resume. Shop and title buttons are outside this
desktop menu. Older replay prefixes keep their automatic 1 → 2 → 0xb path
through a replay profile; other connect sites retain their existing behavior.

First retail use: Map 9, event 1, block 10 (`61 00 00`), the end of the
Prologue. Save states that stopped at "Unimplemented field opcode 97" keep
that boundary on replay. Test: `chapter_gate_contracts`.
