# Shared battle spell effects — 0.1.129

Quake 43 and Comet 45 now complete through real menu input in the separate Sol/
Nacht lab. Shared HP records252/317/320/324/325/329/399/405/420/430/439/440/443/
456/487/490 reuse the same bounded numeric and presentation owner. These enemy
records are not claimed as individually completed live encounters.

## Original routing

PlayTargetMagicEffect chooses the shared party or enemy effect from the first
resolved target's side when there are several targets, or no primary effect.
A single target with a primary effect keeps that primary. Group effects play
once; eligible targets receive their original palette event with zero delay.
Primary effects retain native mirroring, priority and optional three-frame
staggering. Reflect remains a boundary before any effect allocation.

Quake has no primary effect. Party/enemy shared records43/42 map to EFD42/41
in bank4. Its visual flags515 request the black prelude, priority 0 and shake.
The actor shake is horizontal amplitude4/period2; background shake is horizontal
amplitude8/period3. Only resolved targets with eligible result flags receive
actor83d. Original action cleanup clears both seven-word shake blocks and the
eligible target markers. Existing Main-tail ordering preserves cached object
positions, assigns the next offsets and advances shared RNG in native order.

Comet's primary and enemy shared record 226 use EFD225, which invokes nested
EFD268. Its actual record selects a single target; multi-target routing is
covered by native synthetic inputs and isolated effect probes, without adding
an all-target player option. The same retail target rules remain in force.

## Real gameplay and evidence

The old128 Quake stop is captured at frame7689, Map 1/generation 14, MP111.
Loading verifies failed state8722080766473239129 before rebuilding independently
captured successful prefix18137065937358838758. Tampered input rejects; migration
is limited to the eighteen newly admitted retail IDs.

Live routes resume Quake against both actual Goblins, and cast Comet separately
against a Goblin and Nacht. Each pays 40 MP once and returns from its native
parent action. Quake completes its effects at 7848, then victory/results and
field return at 7895. It consumes 50 shared shake RNG draws. Comet returns at
7822/7810; the real friendly cast KOs Nacht, exercising actual party death/model
and palette cleanup. No HP/MP/RNG/action/formation/status is injected.

Three new original ARM fixture families compare1280 complete spell action
profiles,54 complete shared palette profiles and16 shake sequences. Shake work
compares544 complete battle frame images through setup,24 active frames,
cleanup and8 inactive frames. All 4,280 original invocations have zero NULL hits
and regenerate byte-identically. Prescribed RNG, normalized identities and
callback seams are explicit. The palette fixture connects native SetTargetPal-
Rotate masks to the actual shared spell adapter. Existing factor/status effects
and native Main-tail ownership retain their earlier frozen evidence.

An isolated effect probe executes both Quake side effects and Comet on both
sides, samples raster output and verifies restoration of actual controller,
object and animation owner counts. This probe supplies effects directly; it is
not a live player input or whole GPU parity claim. Runtime renders and full
checkpoint replays are checked separately. Exact totals are in the milestone
report and validation JSON. Integer nearest-neighbor scaling is unchanged.

## Pins and boundaries

Gameplay:35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
Presentation:c0cc6681b255aace4c8695688b418df374d21897.
Menus:b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b.
Oracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and Smith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc stay untouched. Relevant Android
source blobs are unchanged; no newer update is adopted. Original binary,
decompile, harness, exporters, fixtures and retail asset records are hashed.

Reflect/Runic/chant refund, other categories/status owners, scripts/Fusions,
additional waiting effects, drain/MP/high-cap formulas, field-element expiry
and lethal periodic HP changes retain boundaries. Preserve all actual saves,
especially ordinary Slot 3 and the Slot 4 lab. Local commit only; never push.
