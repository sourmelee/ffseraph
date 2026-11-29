# Styx and the Underwater Temple reunion

FFSeraph 0.1.272 advances the copied Chapter 4 route from the
[Styx approach](temple-styx-route-271.md). The starting commit was
`9177cc5eababe7f8e54831e992274e75398e3361`. The route uses normal
headless inputs on Android and Mobile assets. It writes evidence and
checkpoints below `build/styx-271` and `build/styx-272`.

| Stage | Result on both asset sets |
| --- | --- |
| Preparation | Group Cure and three Ethers from the existing inventory, then Equip → Optimize for four active members. The two runs reached frame 928733, state `11807706757516697150`, RNG 213802. |
| Formation 148 | Styx's 15,000 HP reached zero at frame 934875. Two party members survived. Victory reached frame 935199, RNG 218673. Dusk used Strike late in the fight after handling status recovery earlier. |
| Original stop | Event 12, block 376, offset 6634 on Map 1015 stopped at `0x7C`. The retained prefix is frame 938044, state `4072820167327300294`, RNG 218675. An idle tick is sufficient to reproduce it. |
| Reunion | The same tick clears both scripted progression commands and completes the subsequent grants. Frame 938045 has state `16324458480841076655` and RNG 218675. |
| Controllable field | Underwater Temple 1F, Map 1015, (10,9), layer 0, frame 938075, persistent fingerprint `15571415658015673379`. Both sides rendered the restored and continued field at 640×384. |
| Exact session reload | Both restores preserve frame 938075, runtime fingerprint `8263713990268811605`, and RNG 218675. |
| Ordinary save exchange | Android → Mobile and Mobile → Android cold-load and settle at frame 938117 with matching persistent fingerprint `291357345269015661`. |

The old build stops first at `SetMemberLevel` (`0x7C`). With that command
alone wired up, the same retail tick stops at `ChangeJob` (`0x0B`),
block 383, offset 6675. Both now use the existing member, job and bag
owners. `SetMemberLevel` handles direct and indirect operands, absolute
and relative changes, and all occupied slots in party order. It uses the
original EXP table, refreshes derived stats, and caps current HP and MP.
`ChangeJob` checks the learned-job mask before invoking the same job
change used by the menu.

Member 19 was already level 40 with 219480 EXP at the retail stop and
the requested job 19 was unavailable. The live replay preserved that
level, EXP, and job 32. The following event commands granted magic
117–121 and assigned equipment 175, 0, 260, 322, and 383. No RNG draws
occurred on that tick. The successful level changes and learned-job
dispatch cases are covered separately by the ARM fixtures.

FFOracle authority is `b913dbefd22cb44987d5195b772adb431a9007ab`,
`docs/formats/events.md` (progression) and `docs/formats/ability_job.md`
(job changes). The frozen source `tests/fixtures/field_prog_vectors.json`
has SHA-256 `a9b722c540d5a7ea0268bb36ccea074708b72dbe9c2c946bb68efd87fb1b5880`.
The original Android library used by those vectors has SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
`tools/project_field_progression_vectors.py` projects 32 level cases
and 26 job-dispatch cases. Two synthetic level cases require padded rows
beyond the retail EXP table. The job-menu contract suite checks the job
change itself, with equipment return and ability-slot initialization.

All five focused CTest suites passed: field progression, field vitals,
job menu, native save, and historical title/checkpoint replay. The
Windows desktop target built. The campaign route used original retail
records through the native engine and sampled the field renderer headlessly.

- Ordinary: `build/styx-272/{android,mobile}-reunion/continued.ffsave`
- Exact headless session: `build/styx-272/{android,mobile}-reunion/continued-session.ffsave`
- Original stop prefix: `build/styx-271/{android,mobile}-finish-early/stopped-session.ffsave`
- Battle driver and logs: `build/styx-271/fight.cpp` and `{android,mobile}-finish-early.log`
- Single-tick verification: `build/styx-272/reunion-proof.cpp` and `{android,mobile}-proof-final.log`

Restore the original stop with `seraph_native_session_probe`, the
matching asset root, a fresh output directory, and a 2000-tick budget.
The probe uses headless text layout 10. The ordinary saves are the
checkpoints for desktop play. The next mandatory trigger after the
reunion remains to be exercised.
