# Native enemy initialization and formation monitoring (0.1.74)

Current 0.1.88 (2026-10-19) implements the four bank-5 byte flags at
BC+0x6e0c, 0x6e7b, 0x6e7c and 0x6e7d, including raw reads, canonical writes
and high-nibble aliases. The actual automatic Counter route now passes the
former 4951 / Map 300 / PC 6895 / opcode 0x07 / owner 5 boundary. Packet
`0705800101` clears BC+0x6e7b; the original F0 then requests phase 6. No forced
ending or battle result replaces the script.

This route completes scene handover at 4972 (operation 4971), preserving
Sol HP 40/MP 21, result 0x100 and RNG 230. Actual Map 300 reload completes by
4975 (operation 4974) with fresh roots; story FullHeal completes at 4976
(operation 4975). Real Diana/Glaive joins and the pending Map 301 request
continue to 7617 / generation 11 / event 1 / block 2 / payload 232 / opcode
0x76 (`76000000`, ShowHelpDialog). The earlier Attack/cancel route still reaches
the same boundary at 7977 with result 0x200/RNG 144.

Nine native script groups pass, including four added byte-flag groups. Frozen inputs and
vector inventories are unchanged; this is no whole-BattleScriptExec verification
claim. See [byte-flag semantics](BATTLE_BYTE_FLAGS.md) and
[checkpoint validation](../reports/battle-byte-flags-0.1.88.md).
Earlier checkpoints below remain historical.

Historical0.1.76 executes actual TARGET2 and enemy Attack1 request, retaining4357
before ChrActionExec. See [current request scope](BATTLE_ACTION_REQUEST.md).
Earlier checkpoints below remain historical.

Historical0.1.75 continues the actual opening through its first enemy turn, retaining
4356/Map300 atPC6821 TARGET02. See [current turn scope](BATTLE_TURN.md).
The checkpoint described below remains historical.

The actual opening continues from4351/Map300/generation9/game4, phase2 before
BattleScaduleMain. The pending encounter remains formation150, with enemy48
and Sol from the original field party. The native implementation runs its
initialization hook and formation1000 monitor, then retains4353 immediately
before CalcBattleFieldParam. This is an implementation boundary covered by
the frozen FFOracle handoff, with no new Opus research question.

## Original order and frame protocol

Main evaluates the original ATB hold rule before scanning initialization flags.
Hold does not suppress actor initialization; it gates the formation monitor.
The party partition is the existing five-slot g_ActivePartyCount, separate from
the present-player count1. Each slot0..12 is marked initialized before testing
presence or starting its hook. A successful hook start ends that Main pass.
Retained start/execute services preserve their continuation and earlier stores.

At4351, slots0..5 are marked. Present Sol0 has script−1: BufferControl::Get
still caches the existing buffer, then rejects the entry. Enemy5's script48
record6787 has hook0=67, giving PC6854. StartBattleScript pushes the original
44-byte frame, sequence0, requested mode0, owner/selected/attacker5, opcodeFF
and target words−1. It clears81c8 and owner174. It acquires no buffer reference.
The new script executes on the next frame, after this frame's complete Main tail.

At4352, CheckActionWait sees that script frame. ChrActionExec's original
pending_count<1 guard returns0; active action work remains unsupported.
BattleScriptExec then runs the real packets without a commands-per-frame limit:

| PC | Packet | Native result |
| --- | --- | --- |
|6854|0701800000|Selected enemy5 byte62f=1|
|6859|0b01000000|Select actual present member0 / Sol0|
|6864|0701800000|Selected Sol0 byte62f=1|
|6869|0b00000000|Reselect frame owner5|
|6874|ff|Real mode0 frame pop|

Encoded8000 is read as signed−32768; bank1 binds directly to the selected
physical actor's no-death byte62f. The frame owner remains5 across SELECT.
Party/enemy lookup includes actual present actors, including present KO actors,
and excludes absent placeholders. It reads native life/status/bank owners.
Existing isolated ScriptMachine contracts remain intact through a small optional
actor-flag binding and selected turn-count read at19c. The native parameter0
read preserves signed words; other parameters keep the existing life-stat
fallback or their explicit unsupported boundary. No isolated fixture end-action, action-queue or RNG stubs
are installed in gameplay.

Original script execution uses a local cursor. Dispatch stores current opcode
before handling it; SELECT updates the frame's selected word. A yield/return
saves the continuation PC. FF mode0 invokes neither ATB reset nor death and
pops only81c0: the stale frame retains savedPC6854/opcodeFF/owner5/selected5.
Sequence0 survives until the next CheckActionWait lowers it. Busy completion
clears bit16 only on a non-yield return; bit17 requests the separately retained
CheckBattleEnd callee. Successful earlier calls are not repeated on retry.

At4353, initialization finishes slots6..12. Main starts formation1000 mode100
on first present owner0 at actual record108010/main108018. It executes ten
IF/SELECT/FF instructions: Sol's turn count0 is below4; enemy HP43/43 and Sol HP71/71
are both100%, so neither is below30%. Neither control-flag/F0 exit branch runs.
The mode100 frame pops with savedPC108018/opcodeFF/owner0/selected0. Main clears
monitor flag4 and retains before CalcBattleFieldParam, without acknowledging it.

## Proven ownership and retained boundary

The same object31/actor0/member0 and object30/actor5/enemy48 stay active,
non-auto-release and drawable at400,80,0 and156,140,0. Their textures14/19,
animations, background12, palettes and pools are preserved. Completed Main
frames/groups68, gates69, BC counter68, scene counter79, object executions69,
embedded clocks3; templates stay0. Scheduler calls4 complete; Main continuation
stage7 retains after the monitor. All13 init flags are1, script top−1/sequence0,
both no-death bytes1; wait0/flags0 and gauges0/1440,1568/1568 survive. RNG0.

The same21 persistent members,640 item/512 magic/645 monster definitions,
field root33 events, actors/banks/wallet300/0 and captured Map300 raster survive.
Last field source remains4238/common257/block11/payload406/op50, packet
5001000001000101000201000301000401000501000600. No combat or field return runs.
The desktop remains a labelled art preview; HUD/input/audio are separate seams.

## Evidence limits

Gameplay inputs stay frozen at FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
Nine original source slices and13 ordered checks supplement existing scheduler,
buffer-owner and battle-script authority. No new vector family or altered output.
Eight existing StartBattleScript records use the native parser and unchanged
ARM projections. The exporter omits cached pointers and most packed-frame
words; those words are checked separately against source-derived expectations,
not presented as ARM evidence. Full exported BC/actors/member/RNG/hooks/targets/
queue/loot state is compared; only omitted pointer/frame fields are normalized.

Five native Main groups, five script groups and six scheduler-driver groups
are distinct from whole-family ARM conformance. All8 endaction,16 scadule,
24 sched,16 schedauto and150 whole-action records remain pending. Generic
ATB/death/action/RNG handlers and unsupported instructions retain exact native
PC/opcode/state. This does not establish whole-BattleScriptExec or whole-Main
verification. Event scripts must still be rebuilt on eventual battle reload.

See [validation](../reports/battle-script-runtime-0.1.74.md),
[pinned inputs](../reports/battle-script-runtime-fixtures.json) and
[GitHub Desktop comment](../reports/commit-0.1.74.txt).
