# Debug save job validation in 0.1.183

The source was the user's Debug slot 4 at frame 8934, world map 1, generation 13.
Its SHA-256 is `bf4ba201ade3a16149e8be699e672620b53e8fdc210cd5cd5b21525a254411e7`.
The saved party was Sol in job 15 and Nacht in job 12. Closing the pending
party menu through replay input brought the field to frame 8942. Ordinary
walking reached formation 3. Each battle trial started from an independently
verified checkpoint produced by those inputs and any recorded menu changes.
The data fingerprint and exact desktop layout are recorded in the JSON.

## Coverage and evidence

| Surface | Result |
| --- | --- |
| Job change | 26 member/job pairs reached the isolated job owner. All 18 distinct playable jobs reached a live battle menu, with one character used for the eight shared jobs. |
| Learned ability slots | 77 job-linked IDs were checked on both characters. The native menu equipped 100 of 154 pairs, filtered 50 pairs, and reported an already-active rank or innate ability on 4. The JSON also includes debug-granted records with no playable job association. |
| Battle spell and F-Ability preflight | All 211 IDs were checked. 68 reached a native family service and 143 stopped at an explicit native boundary in the copied leaf context. |
| Live battle menu | 232 trials submitted all 211 spell and technique IDs and exercised 37 command IDs, including the 33 linked to playable jobs. 75 returned through an action, 11 returned without a cast, 145 stopped, and Memorandom rebuilt the command menu. |
| Live F-Abilities | All 49 were submitted. 21 returned through an action, 6 only moved the caster home without charging MP, and 22 stopped. A Freelancer with Halve MP and MP+30% enabled the five initially disabled Fusion rows. Summon with Halve MP enabled Phoenix. |
| Field casting | Of 13 IDs carrying the retail field-use flag, 12 changed their test target and paid the expected MP cost through the field effect owner. Teleport was gated and reported an unavailable field service. The other 198 IDs are battle-only by the retail flag. |

The field-casting checks used native list eligibility and the original field
effect entry on isolated copies of the members and bag. They used a single
target with deliberately prepared damage, status, or KO. The JSON records
the target's before and after state and the caster's MP. Equipping a passive
checks its slot behavior. Individual trigger behavior for passives, higher
rank substitution in an ordinary progression save, Fusion acquisition, and
post-action battle-to-field return need separate contexts. A returned turn is
a scheduler observation for this encounter and target. Full hit, effect,
and presentation conformance require more evidence.

Doublecast with White Magic Lv. 8 ran two Cure casts and paid 4 MP twice.
Memorandom rebuilt the native command list. Full Cure and Mega Raise paid
their discounted MP and returned. Mighty Wall and Gigaflare submitted but
only moved the caster home in this context. The direct action results and
isolated family preflights use different contexts and are reported separately.

## Shared runtime gaps

- The normal job-change and auto-equip flow stopped before the first battle
  menu in 16 setups with `AppearBtlCharacter requires SetMagicStatus(1,10)`.
  Removing gear through the actual Equipment menu allowed all 16 to reach
  their battle menus. FFOracle describes the start-status call in
  `docs/formats/battle_resolution.md` under `AppearBtlCharacter`, and Seraph
  already has a timed-status owner for type 1. This is a battle-start
  integration gap. An equipped replay should accompany that adoption.
- Steal and Pickpocket reached actor parameter keys 111 and 112, respectively.
  Mug reached the shared BSC child command boundary. Riposte, Backup, and
  Clarity reached opcode `0x0c` (`MSG` in FFOracle's `ffd/battle/bsc_exec.py`).
  These are useful specimens for shared BSC owner work.
- The command trials also recorded a condition subtype for Call, a flag bank
  for Flee, and actor-parameter setters for Benediction and Throw. Learned
  Curse 96 reached an enemy status-palette fade stop in the player-cast
  direction, separate from the earlier successful enemy cast.

The audit used FFOracle read-only at `cafd2c19bec43335d06d9525f9791c90f06c8616`
to check the appearance and BSC findings. The FFSeraph base was
`c427026f05721b0fb120694621c0f43f16be7ffa`. The audit records first runtime
boundaries and establishes no new uncertainty in the original behavior.

## Reproduction

Build `ffseraph_battle_sweep` in Release. Run from the FFSeraph root with a
copy of the matching Debug save and use a fresh output directory under
`build`. The widths file is the existing desktop replay fixture.

```powershell
$exe = 'build/Release/ffseraph_battle_sweep.exe'
$out = 'build/debug-job-audit'
$source = 'build/debug-job-validation/intake/slot-4.ffs'
$widths = 'reports/map-name-desktop-widths-150.txt'
$common = @('../Android/proper_obb', 'reports', $out, '--debug-jobs')
& $exe @common $source $widths
0..3 | ForEach-Object { & $exe @common "$out/debug-battle-prefix.ffs" $widths $_ 4 }
0..3 | ForEach-Object { & $exe @common $source $widths loadouts $_ 4 }
python tools/debug_job_validation_report.py $out
0..7 | ForEach-Object { & $exe @common $source $widths live-loadouts $_ 8 }
python tools/debug_job_validation_report.py $out --prepare-abilities
0..3 | ForEach-Object { & $exe @common $source $widths ability-loadouts $_ 4 }
python tools/debug_job_validation_report.py $out --prepare-extra
0..3 | ForEach-Object { & $exe @common $source $widths live-abilities $_ 4 }
python tools/debug_job_validation_report.py $out --source $source `
  --commit c427026f05721b0fb120694621c0f43f16be7ffa --output "$out/validation.json"
```

The JSON is the per-record report. The test checkpoints and raw trial streams
are local build outputs. The historical sweep still replayed its original 211
learned records and 111 menu entries in `--cases 0` mode.
The focused Release field-magic contract and live-story tests both passed.
All eight existing slot files matched the intake copies byte for byte.
