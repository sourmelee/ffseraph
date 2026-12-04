# Imperial camp map options, 0.1.300

The File 2 continuation completed all four slum favors, the imperial camp
ambush, Diana's rescue and the commander battle, then recruited Matoya.
It operated the vault bridges and three gate levers, defeated Formation 149
in the hideout and completed the return through Gardenia. The original
File 2 remains byte-identical. Recovery was applied to working copies only.

The north exit from Map 507 entered Map 511 at (35,13), frame 1468141.
The exact pre-failure session restored state `11103891651586531924`
and the following neutral input stopped in common event 269, block 11,
offset 13553. The unchanged source is
`build/campaign-file2/v299/fort-back-door/stopped-session.ffsave`, SHA-256
`1d9ba36a9ec75c542c63ff466c063d4191893251687a31ad607ead9b33da6bb5`.
An uninterrupted crossing through Map 507 reproduced the same error.

Map 511 event 0 uses selector `0x20` and value `0x100`. Android ARM changes
the Teleport option at `dc30`. FFSeraph also changed the camera clamp and
wrote the result to `GetReferenceMap` type 1, index 0. This enabled vehicle
placement in common event 261 on a map without a vehicle actor. Index 0
now reads the terrain option at `dc31`, index 1 reads `dc30`, and the map
camera continues to read `dc32`. The original missing-actor guard remains
in force.

The ARM differential verified eight set, clear and combined packets and
the branch outcome for common event 261. It also checked the exact packet's
independent effects on the Teleport destination check and X/Y scroll.
The original binary SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The local ARM reproduction is `build/campaign-file2/v300/field_map_flags_arm.py`.
The old 0.1.254 fixture remains byte-identical. Older journals replay with
their historical option behavior, then adopt the current owners at resume.

Android and converted Mobile verified the exact stopped prefix, completed
the failed input and returned to the world at frame 1468240, tile (164,72),
state `16711467064178028803` and RNG draw count 306337. The migrated
session restored again at that exact state. The original 0.1.254 Gypsy
session also verified, rendered and resumed. The 256 ARM map option
profiles, 129 camera checks, 97 overhead checks, 68 lifecycle checks and
1,024 field magic checks passed.

The healed command-hall handoff is in portable **File 3** and in
`build/campaign-file2/v299/fort-through-command-hall/imperial-camp-commander-healed.ffsave`.
Android and Mobile agree at frame 1467722, persistent state
`14387955229800375415`. File SHA-256 is
`70286061546c4bcc3f1b54f9fed019579933a7a7e6b52c667c93d6a9c750d543`.
