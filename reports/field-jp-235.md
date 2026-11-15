# Scripted JP awards in 0.1.235

Field opcode 0x73 now gives JP to the selected member or all eligible
members in the original 24-member table. The instruction supports indirect
member and amount arguments through bank 2, honors the original enable
bit, and clamps JP to 0–255. It neither waits nor consumes RNG. The
Android packet census found 160 occurrences across scenario packs.

The native field VM test covers direct and indirect awards, signed
indirect loss, both clamps, disabled members, and the retained legacy
opcode boundary. Its cases use FFOracle `94b763ed` ARM vectors in
`tests/fixtures/field_prog_vectors.json`, SHA-256
`a9b722c540d5a7ea0268bb36ccea074708b72dbe9c2c946bb68efd87fb1b5880`.
The FFOracle progression suite passed all 200 frozen vectors.

An isolated retail Map 2902 entry at (1,1) ran its boot script on both
asset sets using a copy of recovery 518. Its first four members went from
0 to 5 JP. Both runs reached frame 317745 with fingerprint
`3542521764259320948` and 55020 field RNG draws. The cutscene then stopped
at opcode 0x55, event 0, block 24, file offset 336. This was a controlled
entry, separate from the ordinary Save 8 campaign drive.
