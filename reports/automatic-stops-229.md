# Automatic stop verification in 0.1.229

Baseline `1d1d76f48865295b996642e9bdcff704bf60b6e6`. FFOracle
`f94795f3e489a71e57b7de60f615aac79e2e2d79`.

| History entry | Completed verification on Android and Mobile assets |
| --- | --- |
| 460, Formation 200 on Map 2401 | A copy of Slot 5 supplied the party. The probe entered Map 2401 and launched the retail formation through the field battle service. The test assigned the already unlocked Warrior job to Sol and started him one AP below the retail level threshold. Victory granted 4 AP. Sol went from job level 0 and 9 AP to level 1 and 3 AP, with the job and learned-ability pages shown by the result state machine. Field control returned at frame 225380 with native fingerprint `17644502881183161068` and 40431 RNG draws. |
| 474 and 475, Formation 156 on Map 2500 | The probe loaded the copied Map 2500 recovery and launched the retail formation through the field battle service. The enemy's original script ran the six dialogue messages that begin at PC 5596, waited for acknowledgments, and released the lines. The party won and regained field control at frame 246572 with native fingerprint `8266335407534079129` and 44573 RNG draws. |

FFOracle's `formats/job_progression.md` and `battle_resolution.md` specify the
reward path. Seraph matched 180 frozen ARM AddAp cases for job level, AP,
learned bits, ordered grants, and return value. Fixture
`tests/fixtures/job_oracle_vectors.json` SHA-256
`bf00aade5446a3541f98d47bed3d13f9a581b8c153f91ed5a7e48de5f699b07f`.
Dialogue uses the script VM, `formats/battle_text.md`, and the original
BattleMain input timing. The native contract test covers the initial wait,
a second page, final acknowledgment, and line release.

Five regression tests passed for victory, shared battle scripts, the Windows
frontend, replay checkpoints, and live battle-to-field return. The exact
stop bundles were diagnostics from native sessions. The verifier reproduced
the affected paths in the retail formations without the original input
sequences. The native save format and admitted ability count are unchanged.
The 22 player saves matched their intake SHA-256 hashes. Probe sources,
copied recoveries, and the original history are in `build/stops-229`.
