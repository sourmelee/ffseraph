# Party Memory at the story bank 6 transition

The 0.1.289 headless route passes the Mt. Gulg reward scene and the
Dr. Lugae scene. It reaches Map 0 in story bank 6 at frame 1123492 and
stops at event 1, block 14, offset 471 on SetPartyMemory. The input is
neutral. The preserved restart still uses
`build/event-audit-287/message-android/continued-session.ffsave` and
the follow-on driver `build/event-audit-287/probe.cpp`.

The field VM resolves the stat and value operands and dispatches to the
existing persistent Recollect counters. The command clamps absolute or
relative values to 10–255. After each counter it recomputes equipment
for member IDs 0–7 in order. Party references can read the same counters.
Native saves already serialize all five in `PERS`.

FFOracle `b913dbefd22cb44987d5195b772adb431a9007ab`
specifies the command in `ffd/field/party_data_ops.py` and
`docs/formats/events.md`. The existing party-data harness agrees with
Android ARM in 24 targeted comparisons of decoded packet flags, memory
values and equipment refresh calls. The native test exercises the shared
dispatcher, direct and indirect operands, both caps, readback and
equipment refresh ownership using local retail tables.

All six Android dispatch sites use the original reset-to-10 operation.
They are in the story-bank-6 initializer and the story-bank-11 Memory
refund event. The latter also contains separate inventory logic.

The retry executes all five scripted resets on Map 0 and continues
through the opening story-bank-6 scenes to World Map 1, tile (47,101),
layer 0 at frame 1128973. It uses ordinary neutral and confirm inputs.
The endpoint has 258472 RNG draws and runtime fingerprint
`10242289307494821830`. The ordinary save is
`build/event-audit-287/party-memory-retry/map-1-route.ffsave`, SHA-256
`24956c5db46930c3e917f97a4ac6719c972f14007444183ffc6fa523f3eb2e27`.

Android 1.2.0 and converted Mobile artwork data both restore and render
that ordinary save. After settling at frame 1129015 they agree on
persistent fingerprint `4095738655293461177`. Both party CTests and
the message contract pass. The inventory now has 248 static field
dispatch candidates and 46 static battle dispatch candidates.
