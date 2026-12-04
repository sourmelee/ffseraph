# Asmodai's Upheaval, 0.1.301

The File 2 campaign continuation crossed the imperial camp rear exit on
0.1.300 and reached the underground fort. On Map 720 the ordinary approach
to Asmodai started Formation 155. Before frame 1483471, the native action
gate rejected spell 459. The exact pre-input fingerprint was
`13970735302664627482`, with 2,234 recorded inputs and a neutral retry.
The stopped session is `build/campaign-file2/v300/asmodai-campaign/stopped-session.ffsave`,
SHA-256 `ae3f878297e53e7208e2d010b88bf7f9cee61f9b34d9bb5d15b313dba779ba1a`.

Bank-1 script 459 runs the existing target, shake, wait, magic attack,
effect and damage/apply services. This is a separate retail Upheaval
record from script 412. Its shared script admission has no spell-specific
executor or damage code.

The original Android ARM script yielded through the ten-frame wait with a
1×1 shake, then requested effect 77 with a 2×2 shake. It cleared shake
before the damage and application phases. The script probe recorded visual
and damage call boundaries. A separate set of 42 ARM damage profiles
matched the C++ battle image and exact RNG counts. The pinned original
binary SHA-256 is `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The new payload vector digest is
`d535c170693064ddd498bcd3c78db3f8e33724ef35e04653dea64614a4befe06`.
The original comparisons are in `build/campaign-file2/v301/upheaval_arm.py`
and `build/campaign-file2/v301/upheaval_arm.log`.

Both asset sets restored the exact failure, ran the neutral retry, and
completed the battle at frame 1486219, persistent state `13471092272603321633`.
The first Upheaval hit all five slots for 1451, 1428, 1431, 1446 and 1241 HP.
Asmodai retained 2750 MP. The attack consumed 32 RNG draws during target
and damage resolution before the visual wait. The native script regression
covers both old script 412 paths and script 459 with a fifth live slot,
effect 77, ordered barriers, shake cleanup and parent retirement. The full
battle script suite and both 42-case damage matrices passed.

Android and Mobile rendered 92 sampled battle frames each and continued
through the same four ending maps to *Chapter 3: Pride Regained*, story
bank 8. The Map 805 prompt appeared at frame 1490681, but 0.1.301 still
refuses ordinary saving at that prompt. Acknowledging and closing the
save page allowed the story to continue to Map 101, tile (8,8), frame
1492176, fingerprint `5649217931373225068` on both asset sets.

The new portable **File 5** holds that ordinary checkpoint with all four
active party members at full HP and MP. It loads and renders on both assets
and reaches persistent fingerprint `1646053445768229609` at frame 1492218.
Its SHA-256 is `3e2fb0fc63138d1a9398a125b4ef56ca545073bf5693854d1d2a71a6deed2b3c`.
