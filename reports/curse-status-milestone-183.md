# Shared Curse application in 0.1.183

Manual stop #258 was formation 72 on map 1007, frame 91940. Enemy magic 350
now queues and commits the original Curse status through the common hit,
resistance and status owners. The same owner accepts learned Curse 96 and
routes its accompanying Sap flag through the existing timed-status owner.
The original Curse overhead animation is drawn through the existing
status animation owner.

The implementation follows FFOracle's `ffd/battle/status.py` for AddStatus
and Sap, and the verified magic hit and effect pipeline. Curse is a persistent
status bit, while Sap uses the separate timed lane. The additional category
7 case is scoped to Curse and its reviewed timer combination.

The original failed tick verified before the replay retried it. Enemy
magic 350 applied Curse to Diana at frame 91967. That battle checkpoint
reproduced the complete state. Opening Preview rendered the Curse icon
and the party command menu on map 1007 at frame 91997.

The full 4,580-context census now admits 68 of the 211 learned records
at the native execution boundary. Curse 96 is the new learned admission.
The census observed both Curse records entering the native action family.
The learned spell's evidence tier is corpus preflight. The enemy cast has
the full live replay and render proof. Six focused Release checks passed.

Eight of the 13 original stop entries are cleared, including four fixed
by earlier milestones. Stop #233 advances into the remaining Steal
capability. The four still-open technique stops are Ivory Slash 225,
Raging Fist 115, Darkness 95 and Precise Shot 147. See the
[original stop audit](manual-stop-triage-180.md) and the
[BSC result milestone](bsc-other-values-milestone-181.md).
