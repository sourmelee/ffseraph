# Castle Falgabard and the road to Mt. Gulg

## Route

FFSeraph 0.1.282 at `9c611e462a4fb3b840ac1329c319c08131bca1ce`
continued both post-Graham campaign copies in story bank 5. Inputs moved
the party, advanced dialogue and selected battle actions through the
desktop command model. The copies inherited 20× reward rates. The route
used successive ordinary saves or bounded session checkpoints.

| Milestone | Map | Frame | Runtime fingerprint | RNG draws |
| --- | ---: | ---: | ---: | ---: |
| Graham’s summit scene | 502 | 1010660 | 16892341903482925731 | 235511 |
| Castle encounter, Formation 70, and retreat dialogue | 603 | 1019218 | 15904654702081972513 | 237934 |
| Dundoth, Formation 71, and 3 JP | 605 | 1024876 | 4897181397746037136 | 239681 |
| Castle Falgabard Passage | 700 | 1025080 | 8384480009280071399 | 239698 |
| Passage guards, Formation 196, and Dundoth’s return | 701 | 1036568 | 4678511154661790632 | 243500 |
| World of Darkness after the passage | 1 | 1036822 | 5371268068924100835 | 243520 |
| Mt. Gulg: Base | 819 | 1037136 | 14470125746548813249 | 243552 |
| Mt. Gulg: Station 5 | 812 | 1040666 | 12629324128096478967 | 244678 |
| Mt. Gulg: Summit | 810 | 1048229 | 10942990103954180104 | 247597 |
| Inside Mt. Gulg 4F | 800 | 1053073 | 5726659623680669792 | 249429 |
| Inside Mt. Gulg 3F | 801 | 1055273 | 6315059408388189098 | 249946 |
| Inside Mt. Gulg 2F | 802 | 1058002 | 3336789413550957280 | 250827 |
| Inside Mt. Gulg 1F entrance | 805 | 1064428 | 4010116018226648699 | 253264 |
| Mt. Gulg energy-harvesting scene | 805 | 1064958 | 395242339949566921 | 253270 |
| Lower Inside Mt. Gulg 1F | 806 | 1065388 | 4027635362102934078 | 253289 |

The first Dundoth attempt ended in defeat. The retry began from the
preceding ordinary checkpoint. Eighteen group Cure casts through the
field menu spent 72 MP and restored the five party members to full HP.
The retry won and returned to the field. The independent FFOracle native
save decoder confirmed story flags 1:0x33 and 1:0x38, active party order
`[4,6,5,7,12]`, and the JP increase from 8 to 11 for members 4, 5, 6
and 7. Graham’s JP was 0 before and after the event.

The first Station 5 attempt also ended in defeat. The party recovered
from the preceding checkpoint using two Raise and 28 group Cure casts
through the field menu. Dusk spent 156 MP and the party continued with
all five members at full HP. The summit-to-4F leg exceeded the bounded
session’s input limit, so the next leg resumed from its ordinary field
save. Both assets produced the same runtime fingerprints on the route.
In the lower volcano, the party crossed the original trigger on Map 805.
Event 8 explains why the Empire attacked Falgabard and returns control to
the party at (12,15).

## Checkpoint verification

The latest ordinary checkpoints are
`build/falgabard-282/{android,mobile}-audit-volcano-exit/map-806-route.ffsave`,
on tile (15,36), layer 0. Exact restores of their `.session.ffsave`
counterparts matched frame 1065388, runtime fingerprint
`4027635362102934078` and 253289 RNG draws. The ordinary files retain
persistent fingerprint `2699829088267468967`. Cross-asset reloads settled
at frame 1065430 and persistent fingerprint
`7026844599108904753` in both directions. All four restores rendered at
640×384. Logs are under `build/gulg-audit-282`.

Both earlier Mt. Gulg: Base checkpoints are on tile (26,37), layer 0.
The headless exact sessions restored the frame, runtime fingerprint and
RNG in the table and rendered at 640×384. Ordinary saves loaded in both
directions between the Android and Mobile assets. After settling, both
ordinary reloads reached frame 1037178 and persistent fingerprint
`2847559437929812974`. Their decoded fields at the original endpoint
agree apart from artwork identity.

Local evidence and inputs are under `build/falgabard-282`. The
`android-mt-gulg` and `mobile-mt-gulg` directories contain
`map-819-route.ffsave`, its `.session.ffsave` counterpart and the final
route logs. The preceding scene and battle logs remain in the matching
`summit-scene`, `castle-healed` and `passage-gate` stages.

The ordinary files are suitable for desktop play. The bounded sessions use
the headless text layout. Evidence covers the copied campaign route and
rendered endpoint frames. Continuous manual play at ordinary reward rates
remains unverified.

The next walk-on exit is Map 806 event 2 at (19,3). It leads to
Map 807 at (4,9), layer 0 according to the original field event.
