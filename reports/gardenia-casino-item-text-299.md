# Gardenia casino choice text, 0.1.299

Story bank 7, Map 320 event 8, block 20 expands a live temporary value
inside an item tag before presenting the prize list. Story text already
substituted the temporary value, but could only look up character names.
It now uses the same language-sensitive item lookup as field system text.
Map 390 uses the same prize-list script structure. The archived missing
item-provider boundary still identifies a failed input in old replays.

Original Android `FieldClass::GetMessageData(int)` and FFOracle agreed on
all ten labels in each of six languages, with no native faults. The ARM
binary SHA-256 is `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The packed language, message ID, length and result digest is
`f5559c266ef3d3e12c9f7a05fd97244325d1014f1f2abe9f7eca90d9ecd0d617`.
The local reproduction is `build/campaign-file2/v299/casino_prize_labels_arm.py`.
All 195 native field-text checks and the scripted name and textbox waits
passed, including new direct and nested item references.

Both asset sets restored the exact failing state `12393027932602138193`
at frame 1381087 and replayed the same neutral input. The stopped session
SHA-256 is `858d4458cabd3d4c5953b5e5ac0e2cb9d1f6440bbc0bdcf1de1636458b33e864`.
All ten choices appeared, selecting the second row spent 500 coins and
awarded one White Dress, and Leave returned to field control. Casino coins
went from 1000 to 500 and gil stayed at 10607319. The Android and Mobile
sessions each saved at frame 1381211, state `3880172674078847148`, with
nine sampled field renders per platform. Their checkpoints and logs are
under `build/campaign-file2/v299/casino-prize-{android,mobile}`.

The Android route left through Gardenia and spent the X-Potion, Pickaxe and
White Dress in the slums. With the earlier Sand Pearl delivery, the trust
counter reached four and the game awarded 4 JP. The last delivery saved
on Map 344, tile (5,3), frame 1386025, state `8407409771414626875`.
