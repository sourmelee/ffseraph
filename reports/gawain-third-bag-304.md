# Gawain's flashback and the third inventory bank, 0.1.304

On the Mt. Wells File 7 route, Map 1130 event 12 block 3 requests item
bag 2 through field opcode `0x71`. Version 0.1.303 rejected the third
wallet and global knowledge tables even though it owned the third item
inventory. The original bag switch keeps the active party side independent.

The runtime now owns the original three wallets and shared ability and
magic tables. Opcode `0x71` selects the same bank for these owners and the
item inventory. Native saves use a required `BAG3` chunk when third-bank
gil or knowledge needs to survive a load, including an active empty bank.
Existing two-bank files retain their encoding and historical fingerprints.
[Save contract](../docs/NATIVE_SAVES.md#third-inventory-bank-bag3-01304)

The pinned Android ARM binary passed six bag-switch and restoration
comparisons, eight wallet comparisons and four shared-learning comparisons.
The source and log are `build/campaign-file2/v304/third_bag_arm.py` and
`third_bag_arm.log`. The binary SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

Android 1.2.0 and converted Mobile both restored the exact 0.1.303 stop at
frame 1527005, fingerprint `8799037819047840498`. The next tick selected
bag 2. They played Formations 152, 153 and 154, including the last battle's
scripted finish, sampled over 100 battle frames per import, passed the map
effects and restored bag 0 at frame 1531983. Both original-route wallets
kept their balances. Both runs proceeded through Map 1140 and returned to
the controllable camp at Map 707, tile (6,7), frame 1534512, fingerprint
`11936264516769385357` and RNG cursor 320337. Logs and native checkpoints
are under `build/campaign-file2/v304/flashback-{android,mobile}`.

The native save suite passed third-bank selection, summaries and
round-trip, retention of inactive third-bank data, required-chunk and
invalid-selector rejection, and prior chapter and legacy captures.
The field wallet suite passed 163 checks. The victory reward, shop,
battle-script, map-lifecycle and archived random-encounter suites passed.
The archived live route checkpoint also reproduced the original state
before the corrected tick.
