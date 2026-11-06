# Job menu in 0.1.160

Job completes the ten-entry keyboard party menu. The member picker uses five
positions and the job list uses the original learned-job mask, side filter,
and order. Jobs can be previewed with the seven stat comparisons or their
level rewards. One JP raises a valid job's level cap by one, up to 20.

| Owner | Adoption |
|---|---|
| Numeric Job status and equipment | Reuse Seraph's existing numeric, passive, castable-magic, and inventory owners. |
| Learned-level regrant | Adopt the verified initial Job status pass. Its ability grants rebuild innate slots and refresh derived state in source order. |
| Job menu | Adopt the original list, mode and cursor behavior, stat preview, cap confirmation, and Freelancer mastery grant. |
| Job commit | Adopt the original Job → Ability → Equip chain, including inventory checks, the refreshed job model, and automatic Optimize. |

The scoped pin is FFOracle `10d02645de06db1880a7a95488c8aeeff42ece88`.
The projected ARM cases cover the Job status refresh, ChangeJob, job list,
opening, and keyboard frames. For numeric tests the recorded downstream
equipment-stat response is applied between calls so a Recollect rewrite
survives until the next original refresh.

The original preview changes job twice, restores the prior equipped gear and
ability cells, and runs the equipment refresh. This retains missed-knowledge
grants, the HP/MP clamp, and the hidden item-zero inventory count. The preview
uses a temporary member and bag until the sequence succeeds. The desktop
uses inline notices, a keyboard cap confirmation, and a single preview model.

The real route remains at Lux, frame 15181, map 500, generation 22.
The menu is exercised on that original checkpoint. The separate recorded
Sol/Nacht lab supplies a mastered Warrior preview, a refused cap at 20,
the Job handoff with Jump in a new cell, and an isolated disk save.
Input 18 opens the new menu profile. An active 0.1.159 Ability checkpoint
replays with its original profile and fingerprint.

All 271 Release checks passed, including 94 projected ARM Job cases and
the original item-drop recovery. Two independent preview runs produced
six matching journals and screenshots. The disk saves restored the same
payload, with their own timestamps and file checksums. All 4,580 battle
census outcomes matched the baseline, with 67 admitted learned records,
144 bounded learned records, and 111 battle menu entries. The preservation
audit matched 3,115 historical artifacts and all four real saves.

- [Authority and ARM projections](job-menu-authority-160.json)
- [Party menu census](job-menu-census-160.json)
- [Battle corpus comparison](job-menu-battle-census-160.json)
- [Preview regression](job-menu-frontend-160.json)
- [Release checks and preservation](job-menu-validation-160.json)

The next milestone resumes the real story from Lux. The lab journal stays
separate from the live route.
