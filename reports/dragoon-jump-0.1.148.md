# Ordinary Dragoon Jump — 0.1.148

Started clean at dcd8d680154c809a9f03bd9cba433b3a9511ab5b. The user selected
ordinary Jump commands 22/23. The later display-controls commit remains intact.
No newer upstream update is adopted; no push occurs.

The exact retail command bodies, script bytes and decoder-source hashes are in
dragoon-jump-retail-records-148.json. Takeoff 822 executes four packets, ending
with COMMAND 23; its trailing FF is not executed. Landing 823 executes seven
packets and uses the original 200% physical attack/status 5. There is no MP cost,
Boost palette/shake sequence or synthetic apply packet. The existing parent
action applies damage, restores standing and completes rewards/field return.
See docs/BATTLE_DRAGOON_JUMP.md for record ranges, services and reproduction.

## Original failure and setup limits

The original combat library is built from unchanged committed dcd8d68 sources.
Two explicit setup-only translation units add journal input kind 10 and its
separate Dragoon loadout; they do not change a combat handler. Their exact
sources/headers, helper, library and capture files are hashed in the baseline
manifest. This is not an unchanged whole executable. The original failure is
frame 7840, PC 142862/opcode 104. Repeating the final capture reproduces all five
previously archived original files exactly. A sixth resting-menu checkpoint is
recorded for independent effect probes and full menu selection.

Original debug profile 1, its Slot 4 file, all other player slots and historical
journals stay exact. The separate profile 2 selects mastered Dragoon job 9 and
innate ability 62; native slot/stat refresh only clamps existing HP/MP. Real
Equipment input removes automatic-status gear and equips ordinary Spear 115.
Actual collision-safe walking reaches formation 1. No live HP, status, stock,
RNG or battle-state injection supplies a result.

The full old failed state reproduces before successful-prefix reconstruction;
tampered state rejects. Two packets (flag and COMMAND) remain after that prefix.
Independent fresh selection executes all four takeoff and seven landing packets.

## Validation

- Complete Release build, then all **251/251 CTest targets pass** in 1176.89
  seconds with eight workers, including the previous 248 targets and the later
  display-controls changes. No previous test, fixture or expected output changes.
- **768 original ARM calls**, zero NULL hits: 256 physical landing profiles and
  512 command-transfer profiles. Complete normalized images, RNG use and ordered
  external services match. Fixture and metadata regenerate byte-identically in
  a separate directory. The original binary, private harness and decompile
  hashes are enforced before execution.
- **26 saved output files / 20 distinct complete journals** fully read/checksummed
  and replayed. Deduplication uses byte-identical complete files only. All six
  original setup/failure checkpoints also replay; altered failed state rejects.
- **Three live Jump continuations**, including two fresh command-menu choices.
  MP remains 101 throughout, native charge is 1440, airborne intervals span
  142/142/146 frames, and native pending damage is -485/-485/-451. Both routes
  complete actual results and controllable field return (8161 and 8464).
- **976 battle frames render**, with no field fallback. Both exact retail effects
  (EFD 1:2/3, durations 30/40) complete, sample visible pixels and restore all
  original controller/animation/object resource counts.
- **Seven canonical captures inspected**, all rendered with `--tick 0` and checked
  against the saved frame: menu, takeoff, airborne charge, landing, standing,
  results and controllable field. Desktop integer rasterization is retained;
  no Android GPU pixel-parity claim is made.
- **2,652 previous manifest entries / 2,650 distinct frozen files**, all matching
  recorded SHA-256 and raw Git bytes, plus **39 exact previous manifests** and
  **all four actual saves**. No actual save-slot write occurs.

The existing spell survey remains 211 learned, 67 admitted, 144 explicit family
boundaries and 111 actual menu entries. Jump adds ordinary commands rather than
changing spell-family admission. Exact gameplay, presentation and menu pins stay
unchanged; sibling Git states and source hashes are recorded separately.

## Preserved boundaries and development diagnostics

Command 47/script 847, other transfer owners, unrelated scripts, Auto-battle,
Memorandom, newer field presentation and existing rendering boundaries remain
guarded. Malformed stack depth 8 and nonzero persistent wait-effect handles
reject before mutation. Native external animation/wait-effect services are
observed seams, separately exercised by live journals, not GPU claims.

Initial setup attempts hit the existing automatic-status appearance boundary
and an incorrect equipment-menu key sequence. Final setup removes that gear
through real input; no appearance boundary is broadened. The native kind-to-bank
mapping resolves effect kind 0 to bank 1, entries 2/3. Early probe/capture issues
were test setup errors; only the final complete evidence is passing validation.
The final render captures explicitly disable the preview's default 533 ticks.

The command and effect original expected fixtures for all earlier milestones
remain untouched. FFOracle and FFSmith remain read-only. One verified milestone
is committed locally, with the GitHub Desktop description in commit-0.1.148.txt.
