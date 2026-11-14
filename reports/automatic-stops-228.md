# Automatic stop verification in 0.1.228

Baseline `fce0485787bf928e7df1280434de875aeda29ef4` had two live history entries.

| Stop | Verification |
| --- | --- |
| 424, Crystal Temple 4F (Map 1004) | Loaded the copied native recovery at frame 207272. Retail event 4, block 1, offset 3023 changed the encounter ratio from 8 to 4. Field controls and drawing returned at frame 207285. Android and Mobile both produced replay state `721029023263262209`, native state `15409241024285178977`, and RNG count 37114. |
| 331, Formation 5 on Map 1 | The rolling capture had been reused. A fresh run used a generated ordinary Map 1 save and launched the retail formation directly through the field battle service. On both asset sets, enemy AI selected Carrot (spell 368), finished the action from frames 8074–8124, and spent two RNG draws. The party won using ordinary controls and regained field control at frame 8414 with native state `7485483466981910418`. The battle runtime already supported the action at intake. |

Field opcodes `0x39` and `0x3a` write the live battle BGM and encounter ratio
respectively. They leave the map-header copies alone. A battle reload retains the
live values and a fresh map load takes its defaults from the destination header.
Older failed replay saves can still verify the retained opcode boundary before
resuming. No save format or battle spell admission changed.

All 29 applicable frozen ARM comparisons from FFOracle's
`tests/fixtures/field_flow_vectors.json` passed for both map fields and the
immediate VM advance. Fixture SHA-256
`72a9da05e4c34940a4abb08453e702fa5ea8ab9794b76ea58842b2698cbe03bb`.
Original Android library SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

Scratch sources, recovery copies, the intake log, and verification output
are under `build/stops-228`. The field-op, native-save, replay-checkpoint,
Windows frontend, and live battle-to-field tests all passed. The 21 player
save files matched their intake SHA-256 hashes. Campaign progress is the
restored Map 1004 entry.
