# Temple return and gryphon landing

FFSeraph 0.1.279 continues the copied [post-Styx route](styx-reunion-272.md)
from starting commit `a5cb61dda9463725cd5ecc2a4ee1488cca7b4707`. Both
asset sets used the native engine and normal recorded gameplay inputs.
The saves retain the earlier campaign's 20× reward settings.

| Step | Android and Mobile result |
| --- | --- |
| Temple return | Started at frame 938075 on Map 1015. Walked south to Map 1014, used the shortcut at event 13, and accepted the surface prompt on Map 1000. Reached Map 209 at frame 939503. |
| Formation 149 | At entry, frame 940085, runtime fingerprint `8620850722864374254`, RNG draws 218771. Attack, Strike and recovery inputs advanced the fight to its scripted ending at frame 942856. The enemy had 11,167 HP remaining when the script ended the fight. |
| Reproduced stop | 0.1.278 stopped on Map 1201, event 0, block 13, offset 273. The frame 945378 prefix had runtime fingerprint `12169340751481424505` and 220347 RNG draws. An idle input hit the unsupported opcode. |
| Ship and bank transition | 0.1.279 restored that prefix exactly on both sides and passed opcode `0x70`. The Map 1201 save page requested its host at frame 945388. Closing the host page resumed the scene and entered story bank 5 at frame 945416. |
| Missive and flight | Spoke with Queen Cilque on Map 10, received her missive, and flew with Adrian. Finished the landing conversation and returned to world Map 1 at frame 948978. |
| Controllable world map | At frame **949020**, position **(48,101)**, layer 0. Exact fingerprint `1863311368712154571`, persistent fingerprint `2695123603336257718`, RNG draws 220352. |
| Checkpoint reload | Both exact sessions restored at frame 949020 with the same runtime fingerprint. Ordinary saves loaded across asset sets in both directions and settled at frame 949062 with persistent fingerprint `8926513430928820644`. |

## Original behavior

`SetAppFlags` takes two signed big-endian halfwords. Each selected bit in
0–10 takes the corresponding value bit, preserving all other bits.
The word starts with all bits set. Bit 0 gates the field menu and
script buttons. The owner spans scene transitions. The Map 1201 packet
`70 00 01 00 01` sets bit 0. Retail code uses the existing menu and scene
owners. Ordinary save format is unchanged. Exact session fingerprints
include a nondefault flag word, and older stop replays keep their recorded
opcode boundary.

FFOracle authority is `b913dbefd22cb44987d5195b772adb431a9007ab`,
`docs/formats/events.md` and `tests/fixtures/field_vmop_vectors.json`.
[The projection tool](../tools/project_field_app_flags_vectors.py) verifies
12 frozen cases against FFOracle and the original Android ARM library.
Source vectors SHA-256 is
`aa99b35a7db6dbf58bd8cf0077a6282c2fb7a79b60df53a5b133ce3a2a0e5227`.
Library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

## Verification and artifacts

- Release desktop build passed. Four focused CTests passed for application
  flags, field progression, native saves and historical title/checkpoint
  replay. The copied live field also passed the menu gate and fingerprint
  check on both asset sets. The full suite was not run.
- The headless renderer produced 640×384 battle and field frames without
  modifying the tested runtime. Interactive device comparison was not run.
- The existing desktop host resumes the event when the save page closes.
  The Map 1201 page still does not accept a native write because its
  chapter-ending reload path has not been validated. The tested ordinary
  save was made after the gryphon landing.
- Ordinary saves for desktop play
  `build/app-flags-279/{android,mobile}-gryphon/continued.ffsave`.
  SHA-256 for Android is
  `a4e6b863b70d29b09204859ceb3cb95213590a51785503e85d57721e695a19f1`.
  SHA-256 for Mobile is
  `570aedc238b4c14b8609fd6d8c71fcfbcf8bd5641f69807507107d0881fe5eb2`.
- Exact bounded sessions are `continued-session.ffsave` in those same
  folders. The original stop inputs are
  `build/temple-return-278/{android,mobile}-burst/stopped-session.ffsave`.
  Exact sessions use headless text layout 10.
- Local route sources and logs are in `build/temple-return-278` and
  `build/app-flags-279`. The latter contains `chapter-probe.cpp`,
  with the save-page acknowledgement explicitly recorded. The four CTest
  results are in `build/app-flags-279/ctest.log`.

Adrian directs the party to a nearby human settlement and the dwarves
beyond the northern forest. This route verifies the landing and return
of control. The settlement is the next story step to exercise.
