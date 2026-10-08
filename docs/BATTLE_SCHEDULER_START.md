# Battle scheduler startup on the real opening (0.1.73)

Current0.1.76 executes actual TARGET2 and enemy Attack1 request, retaining4357
before ChrActionExec. See [current request scope](BATTLE_ACTION_REQUEST.md).
Earlier checkpoints below remain historical.

Historical0.1.75 continues the actual opening through its first enemy turn, retaining
4356/Map300 atPC6821 TARGET02. See [current turn scope](BATTLE_TURN.md).
The checkpoint described below remains historical.

The same real New Game encounter continues from **4290/Map300/generation9/game4,
phase0 before BattleScadule**. It stops at **4351, phase2 immediately before
BattleScaduleMain**, source64235. The original field PC remains4238/common257/
block11/payload406/op0x50, packet`5001000001000101000201000301000401000501000600`,
operands`[150,0,0,2,31,18,2]`. No event or encounter is replaced or skipped.

## Original reached order

BattleMain's caller and controls precede CheckEscape and IsBtlWait. When released,
BattleScadule first tests DamageActionExec (actual7db0=0 →idle), then only calls
ReflectionDamage if7db4 is nonzero (actual0). CheckActionWait scans all13 pending
entries regardless of actor presence/pending_count, and all declared script stack
frames. Actor depth−1 reads the preceding physical sequence record. The current
sequence8130 may lower to the highest sequence, never rise. A busy result retains
before ChrActionExec/BattleScriptExec. Only the busy branch can call CheckBattleEnd;
this idle path preserves flags7df0. Idle control bit14 clears before dispatch.

Phase0 chooses system message109 if start bit0, else10a if bit1, else10b if bit2.
Actual flags26 choose10a. GetSystemMessage supplies the existing retail message
buffer; StartTopMessage receives duration30. Positive signed duration scales with
32-bit wrapped msgunit multiplication and truncation toward0 by16, minimum1.
Nonpositive operands survive. The 256-byte C-string owner includes its NUL and
preserves unused text bytes/padding; active7c6c=1, timer7d70=60, marker7d74=−1.
Wait flags gain100. Only an unset timer−1 uses the separate duration40 fallback.
Wide stores zero6e04..6e0b and set phase1/step0 at6dfc..6e03.

The top-message timer runs after bottom-message/command-menu handling and before
StatusDispExec/managers. Active positive timers decrement; reaching0 hides the
message on that frame. Inactive/0/−1 timers do not tick; timers below−2 increment,
while−2 waits for touch-up and reserves SE1 before closing. Wait100 is consumed
by the earlier next IsBtlWait call, so the closing frame still holds phase1.

Phase1 traverses present actor slots0..12 and calls the already implemented
SetChrWaitAnim using real bound objects/models/palettes. Actual order0,5. It does
not recreate objects or move/tick them. The normal sequence selection resets
clock0, restores original facing and status display, then sets phase2/step0 and
zeros both phase timers. The ordinary Main tail then advances embedded clocks1.

Phase2 CheckEscape reads the owned ESCAPE button: unselected or bottom-message
active, with control bit0 clear, returns0 unchanged. Menu depth6e18 is not part
of that condition. Active escape/cancel remains unsupported. An enabled phase2
command menu with6e0d=0 and equal queue head/tail needs no callee; active menus
retain before BattleMenuExec and nonempty queues retain before native pop/setup.

| Frame | Reached state | Completed Main / scene counter | Clocks / executions |
| --- | --- | --- | --- |
|4290|Install60, same-frame timer59, phase1/wait100|6 /16|7,7 /7,7|
|4349|Timer0/inactive, phase1 still held by wait100|65 /75|66,66 /66,66|
|4350|Release wait100; real wait poses0,5; phase2|66 /76|1,1 /67,67|
|4351 retained|Neutral phase2 gates and scheduler idle prefix; before Main handler|66 /77|1,1 /67,67|

Completed per-frame tail, PaletteExec/Sync and enemy groups retain the ordering
verified by [BattleMain](BATTLE_MAIN.md). The retained4351 frame has no tail,
outer palette synchronization, group preparation or runtime increment. Retry
stops before caller replay. Scheduler phase1 also records successful actor poses
so an isolated retained later actor cannot repeat an earlier mutation.

## Ownership and evidence scope

The same actor0/member0/object31 and actor5/enemy48/object30 remain active,
non-auto-release and drawable. Positions400,80,0 and156,140,0 survive; flip0/0 is
the source-defined wait-pose result. Textures14/19, original background12,
member/table owners, field root33 events, field actors/banks/wallets and captured
Map300 raster remain. Gauges0/1440 and1568/1568, escape59/debt1 and zero RNG survive.
Templates stay unexecuted. Status-visible byte505 becomes1 while status mask834
remains0. BGM31 is reserved; playback is unknown. No script/combat/field return.

The frozen FFOracle0.13.0 commit35d1207 and all expected fixture outputs are
unchanged. Native CheckActionWait genuinely satisfies8 existing actwait records.
All16 scadule caller records need unsupported damage/action/script/result paths
and remain pending; these initiative branches do not promote that whole family.
All150 whole actions remain pending. Native message4/scheduler5/controls7 source
groups and16 pinned decompile slices remain separate from ARM totals.

TopMessageDraw's plain marker<1 branch places a640×32 window at0,0 with alpha160
and white text centered320,16 (flags0x12). The desktop preview draws that banner
without mutating gameplay. Its Windows font/window artwork is a presentation
seam, not original raster parity. Positive icon markers and full original HUD
remain explicit unsupported paths.

Release/all61 CTest targets pass (263.55 seconds), with327 core/302 field/62 walking/792 collision/553 actor checks and68 lifecycle cases, zero failures. Native inventory2491/0/1546; field920/0/3085/17 transports. All16 scadule drivers and150 whole actions remain pending.330 frozen hash references verify (325 implementation/5 prior review; not unique inputs or tests), and allthree transport manifests are unchanged. The active message and both960x736 final battle/field previews were inspected; diff checks pass. Opening executable SHA-256: ffeb8738509cf48ce7abd968d9dfe31b27d3f2d743340ebd7587ccf38f7967d4.

[Reproducible report](../reports/battle-scheduler-start-0.1.73.md).
Next ordinary task is real BattleScaduleMain/first enemy init hook execution,
followed by formation monitoring and turn scheduling. The existing frozen
contracts cover this; no new Opus research blocker has been found.
