# Battle capability priorities — 2026-10-30

Observed first boundaries outrank speculative raw uses; enemy AI and architectural reuse outrank isolated cosmetic counts. Risk/authority/value judgments are reviewed prose, not invented numerical completion scores.

| Rank | Capability | Impact | Risk | Why |
|---:|---|---|---|---|
| 1 | Generic BSC target selection and saved-target ownership | 266 observed script frontiers; 125 bank0 / 141 bank1; 72 blocked learned dependencies | moderate | Largest observed shared frontier; reused by enemy turns, counters, death hooks and bank-1 commands. Exact existing source provides generic owner, so avoid another script-specific service switch. |
| 2 | Generic BSC ATTACK execution and damage/apply phases | 214 static script uses; 75 blocked learned dependencies | moderate-high | High gameplay leverage, including monster scripts, but target owner is a prerequisite; do not treat all opcode uses as newly passing records. |
| 3 | Generic nested command / weapon-child action owner | 659 static script uses; 35 blocked learned dependencies | moderate-high | Completes command families instead of individual physical abilities; modifiers, saved targets and event parameters must retain original stack/sequence ownership. Static uses include already-supported ordinary AI actions. |
| 4 | Direct magic resolution / status application integration | 23 blocked learned records | moderate | 23 learned records, but a low-risk admission-by-category change alone would hide effect, payment and status differences. Valuable after the action backbone and a story checkpoint. |
| 5 | Sustained song / dance field-parameter owner | 20 blocked learned records | moderate | 20 family records use repeated/timed/interruption behavior, not 20 unrelated spell implementations. Fewer immediate enemy-AI first boundaries than targeting. |
| 6 | Elemental resistance / weapon enchantment status modes | 16 blocked learned records | moderate | 16 records form two coherent mode families. Good bounded later work; raw count does not outweigh generic AI targeting. |
| 7 | Fusion execution | Unlock count not established | high integration | Strong existing authority; F-Ability admission and native Fusion execution are separate metrics. Requires command/action/menu/learning integration, so current entry census cannot assign a credible unlock count. |

Static dependencies overlap and include implemented paths; counts must not be added or advertised as guaranteed admissions. No story-critical boss count is established by this census.

## One next batch only

266 observed script target frontiers (125 bank0, 141 bank1); 136 linked magic records, of which 72 are currently blocked learned IDs. No complete new spell or specific boss is promised by targeting alone.

One bounded targeting milestone, then return immediately to Castle Lux exploration and diagnose the next real story boundary. Do not queue another battle batch just to raise admission count.

### Scope

- Port original BSC_SetTarget mode dispatch at the generic native adapter boundary, including preset/self/previous/last-attacker/copy-action selectors.
- Preserve target mask/filter/order, last/preset pointers, selected-vs-owner distinction and original random draw ordering.
- Share existing target-save/load semantics through an explicit target-list owner; preserve nine saved lists and thirteen target slots.
- Keep existing script-specific ATTACK/command/presentation guards; never automatically enable later capabilities just because TARGET now succeeds.

### Oracle authority

- ffd/battle/bsc_exec.py:_selector/BSC_SetTarget dispatch
- ffd/battle/auto.py:set_atk_target_buf
- ffd/battle/physical.py:set_target
- ffd/bsc/vm.py
- tests/fixtures/action_oracle_ai_vectors.json
- tests/fixtures/bsc_vm_vectors.json
- tests/fixtures/battle_oracle_vectors.json

### Seraph components

- src/battle_action_request.cpp/.h
- src/battle_script_runtime.cpp
- src/battle_script_revival.cpp/.h
- src/battle_script.cpp
- src/field_story.cpp (target-list service binding only)
- tools/battle_capability_probe.cpp and whole-corpus classifier

### Evidence required

- Consume pinned target/AI/VM vectors; no new original captures unless an actual contradiction is found.
- Target matrices: absent/invalid selection, empty targets, dead/Stone/off-field targets, both sides, self exclusions, weighted/decoy RNG, all modes and saved-list boundary indices.
- One deep journalled family proof: selection/cancel, one resource payment, nested action yield/resume, no extra sibling payment, deterministic checkpoint replay, results and field return.
- Read-only render/target-order evidence for representative list ordering; preserve every historical expected output.
- Rerun full corpus; group records newly crossing the boundary. Admission requires downstream conformance too, not mere entry success.

### Regression specimens

- magic 147 — Precise Shot: Preset target + nested weapon child; later child dependencies remain explicit.
- magic 137 — Burning Slash: Preset target and saved-list composition; exercise selected/owner distinction.
- magic 202 — Mega Raise: Existing dead-party target/revive regression.
- command 22 — Jump: Existing takeoff preset and delayed command; command23 landing preserved.
- magic 162 — Boost Jump: Existing self/preset and command45 landing regression.
- bank0 48 — Opening enemy: Existing random-party story regression.

TARGET alone does not authorize admission of all 72 dependent learned abilities. The existing magic-family guard and subsequent op/service gaps remain real; the milestone can be successful by completing the original targeting abstraction even when full-action admission gains are smaller or zero. No implementation is included in this review.
