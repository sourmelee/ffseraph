# Memorandom remembered-command correction — 0.1.149

Started clean at 7337847d829a2256edfb4d1e7e65af1edfc22d4d. The user selected
Memorandom after ordinary Dragoon Jump completed. Only the memory correction
from FFOracle commit f2b061fcabb7b15fe212040406983e415ed1e5f7 is adopted.
No push occurs. Display controls and both Jump milestones are preserved.

## Corrected behavior and exact authority

Original EndBattleMenu first commits the command, then resets the persistent
member record when command memory is exactly 1. With Memorandom bit 30 set,
the record remains cleared: command -1, kind/count 0 and picks/modes/slots -1.
Only an ordinary choice copies command and per-pass data afterward. Hand bytes
4a8..4ab, padding 496..497 and entry IDs 4bc..4c3 are not reset. The six menu
lists release in their original order after menu actor/command cleanup.
Cancellation, menu/phase gates, other memory settings and RNG are unchanged.

The frozen older model wrote the command before checking Memorandom, which
caused a deliberate unsupported boundary in FFSeraph. The newer committed helper
and menu model match the native reset. Exact Git blobs for auto.py, menu.py,
battle_menu.md and battle_menu_vectors.json, their SHA-256 hashes and Git object
IDs are recorded in upstream-review-0.1.149.json. The committed fixture has 918
cases, including 44 EndBattleMenu cases; it is reviewed authority, not a claim
that FFSeraph executes all 918 menu cases. AST comparison verifies that automatic
command code outside record_last_command is unchanged from the gameplay pin.
No sibling working module or moving fixture is imported.

The independent native matrix runs 768 original EndBattleMenu calls with native
SetCommand, CalcMyTimer, MATH, GetCharacterParam and AddCommandQueue. It compares
complete normalized battle/member images, RNG use and ordered external pose,
wait-effect and list calls. It covers memory settings -1/0/1/2, Memorandom clear/
set, confirm/cancel, menu/phase gates, null cancellation, actor slots 0/1/4,
pass data, ignored Memorandom pass counts and randomized full member images.
Original binary, decompile, boot fixture, private harness and exporter hashes
are enforced/recorded. The fixture and metadata regenerate byte-identically
in a separate directory, with zero NULL hits. Widget internals and Android GPU
output are not native-matrix claims; the actual live menu is exercised separately.

## Recorded setup and original failure

The unchanged committed 0.1.148 combat library is linked with two explicit
setup-only translation units: story_save and debug_profile. They add journal
input kind 11/profile 3 and its scoped command-memory fingerprint. Exact source,
header, helper, capture and original library hashes are recorded in
memorandom-baseline-149.json. This is not an unchanged whole executable.

Only the idle Sol/Nacht lab can select Sol's compatible mastered Light-side
Memorist job 13/innate 64. Native ability/stat refresh clamps current HP/MP to
the new maxima without replenishment. Actual Equipment input removes automatic-
status gear. Collision-safe walking reaches formation 1. Sol first remembers
ordinary Defend 3, then selects Memorandom and Change 4 with his real self target.
The original failure is frame 8097, with remembered command 3, C0=0x60000000 and
201 consumed random draws. All eight original setup/menu/failure files replay.
The complete failed state verifies before successful-prefix reconstruction;
tampered state rejects. No battle-state, stock, HP/status or RNG injection supplies
a result. Neither ordinary profiles nor any actual player save is overwritten.

## Validation

- Complete Release build and all **253/253 CTests pass** in 1071.91 seconds
  with eight workers, including the previous 251 targets and display controls.
- **768 original ARM whole-image comparisons**, zero NULL hits and byte-identical
  fixture plus metadata regeneration in a separate directory.
- **17 output files / 17 distinct complete journals** fully read/checksummed and
  replayed; deduplication accepts only byte-identical complete files. All eight
  original checkpoints also verify, including the complete failure before resume.
- **Two real routes**: resumed commit 8098 and fresh menu-selected commit 8099;
  completed Change 8107/8108; next menu 8381/8382; subsequent normal Defend memory
  write 8394/8395. Both preserve 111 MP through Memorandom/Change and preserve
  the native hand/entry bytes. Actual Attack/Fire owners complete results and
  controllable field return at 8769/8770.
- **1,626 continuation battle frames render** and **seven exact saved-frame
  captures are inspected**, using `--tick 0`: ordinary menu, random menu, cleared
  commit, next menu, subsequent ordinary commit, results and field return.
- The broader spell survey remains **211 learned / 111 actual menu entries /
  67 admitted IDs / 144 explicit family boundaries**. No spell family is added.
- **2,736 earlier artifact entries / 2,734 distinct files / 40 previous
  manifests**, early frozen control authority and **all four actual saves** retain
  their SHA-256 hashes and committed artifact bytes. No player-slot write occurs.

Tested source and local binary hashes are recorded separately. The immutable
evidence manifest includes all native inputs, checkpoints, captures and reports.
Current implementation/progress files evolve under Git; earlier evidence remains
frozen. Sibling Git states are recorded before and after; FFOracle/FFSmith are
read-only. The existing gameplay/presentation/menu pins retain all other owners,
and this memory exception is separately pinned.

## Preserved boundaries and development diagnostics

General Auto-battle, remembered-target cursor selection, persistent wait-effect
release, command 47 and unrelated script/rendering owners remain bounded. The
old discrepancy guard is retained solely to validate archived failed journals.
Native external pose/list/effect services are observed seams; no general GPU
parity claim is made.

An initial lab setup chose the wrong side's job and correctly refused before
mutation; final capture uses Sol's compatible Light-side Memorist. An early
driver repeated remembered Defend and hit the existing remembered-target cursor
boundary. The final driver uses actual Change and alternating commands, waits
for menu input readiness and selects Fire's real ID 25. These were setup/driver
diagnostics; only the final complete run is counted as passing evidence. No
production boundary is relaxed to accommodate those inputs.

See docs/BATTLE_MEMORANDOM.md for the contract and reproduction. One verified
milestone is committed locally; commit-0.1.149.txt is its GitHub Desktop description.
