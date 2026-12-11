# Heliogabalus escape and campaign checkpoint

FFSeraph 0.1.324 continued from the recovered Map 441 prefix of stop
#1050, derived from the player's File 14 route. Formation 36 began at
frame 1908311 and returned through the scripted loss at frame 1909786.
The party then traversed the burning ship and completed the storage
deck and rescue scenes. The run rendered the Shango encounter and
three subsequent overworld encounters.

## Escape-deck reload defect

At Map 450, frame 1921553, the same idle state yielded an exact session
and an ordinary native checkpoint. Both restore persistent flag
`1:107`. The ordinary reload placed actors 12 and 13 at (0,3) and
(0,4), while the exact session retained (17,21) and (19,25). With the
same four steps east, the ordinary reload stalled on event 28 waiting
for actor movement for over 8,000 frames. The exact session finished
the rescue and reached Map 600 at frame 1922834. FFOracle's native
suspend contract includes an actor and command resume block that the
ordinary FFSeraph checkpoint lacks. This run used the exact session
to continue and preserved the two reload specimens for a save fix.

## Portable File 15

Nacht's party recruited The Mask, took the boat, landed in the World of
Light and reached Map 500. The latest ordinary save is at tile (29,14),
frame 1932380, story bank 10. It reloads, renders and runs 42 frames with
fingerprint `17750961221682644859`. File 15 SHA-256 is
`d8ebcd11817859cb824436f99a256de6983bc99eda5d7fffba2ba06b31cf9bd9`.
All 16 pre-existing portable save hashes match. The stopping point
precedes the final story chapter.

Local evidence is under `build/campaign-324`. Use `escape-deck` for the
two source checkpoints, `escape-450` and `escape-450-exact` for the
four-step comparison, and `audience-500` for File 15 and the rendered
endpoint. None of the player data is included in Git.
