# Guest appearance in the caves toward Fabrica

The copied Android 1.2.0 route resumes at World Map 1 in story bank 6.
It completes the split-party scenes, wins Formation 23 on Map 606,
recruits Argy, and completes the Aigis and Dusk conversation on Map 608.
The driver supplies the retail name Argy through the normal name-entry
control because the story prompt starts with an empty input box.
When a cutscene moves the leader, the driver saves once the field settles
and starts the next leg from the actual position.

Map 608 starts another battle with Argy in the party. On 0.1.290 the
neutral input after frame **1165173** stops in player-model setup with
runtime fingerprint `16049680133768612045` at the preserved prefix.
The exact pre-stop session is
`build/route-bank6-291/sol-608-reunion/stopped-session.ffsave`,
SHA-256 `18f471a8769368110909346c20b7db57636651032b19ef13266f81d63026aa52`.

The original allocator zeroes the job data, and LoadJobData writes model
bytes +0x11 and +0x12. The model reader uses +0x13 for variant 2, which
falls through to the member's own model, palette and animation. Argy
(member 13, model 26) and Sophia (member 17, model 3) share this path.
Existing transformation and explicit model overrides retain their priority.

The original Android ARM loader produced 33 job records with +0x13 zero.
The FFOracle player-model harness matched 32 focused ARM cases covering
both guests, their original and another populated job, the battle and menu
selectors, and normal, KO, Toad and Mini status. The native regression
exercises both retail member records.

The exact pre-stop session restores under 0.1.291. Formation 177 starts on
the next frame, renders at 640×384 and finishes through the regular battle
menu and victory path. The field returns at frame 1166302. The route completes
the Map 608 reunion and continues through Maps 609–611, then back to Map 604.
It uses copied ordinary saves from the established campaign route, with the
inherited 20× rewards setting.

The new cross-checked ordinary save is
`build/route-bank6-291/leave-611/map-604-route.ffsave`, Map 604, story bank 6,
tile (9,18), frame 1176036. Its SHA-256 is
`664d7f1cd72f07fe2d36b6a0451cbf3cb98d587070e6739c28e20ccad90714c8`.
The active Android 1.2.0 import and converted Mobile art both restore and
render it, then reach persistent fingerprint `683642217743877948` at
frame 1176078. A further Android leg reaches Map 605 at frame 1176526.

The native `battle_player_model_contracts` and `field_name_menu_contracts`
tests pass. The local retail inventory still lists 248 field and 46 battle
opcode candidates. The guest stop came from battle actor initialization,
outside those opcode counts.
