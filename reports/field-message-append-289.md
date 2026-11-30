# Appended field dialogue

After the two Mt. Gulg formations, the headless Android 1.2.0 route stops at
bank 5, Map 813, event 18, block 318. The exact pre-tick state is frame
1120010 with runtime fingerprint `11179717003757716157`. The retry is a
neutral tick. Its preserved session is
`build/event-audit-287/action-442-retry/stopped-session.ffsave`, SHA-256
`096ce737371227bf677b18feb967efb133eb149c6acfc041f0df4f3df5adae0`.
The static Android corpus has 12 SetMessage append packets across
10 bank/map/event contexts.

The Android `FieldClass::SetMessage` append path retains the old current
page padded to a full page. The new text follows it and the box enters the
original page-turn mode. The new message provides the speaker, window
position, alignment and style. The existing message scheduler controls
typing, timeouts and wait completion.

The new fixture exercises 12 original ARM setups with synthetic parser
outputs. It checks a full previous page, padding, a nonzero old page,
an empty old or new message, and both typing-style routes. The native
code shifts the parser pointers forward
in ascending order, which reuses the first page’s lines when the new block
is longer than a page. The C++ implementation preserves those visible
lines using owned strings. The fixture also covers a zero page size.

The original library has SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Use `tools/export_field_message_append_arm.py` with a new output path
to reproduce the fixture. The harness supplies synthetic lines at the
lookup and font-parser boundaries. Page retention and message setup run
in the original binary.

Both asset sets replay from the exact stop and show the appended reward
message, the Dark Knight unlock and the JP award. At frame 1120860 they
agree on runtime fingerprint `11199011296263419999`. The field message
contract passes with all new and historical cases. A fresh export matches
the frozen append fixture byte for byte.

The copied Android continuation goes through Maps 1000 and 1001 to
story bank 6, Map 0 at frame 1123492. It stops on opcode 0x7b
(SetPartyMemory), event 1, block 14, offset 471. The 12,000-input limit
of the old anchor prevents saving this later prefix in one session.
The bounded restart is
`build/event-audit-287/message-android/continued-session.ffsave`. The
local `probe.cpp` and `after-gulg-ordinary/route.log` reproduce the
suffix using the standard frame inputs. No ordinary checkpoint was
available before the new stop.
