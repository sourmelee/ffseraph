# Shared elemental barriers in 0.1.188

The original spell effect kind 4 queues the magic ID on the hit target.
Damage resolution then installs its mode, element mask, and hit count.
The existing elemental damage owner handles half damage, immunity,
absorption, and charge use. FFOracle specifies this path in
`docs/formats/battle_resolution.md` and models it in `ffd/battle/magic.py`
and `ffd/battle/status.py`. The native damage contracts exercise all three
barrier modes, including the pending-result and cleanup phases.

## Debug battle proof

All eight learned Res. Element spells, IDs 234–241, returned through their
submitted actions in the Android Debug formation 3 replay. Each cast paid
its authored MP cost once. The old Barfire failure verified and retried
through the first previously unsupported tick in Opening Preview.

Starting from the Debug save, equip Res. Element and Black Magic Lv8 on
Sol and enter formation 3. Barfire cost 24 MP and gave Sol and his ally
one Fire barrier charge each. Blizzard on Sol dealt 108 damage and left
both charges intact. Fire dealt 53 and spent only Sol's charge. The next
Fire dealt 107 while the ally still had their charge. The final native
input journal reproduced the same state at frame 10575.

## Census

The 4,580-context retail census advanced 17 cast preflights. Learned
admissions rose from 80 to 88 of 211. Internal records 256–264 reached the
shared cast service. Their isolated item-mode probes moved to the existing
item consumption guard. Those nine internal records have contract and
preflight coverage, while the eight learned records have live input proof.
All other probe rows and the story metrics matched the previous census.
The Release damage and spell contract suites passed.
