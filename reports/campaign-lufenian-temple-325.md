# File 15 to the Lufenian temple

The headless route starts from a copy of portable File 15 on FFSeraph
0.1.325, Android 1.2.0 extract, story bank 10. The copy has SHA-256
`d8ebcd11817859cb824436f99a256de6983bc99eda5d7fffba2ba06b31cf9bd9`.
The runner used the normal field, battle and menu input entry points.
It saved and reloaded at settled route boundaries, with bounded input
recordings alongside the ordinary saves. There were no injected flags.

| Verified event | Evidence in `build/campaign-325` |
| --- | --- |
| Dr. Unne supplies the Rosetta Tower key | `map505-talk/route.log` |
| Nacht wins formation 127 and receives the Rosetta Stone | `tower-boss/route.log` |
| Sol reunites with the Great Elder, Sophia joins, and formation 65 yields Holy | `elder-audience/route.log`, `white-temple-front/route.log`, `white-crystal/route.log` |
| Control returns to Nacht and Unne teaches the party Lufenian | `white-crystal/field-return.png`, `stone-unne-1/route.log` |
| The pass to the ruins opens and the party reaches Map 1001 | `lufenian-gate-1/route.log`, `lufenian-temple-1/route.log` |
| The first jewel activates the teleporter to Map 1010 | `power-north-switch-1/route.log`, `temple-first-teleporter-1/route.log` |
| The second jewel is collected at Map 1010 | `temple-second-pedestal-1/route.log` |

The route used the healing tablet at Map 1001. Later, four Phoenix
Downs revived the party members who fell en route to Map 1014. Potions
improved HP before the party collected the second jewel. The headless
attack loop reached its frame budget on Black Flan, formation 161.
The same encounter completed with normal Black Magic selections, using
Thundaga and Flare. A later formation 167 defeat also resolved through
the normal battle result. The retained route resumed before defeat.

The original File 15 and the other existing portable saves passed
their SHA-256 preservation check. The attempt reached beyond the
escape deck and progressed both parties through mandatory events.

Portable File 16 resumes at Map 1010, tile (11,26), frame 2047378,
after the second jewel. SHA-256
`f78537d6723216868b594762a3e3b3f4b7598381d1439534c434025d241f8029`.
The ordinary file loaded, rendered and ran 42 ticks on both Android
and Mobile assets. Both restored the same runtime fingerprint
`16475008257127600274` and reached persistent fingerprint
`14871295969939046966` after 42 ticks. The exact recording also
restored and rendered through the desktop game executable.

All five members are standing in File 16. The return toward the temple
teleporter reached Map 1013, frame 2055615, on a scratch branch.
The walking route met a moving NPC and two members were already KO'd,
so the earlier second-jewel save is the playable checkpoint. The
return still needs to reach Map 1010's central teleporter and register
the second jewel at Map 1001. The story remains in bank 10.
