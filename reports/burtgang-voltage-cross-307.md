# Shango's Voltage Cross, 0.1.307

Shango's Voltage Cross uses the shared battle-script runner for bank 1
script 470. The original restores the preset targets, casts payloads 470
and 42 without additional MP payment, and waits for effect 297 before the
damage and apply phases. The script sets and clears the status modifier
around each payload. The retired archive boundary remains reproducible.

The hash-pinned original Android `BattleScriptExec` verified the ordered
payload requests, caster and target, modifier scope, effect and phase
yields with damage stubbed. In a separate comparison, 84 original ARM
`SetActionMagicAttack` actor images and RNG counts matched the existing
FFSeraph damage owners for payloads 470 and 42. The full native battle-script
suite passed, including the retail sequence regression. See the local
logs `build/campaign-file2/v307/voltage-arm.log` and `script-test.log`.

Both asset sets restored exact state `17040129607519316353` at frame 1623777
from the Formation 158 stop. The cast queued -3964 HP against Gawain,
advanced RNG from 338674 to 338677, and left Shango at 6250 MP. The probe
rendered battle frames during the cast. Gawain fell to 0 HP and the script
retired at frame 1623889. At frame 1623994 both versions reached the same
state `6771414389971109847` and faulted during battle-scene teardown with a
remaining effect texture binding. The neutral retry is preserved in
`build/campaign-file2/v307/shango-android/stopped-session.ffsave`, SHA-256
`ab07bfe31e663402a4ab0df944a61a8fb7bbb58906c643ca2b8cb65315710b46`.
The latest ordinary portable save is File 10, before the castle escape.
