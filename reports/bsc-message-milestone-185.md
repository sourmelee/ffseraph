# Shared battle-script messages and sound in 0.1.185

The native battle VM now handles `MSG`, `MSG_CLOSE`, `MSG_WAIT`, `SE`, and
`SE_0`. `MSG` reads the authored message ID from the battle-script section
at header offset `0x10` of `system_message.msd`. Ordinary system messages
retain their separate section at offset `0x04`. The VM uses the existing
top-message buffer, scaled timer, and secondary sound reservation.

FFOracle's `ffd/battle/bsc_exec.py` and the original `BattleScriptExec`
establish the signed ID, duration 40 or held duration −1, active-only
close, and conversion of a held timer on wait. The corresponding Android
AI fixture is `tests/fixtures/action_oracle_ai_vectors.json`, SHA-256
`28d36ef4bcc68fa3d4e53be22a432bfc1a5b6b57440ce807b009ae24cb7155f9`.
The native tests cover exact work bytes, continuation PC, held and timed
waits, sound IDs, and truncated operands. A scene contract verifies the two
localized tables independently.

## Debug save replay

| Command | Old stop | Live result |
| --- | --- | --- |
| Riposte 33 | Opcode 12 at PC 144985 | Displayed its stance message and returned through the action at frame 9481. The triggered counter requires a separate hit scenario. |
| Backup 36 | Opcode 12 at PC 145221 | Displayed its message and returned at frame 9529. The ally follow-up requires a subsequent attack. |
| Clarity 38 | Opcode 12 at PC 145785 | Displayed the failed-roll message and returned at frame 9387. The successful MP path requires the script formula owner. |

Opening Preview verified the archived Clarity stop, retried its failed tick,
and rendered its message at frame 9302. A newly captured message checkpoint
replayed and rendered the same frame. The focused audit saves paired stop
checkpoints and message/return checkpoints under `build/bsc-message-185`.
The driver now waits for the submitted command's own action root. An enemy
hit that only moves the caster home no longer ends a spell trial early.

## Corpus

All 4,580 existing cases were rerun with the new script presentation owners.
64 contexts across 31 scripts passed their previous first boundary. These
had stopped on `MSG` (58), `MSG_CLOSE` (2), or `SE` (4). The new first
outcomes are 26 yields, 22 scene dependencies, and 16 later unsupported
boundaries. Isolated learned spell admissions remain 68. The census story
metrics match the preceding run. No story checkpoint was advanced.

To reproduce the focused routes, use `ffseraph_battle_sweep --debug-jobs`
in `live-focus` mode with the saved battle-menu prefixes and a
`focus-live-cases.txt` containing `prefix actor-slot command-id spell-id`.
The `generic-presentation` mode of `seraph_battle_capability_probe` runs
the same 4,580 requests as the preceding census while binding the new
localized message and secondary sound owners.
