# Walking Poison: 0.1.116

Completed player steps now apply the original persistent-party Poison damage.
The existing disease-enabled common event still gates the effect. The engine
does not increment the script-owned step counter: it reads bank0's constant-selected
variable and checks the original period (retail4 steps). A zero period only fires
at counter0. Idle frames, active menus and incomplete steps cannot repeat damage.
Damage floors retain their separate explicit boundary and still precede Poison.

For each of the eight party slots, a present member with status `&0xc1 == 1`
receives the original sound12 reservation, then loses `max(maxHP/divisor,1)` HP.
The retail divisor is16; division by0 gives minimum damage1. The native HP rule
clamps to1 before clamping to maximum HP. Valid members cannot be KO'd by Poison;
Stone/KO members are excluded, and MP/status/other bytes remain unchanged.
Signed32-bit subtraction and malformed zero/negative maximum-HP behavior remain
identical to the original. Aliased party slots are processed repeatedly in order.

Every sound request goes through the existing main effect channel, with kind2,
pending true and reuse false. Repeated requests in one frame share the original
single reservation. The Android draw-request flag is fulfilled by the existing
PC per-tick paint; no extra flash or damage animation is invented. A lifecycle
witness records each actual damage pass, including a member already at1 HP.

## Verification and old saves

512 independently executed original ARM predicate/damage profiles (1024 calls)
compare complete eight-member images, sound counts, missing/aliased slots,
eligibility masks, arithmetic extremes and divisors/periods, including64 explicit
retail-cadence boundary cases. All60 unchanged Poison cases from gameplay
pin35d1207868f7ef3b072d0d529b5b08a56b4bdb96's hazard fixture also match.
The existing180-case source fixture and floor/HP families remain untouched.

The exact115 executable captured the old stop at9147/Map1/gen13, from the real
108 returned-field checkpoint. Its failed state14337237468567845894 validates
before prefix3717699080344846890 is rebuilt; an altered partial rejects.
The next actual step completes at9148: member6 (Diana) loses2 HP,25→23 of38.
Thirty idle frames leave HP unchanged. Four ordinary steps over the same clear
tiles produce the second damage pass at9202, leaving21 HP. Both post-damage saves
replay, without party/status/RNG injection. The first damage pass consumes no
additional RNG. The menu screenshot shows the real persistent23/38 HP and Poison.

Compatible97-115 saves remain accepted. Automatic capture now keeps the completed
damage tick as its successful prefix; the original failed-stop bytes are archived
for historical replay verification instead of asserting an obsolete live failure.
Earlier evidence and player files are untouched. Exact sources, fixture hashes,
validation and seams are recorded in `reports/walking-poison-fixtures.json`.

Next authorized work is the actor appearance/animation command batch, beginning
at Castle Lux's retained0x5A packet. Damage-floor effects, collision type4 queries
and additional enemy script targets remain explicit boundaries.
