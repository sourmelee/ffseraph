# Nested party Attack scripts in 0.1.189

The battle VM routes an explicit-target command 1 request on a pending
party action through the existing physical Attack owner. It uses the
current target pass, applies the script's attack modifiers, and checks
enemy position after pushing the child. The script yields until the
child finishes. FFOracle models this branch in `ffd/battle/action.py`
under `bsc_set_action`. The native owner already has ARM comparisons in
the scripted physical and strike fixtures. The new VM contract covers
the active child wait, return to the original script, and legacy stop.

Mug's job command and the Nab Gil F-Ability both use this path. Their
scripts own the physical-hit condition and award attempt. Nab Gil's
decoded cast record also fits the already supported scripted physical
spell shape, with its own script and six-MP cost.

| Debug specimen | Archived frame | Return frame | Target HP | Caster MP | Result |
| --- | ---: | ---: | --- | --- | --- |
| Mug, command 31 | 9433 | 9577 | 20 → 0 | 89 → 89 | One Antidote, stack already at 99 |
| Nab Gil, spell 157 | 9282 | 9470 | 20 → 0 | 89 → 83 | Wallet 312 → 313 gil |

Both formation 3 archived stops reproduced their exact failed and
pre-failure states. The retried routes each ran one physical child,
observed the hit before the award, and replayed the final input journal
to the same state. The separate Debug menu trials completed both
actions from selection. Opening Preview also rendered Nab Gil's
authored result message.

The 4,580-context census advanced one spell preflight, Nab Gil, for 89
admitted IDs of the 211 learned survey. The isolated script probes
still stop at earlier scene dependencies or run without a live action
parent. The story metrics matched the prior run. All five focused
Release contract suites passed. The strike test fixture now constructs
a fresh effect scene in place so the original comparisons build with
the current field effects type.
