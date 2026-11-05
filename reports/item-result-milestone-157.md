# Generic battle item results — 0.1.157

Date:2026-11-05. Baseline Seraph:
`68b2b4eb09a8a397af72ab9973fca9c6b336da3e` (0.1.156).
Scoped Oracle:`10d02645de06db1880a7a95488c8aeeff42ece88`.

The reported item-related stop has a matching retained Android capture:
`BattleScene retained BattleScaduleWin item drops require original item-result ownership: formation 1 from Map 1`.
This was an IMPLEMENTATION GAP. The new shared result owner grants the drops,
shows the result window, waits for confirmation, fades and returns to the field.
It applies to both victory handoffs and every valid positive retail item id.

## Evidence and outcome

| Measure | Result |
|---|---|
| Frozen156 reproduction | Exact original14535/map1/gen20 state17259684424736803261 |
| New recovery | Field control14572/map1/gen21 |
| Actual reward | Item420, quantity1, stock0→1 |
| RNG across result/return |1092→1092 |
| Existing original gameplay vectors consumed |16 result +12 scene3 |
| Existing verified result-drawing worlds consumed |16 |
| Retail result-boundary records |639 pass,0 fail |
| Supplemental result contexts |76,680 |
| Monster definitions with positive drop candidates |487 |
| Complete replay/tamper specimens |4; two independent runs identical |
| Whole battle census |4,580 contexts; all prior outcomes unchanged |
| Learned admissions / bounded records / menu entries |67 /144 /111; unchanged |
| New story maps / natural battle families |0 /0 |
| Genuine RE blockers demonstrated |0 |

The retail sweep tests this generic entry with real item definitions, not whole
enemy/fight completion. No admission predicate changes. The fixed boundary was
after the battle action layer and therefore does not increase spell admissions.

## Authority and integration

Consume Oracle's existing victory/scene model, recorded ARM vectors, AddItem
contract and newer battle-text model/vectors directly. No redundant binary
capture, Oracle edits, Smith edits or global pin movement. Resolution §8.18's
older presentation residue is covered by the newer battle-text authority.

Native tests compare complete normalized BattleClass images, ordered grant
arguments and dismissal sounds against original expectations. Drawing tests
compare windows, title, uncompressed slot order, names, counts, icons and final
fade. Additional boundaries cover stack caps, duplicate ids, ignored type0x19,
inactive bags, slot10, early confirmation and both victory phases.

The scene integration explicitly omits BattleMain/scheduler/screen-tail work
while the result window waits. The canonical replay checks frozen scheduler/
screen values, stable inventory and RNG, same-map field reconstruction and no
duplicate grant. The old failed tick is verified before rebuilding the safe
prefix; the independent before checkpoint matches. No state injection.

The result overlay is placed after the existing battle screen fade, followed
by its own close fade. Entry, dismissal and returned-field PNGs are retained
locally and visually checked. Existing Windows text/window rendering remains
an explicit presentation seam.

## Preservation and next work

All265 Release checks are covered. The first full run passed264 and failed one
historical assertion that still expected the default missing-drop-owner stop.
That assertion now explicitly selects the retained failed-tick compatibility
profile; its conditions and every original fixture byte remain unchanged. The
normal state3 handoff is tested separately. A focused three-test rerun passes.
No production source/library or other executable changed after the full run;
the validation report verifies those hashes. Both logs are retained verbatim.

All3,061 prior hashes, the156 tested library/119 headers, four real slots,
retained original stop and unrelated launcher verify unchanged. The validation report pins the tested sources/binaries and
all new fixtures. No player save write or story advancement is authorized by
these proofs. Commit locally once sealed; never push.

Config, Quick Save and Save were completed and committed separately as156.
The live story remains playable Lux15181/map500/gen22 with ten reached maps;
the recovered earlier world-map fight is a regression case. The immediate user
requests are covered after this fix. Further menu work would address Job,
Ability and Row as subsystem batches before choosing another story milestone.
