# Enemy spell follow-up

The 0.1.318 lab stopped on all five spells at the family boundary. The 0.1.319
lab followed two scheduler actions per spell using the target modes from the
retail AI. It tracks the action sequence across payload changes and follows
Eject’s two transfers through the return of both command 46 actions.

| Spell | Shared path exercised | Party HP in the lab |
| --- | --- | --- |
| 328 Zantetsuken | Set-HP payload and conditional death | 2020 → 1 |
| 445 Eject | Command transfer and script 846 damage/apply phases | 2020 → 1500 |
| 489 Transfusion | Caster HP write and target full recovery | 2020 → 2020 |
| 502 10000 Gs | Set-HP payload with formula 6 spread | 2020 → 2 |
| 503 Pandora’s Box | Backdrop palette event, waits and elemental hits | 2020 → 1974 |

The lab substitutes the AI selection in a copy of the loaded script buffer
for bank 0 Formation 1. No retail files or saves are edited. The unmodified
AI of bank 5 Formation 202 also ran through the previous Eject stop and left
the battle phase in the formation sweep. Nine retail AI action contexts use
the five spell IDs.

FFOracle 0.43.20 and the original ARM implementation supply the action
semantics. The payload comparison uses `BattleClass::SetActionMagicAttack`
from Android ARM, SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
All 4,746 images and RNG counts in the existing all-payload matrix match,
including 42 each for 328, 388 and 502. Before the formula 6 correction,
36 of the 502 comparisons differed in RNG count. The focused fixture keeps
nine of the frozen comparisons. For command transfer and backdrop fade, the
implementation follows `BattleScriptExec` 0x68 and 0x18/0x19 using the
existing command scheduler and backdrop palette event. A rendered comparison
of Pandora’s Box against the original remains to be done.

The 45 previously admitted enemy spells passed their live lab regression.
The Formation 176 actor-less palette stop remains open under FFOracle
unresolved question 8c. The full formation census was not rerun here.
