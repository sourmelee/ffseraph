# Curse Breath in the Cave of Dread

Both 0.1.281 campaign copies reproduce a spell family stop at Formation 40
on Map 403. The preceding frame is **991609**, runtime fingerprint
`8491896722830097973`, RNG 230214. The exact sessions are
`build/falgabard-route-279/{android,mobile}-save-point-battle/stopped-session.ffsave`.
An idle tick reproduces the stop.

Retail Curse Breath is spell 438 and runs bank-1 script 438. The script
uses the shared target list, fade, effect, damage and apply services.
Its first ATK_CAST queues group damage. The per-target branches then
use the existing Curse payload, record 350. The change admits the
reviewed script to the existing owner. Separate spell or status handlers
were unnecessary.

| Evidence | Android and Mobile result |
| --- | --- |
| Action finished | Frame 991708, runtime fingerprint `18117075549673662734` |
| Damage | Party HP falls by 107, 90, 181 and 216 in slot order |
| Curse | Slots 1 and 3 gain status bit `0x4000` |
| Resources | Caster retains 750 MP. The action uses 12 RNG draws. |
| Presentation | Both probes render 640×384 at the effect step and leave the runtime fingerprint intact. |

FFOracle `b913dbefd22cb44987d5195b772adb431a9007ab`, the BSC
contract and the existing ATK_CAST oracle define the action. The retail
`bsc.dat` SHA-256 is
`2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1`.
The Android library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
All 84 original payload images and RNG counts passed. These are the
42 profiles of each record from `tools/export_script_payload_arm.py --all`,
filtered under `build/falgabard-route-279/curse-breath-arm.txt`.
The full local source fixture SHA-256 is
`7b23e0cf8a3811823b7d5f06febac854fd0d30e1880655a35e9023edc32e981c`.

The Release build and three focused CTests for shared action, ATK_CAST
and battle scripts pass. The optional live test uses
`seraph_shared_action_admission_tests <assets> <exact checkpoint> --curse-breath`
and passed on both asset sets. The first follow-on battle attempt from
the fragile stop progressed to a normal defeat, preserved in
`build/falgabard-route-279/{android,mobile}-hecatoncheir`. Learned
ability admissions were unaffected. The full suite and manual play
were outside this pass.

## Victory and recruitment

The retry starts from the ordinary Map 403 entrance. Thirteen group
Cure casts through the field menu restore four party members to full HP
and cost 52 MP. The healed input route clears an Outcast encounter and
reaches Formation 40 again at frame 991766. Fire, Strike and ordinary
attacks win at frame 998486. Graham’s story interaction finishes and
field control returns at frame **999817**, tile **(15,23), layer 0**.

Both ordinary checkpoints have persistent fingerprint
`6835708929505575108`. Both exact sessions restore with runtime
fingerprint `6080888812498752937` and RNG 233028. FFOracle’s independent
decoder confirms party order `[4,6,5,7,12]` and flag 1:103 set in story
bank 5, page 2. Both cold loads keep that party and flag, render the
field, and settle at frame 999982 with persistent fingerprint
`16900872488169968314`.

Ordinary files for desktop play are
`build/falgabard-route-279/{android,mobile}-gate-victory/continued.ffsave`.
The same folders contain exact headless sessions. The recovery and
battle inputs are recorded in the local `recover.cpp`, `fight-hecaton.cpp`,
and route logs below `build/falgabard-route-279`. The next story route
heads to Mt. Falgabard.
