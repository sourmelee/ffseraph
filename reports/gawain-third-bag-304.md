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

## Castle Burtgang checkpoint

From the flashback return, the Android route descended Mt. Wells, visited
the Berth inn and sailed with Lugae. Sarah crossed Mt. Burtgang and
completed the flashback on Maps 910–912. The castle ambush restored
control to the main party, which used the underwater passage and opened
the lower castle gate. The hall encounter, Formation 151, returned at
frame 1581111. Sarah and Gawain joined the party and the original script
awarded 5 JP. The ordinary endpoint is Map 1110 at (14,11), frame 1583058,
with state `11346032280523738083`. It is stored at
`build/campaign-file2/v304/burtgang-formation151/map-1110-route.ffsave`.

Portable **File 8** is a healed copy with all five members. Both asset
sets loaded and rendered it, with matching persistent fingerprint
`14249549084135329842` at frame 1583100. Its SHA-256 is
`f98b0617ecc51b5fdb24b231d7037c61d7683d8c566736fcdc2199d79eb4c396`.
Portable File 7 round-tripped byte for byte with the new reader. Version
0.1.303 rejected a test file containing required third-bank data as
expected. Existing portable slots were verified by hash when deploying
0.1.304 and adding File 8.

## Styx boundary

The Android route continued from File 8, defeated Ghost Knight in the
east wing (Formation 155, field return at frame 1589727) and Ghost Rider
in the west wing (Formation 156, field return at frame 1600769). The
rendered battle probes sampled 36 and 43 frames respectively. Both wing
switches opened the central seal. At Map 1125, the two lower switches
opened the bridge to the north exit. The party reached Map 1141 without
an engine stop.

Portable **File 9** is the healed ordinary save before Styx, Map 1141,
tile (11,33), frame 1610256. Android 1.2.0 and converted Mobile both
loaded and rendered it, with persistent fingerprint `17728804638570273941`
at frame 1610298. The SHA-256 is
`e3d82324b0a50157a9a011d2e1121aca7af2281971b578ca95bd6df70ac9de59`.
The installed File 8 and prior slots were verified by hash when that
file was added.

The normal approach to Styx starts Formation 157 at frame 1612049. Both
asset sets reproduce `Spell 469 execution requires its native family owner`
at frame 1614012, exact pre-input state `16134980711779556483`, with 3,756
recorded inputs and a neutral retry. The preserved ordinary-anchor session
is `build/campaign-file2/v304/burtgang-styx/stopped-session.ffsave`, SHA-256
`5a3cf58f60eb04cf228b52ee8f3631814feeb83fe4017b65b00ac853b23572cc`.

The original bank-1 script 469, Siren Song, saves the preset target list,
then resolves its Toad, Mini, Silence and miss branches per target. It
will need verification of list restoration, RNG draws, status acceptance,
effect selection, and normal battle return before admission. The current
stop is at action admission, before the script executes. The route remains
in Chapter 3, story bank 8.
