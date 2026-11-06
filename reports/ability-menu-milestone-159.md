# Ability menu in 0.1.159

The party menu now includes Ability, bringing implemented entries from eight
to nine of ten. The live opening was exercised at Lux, frame 15181, map 500,
generation 22. This milestone stays at the established story boundary.

| Owner | Adoption |
|---|---|
| Slot placement, innate refresh, learned-list construction | Already equivalent. The Ability screen calls the existing owners. |
| Slot release and fit, sort, equipped markers, and direct Ability screen | Adopt now. These use the scoped Android authority from FFOracle `10d02645de06db1880a7a95488c8aeeff42ece88`. |
| Equipment change and character stat refresh | Adopt now through the existing Remove All, Optimize, SetMemberEquipStatus, and SetJobStatus(false) paths. |
| Job menu and the Job-to-Ability flow | Next batch. Job lists, previews, progression regrant, cap changes and the original transition need native ownership. |

The original ability-cell cost, signed continuation offsets, higher-rank
checks, learned sources and equipment inventory checks all apply to the
keyboard path. The desktop has five playable party positions. The preview
uses its existing window and font and displays the bag and equipment messages
inline. The Android touch path and after-Job states are outside this adoption.

The conformance test consumes projected state and sound hooks from 163
existing original cases. The projection isolates downstream stat refresh
from the menu checks. A separate constructed locked-gear test checks that
successful Remove All still leads to Equip when Optimize refuses. The Win32
test exercises the real refresh owners on
the recorded Sol/Nacht lab. White Magic Lv. 8 verifies duplicate rejection,
Summon Lv. 8 verifies removal and an upward fit at the final cell, and
Dual Wield verifies the Equip handoff, inventory conservation and rebuilt
battle commands. The checked-in journals contain input and derived state
checksums. Preview images are generated locally by the test.

Input 17 opens the extended profile. Existing profile 16 preserves its
original menu options and save fingerprint. The direct Ability tests replay
that profile alongside the new active-list and field-return specimens.

All 269 Release checks passed. Two independent preview runs produced five
byte-identical journals and screenshots. Their isolated disk saves restored
the same state and journal, with each save's own timestamp and file checksum.
The whole battle
census matched all 4,580 prior outcomes, with 67 admitted and 144 bounded
learned records and 111 battle menu entries. The preservation audit matched
3,100 historical artifacts and the four real save slots.

- [Authority and ARM projections](ability-menu-authority-159.json)
- [Party menu census](ability-menu-census-159.json)
- [Battle corpus comparison](ability-menu-battle-census-159.json)
- [Preview regression](ability-menu-frontend-159.json)
- [Release checks and preservation](ability-menu-validation-159.json)

The next menu batch is Job, including its confirmed transition into Ability.
The Job contract already supplies the original behavior. The remaining gaps
in this scope are implementation work.
