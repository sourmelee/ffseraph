# Field recovery and campaign verification

## Automatic recovery

The 0.1.323 recovery rotation can write a direct native save when a
completed field tick leaves the party idle and eligible for a native
save. This continues without a recorded input journal and uses the
existing two recovery slots. The exact stop prefix, when available,
still verifies the recorded state and opens paused. Idle recovery
reconstructs the field through the ordinary native load path.

The automatic capture and native save contract suites passed. The
capture test reloads the idle recovery twice and compares the runtime
fingerprints after 30 identical ticks. The original, unchanged #905
desktop suspend also replayed on the portable Android extract and
rendered Map 700 at frame 1751088. This independently checks the
existing exact resume path. Direct arbitrary in-flight restoration
remains open.

## Story battle and field return

A copied ordinary story-bank-5 checkpoint in Map 605 at frame 1020462
entered Dundoth (Formation 71) through its retail field event. The
campaign driver rendered the battle setup, won the battle and returned
to the field at frame 1024921. The subsequent dialogue delivered 3 JP.
At frame 1025566, Map 605 tile (8,10), the ordinary and exact checkpoints
were written and independently reloaded. The exact session matched
runtime fingerprint 5128031057475950560 and 239372 RNG draws. The
ordinary reload rendered at 640×384 and settled at frame 1025608.
This confirms Dundoth through its field handoff. The Cocytus story
caller in Map 1025 remains unverified.

## Portable File 13

File 12 was read from the portable launcher at Map 301, tile (6,12),
frame 1856394, story bank 10. Normal field-menu group Cure restored
every active member to full HP. Two casts spent 8 of Aigis's MP.
The copied route walked out to Aulë, Map 300, tile (35,39),
frame 1856722. The checkpoint reloaded against the portable Android
extract, rendered at 640×384 and settled at frame 1856764 with
persistent fingerprint 12168232896108095718.

The checked continuation is in portable File 13. The original File 12
retained its SHA-256. A side visit to Map 302 found only optional
dialogue and services. No mandatory trigger or new engine stop was
confirmed on the File 12 route.

Local evidence is under build/campaign-323. The Dundoth run used the
existing build/temple-return-278/continue.cpp probe linked to 0.1.323
and starting from build/falgabard-282/android-castle-healed/start.ffsave.
The copied route used directions 000 with fight-up. The File 12 walk
used directions 1113333331 after healing. No retail data or player
saves are included in this report.
