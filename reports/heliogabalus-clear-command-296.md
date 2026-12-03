# Heliogabalus Clear Command, 0.1.296

Bank-0 script 296 invokes `CLEAR_COMMAND` (0x69) at PC `0x8f39` before
the scripted end of Formation 122. The opcode now calls the same command
queue, guard, timed boost and ATB owners as the existing ATB reset status.
The script entry bypasses status immunity. Slots outside 0–12 are ignored.
The opcode advances one byte and does not yield. Archived last-tick failures
retain the original missing-owner boundary.

Twenty-four original Android ARM comparisons matched FFOracle on the
queue contents, guard and timed boost state, invalid slots and ATB state.
The original binary SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The native BSC suite passed the selected-actor and invalid-slot cases.
All 1120 existing ARM control and interval cases passed.

Android 1.2.0 and converted Mobile both restored the exact prior state,
`754196600322330886`. The neutral retry cleared actor 2 at frame 1325498,
restarted ATB at 0/1792, and left the battle RNG at 281768. Formation 122
returned to the field at frame 1325528, persistent fingerprint
`5083166974469910761`. Both routes then entered Formation 123 at frame
1325952. A separate Android run from a freshly healed copy of File 1 also
completed this sequence through ordinary story inputs.

Formation 123 then requested spell 421 (Blaster) at frame 1328323 in both
exact replays, state `11665923608150923231`. The preserved session is
`build/heliogabalus-296/exact-android/stopped-session.ffsave`, SHA-256
`a89d4d1af25ab9dec2071fef53f1d73ace4f19401bcdf512a657898d9978860a`.
The Mobile file is byte-identical. No ordinary save was available between
the battles.
