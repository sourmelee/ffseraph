# Bubbly Water return and automatic native stop capture

## Campaign evidence

Both original asset sets continue from the verified Map 801 Bubbly Water
checkpoint. The route uses ordinary field movement, battle commands and
confirmation, with an ordinary native reload between maps. Reward rates are
inherited from the copied campaign (20×). The route neither injects story
flags nor modifies the original checkpoint.

Direction strings use 0 up, 1 down, 2 left and 3 right.

| Start | Route | Result on both asset sets |
|---|---|---|
| 801 | `22221111211` | Map 803, frame 892008 |
| 803 | `111311333333113311` | Map 800, frame 892432 |
| 800 | `1133333333333313133313333313113111113111112222222112211` | Formation 89 victory, Map 1 at frame 895245 |
| 1 | `11111111111212212112111111111222222211221222122222222` | Formations 15 and 13 won, Rusalka at frame 898351 |
| 200 | `2000000000000000000000002222211122222222221111112220202222` | Pier (Map 201), frame 899655 |
| 201 | `0220202022222202000`, then confirm | Bottle used and Map 209 entered at frame 900352 |

Map 209 reaches frame **900362** with fingerprint **2642829910521267048**.
The next neutral input fails with `Opening effect binding unavailable for
6/53 variant 0`. The retail entry event has an absolute-coordinate effect
packet with both coordinate modes set to 2. This is a Seraph integration
boundary. Establish the original layer binding and rendering behavior before
admitting the family.

The ordinary-input route and local driver are under `build/eduardo-return`.
The Android and Mobile `stopped-session.ffsave` files each use a 707-tick
continuation from the Map 201 anchor, with layout 10. Their sibling
`retry-input.txt` files preserve the failed neutral input.

## Recovery

Automatic capture now retains the native anchor and the fingerprint of the
last completed input. The writer publishes `stop-NN-before.ffsave` beside
the stop metadata and diagnostic. It keeps the attempted input out of the
prefix and follows the established retention and atomic publication rules.
The anchor is retained only for the supported continuation window. The game
continues using existing map-entry recovery and legacy replay capture where
applicable.

The two automatic files under `build/eduardo-return/{android,mobile}/automatic`
each replayed to the same saved fingerprint. Applying the input recorded in
their metadata reproduced the original stop on both asset sets. The
`automatic_story_capture_contracts` and `title_checkpoint_contracts` CTests
passed with the rebuilt Release binaries.
