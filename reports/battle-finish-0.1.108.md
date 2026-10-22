# FFSeraph0.1.108 — Diana drawing, EXP, results and field return

Started clean at6529df504d27715771f98007060cdef8643e235e (0.1.107), two local
commits ahead. The user requested Diana's attack investigation together with EXP
distribution, results and field return. This is one local milestone; never push.

## Investigation and scope

The user's Diana stop worked on retry; no exact diagnostic was captured, so its
cause is unconfirmed. The unchanged107 renderer independently fails at8407 with
`Effect variant environment color is not implemented` when every battle frame is
drawn. Previous route checks drew only setup, flash and particle frames, missing
that path. The final route draws1034 battle frames, including22 variant frames
and Diana's real equipped weapon70 motion at8729. Its existing weapon animation
entry4 is implemented; the missing shared variant-colour renderer is now supported.
See[drawing reproduction](diana-attack-107-draw.log). That deliberately stopped
107 probe retains its old later-boundary assertion; it is diagnostic evidence,
not a claimed passing old test.

MtxEfcData::Draw39573 copies one36-byte environment record from the original
section23 for each category0 layer when a nonnegative in-range variant is active
and the effect is not nested. It resets the environment after that layer. The
existing variant-vector parser is retained unchanged; drawing reads the raw full
records. BindTexture45447 and color4f::Add34708 define multiply/add clamps and
GL_MODULATE/GL_BLEND selection. Native float words verify all four tested mode
values, tint, alpha, palette colours, blend and environment projections. The PC
pixel-centre sampling/compositing seam remains explicit; Android GL pixel parity
is not claimed.

## Progression, results and return

Original AddExp140872 writes signed32 wrapped EXP, clamps below0 and against row98.
Its unsigned slot<9 guard permits the real next-party slot0 alias. LevelUp140833
clears learned count, checks unsigned slot<8, compares signed level and calls the
existing independently verified SetJobStatus refresh chain only when eligible.
Native synthetic progression cases own24 member records and all three8-cell
party groups; unknown/invalid member storage is not fabricated.

Win cases2/3/4/5/100/101/104/200/201/300 now route EXP, skips, level messages,
summary input wait, fade and no-drop completion into existing EndBattle and scene
release. Positive eligible AddAp and nonempty item results remain boundaries.
Original result layout65819 supplies both windows, localized reward/header labels,
remaining EXP/AP text, gapped party rows, alignment and up-state colours. The
existing opaque PC window skin/font renders that original layout.

The ordinary return exposed a separate over-strict binder: hidden actor10 retains
sequence1 on a parent with one sequence. Original SetAnimeID37050 stores it; Draw
rejects the unavailable sequence by drawing nothing. Removing the extra bind-time
rejection preserves the actor's state and permits the real reload. No guessed
animation or control reset is inserted.

Verified actual route:

- Enter formation4 at8064; four real enemies, party slots0/1/3.
- All four KO/disappear;52 strips execute1040 steps and release52 owners.
- 49 flash rasters,76 active-strip rasters, one real Poison interval.
- Gil300→308 once.36 EXP becomes12 per survivor: Sol97→109, Diana0→12,
  Glaive97→109; levels unchanged.4 AP becomes0 because all current jobs are
  ineligible. Inventory stays unchanged; no cure, AP or drop reward invented.
- Result windows show8 gil/12 EXP and real remaining EXP (64/33/64); AP displays
  the original unavailable string. The original member-string calculations read the
  persistent members and loaded tables.
- Field input returns at9115/Map1/gen13/cell71,77/RNG930. HP53/25/61,
  Diana Poison1 persist. Battle model/effect owners are released and field
  resources rebound.32 right-held ticks move to76,77 at9147.

## Source pins and independent evidence

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc have no newer committed development
since107; both remain clean. No sibling source/model update adopted. The existing
map2000/2001 evidence remains a future asset audit opportunity. Exact gameplay
35d1207868f7ef3b072d0d529b5b08a56b4bdb96, presentation
c0cc6681b255aace4c8695688b418df374d21897 and Item
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b pins remain unchanged.
[Upstream review](upstream-review-0.1.108.json).

[Artifact manifest](battle-finish-fixtures.json) pins the prior18 audited artifacts,
original routine ranges and the new fixtures, logs and screenshots.
[Native evidence](battle-finish-arm.json) pins original ELF, decompile, frozen
harness, exporter and fixture SHA-256.512 EXP/LevelUp cases compare complete
member images and refresh traces.320 Win cases compare complete normalized BC,
EXP/learned counts and refresh traces, including level-up message branches.
256 texture cases compare exact float words.84 native result drawings compare
window geometry, labels/values, coordinates, alignment, visibility and colours.
1684 top-level original calls produce1172 profiles, with zero NULL hits. MATH,
EXP/LevelUp and AP eligibility run natively. SetJobStatus is a recorded trace seam
in these isolated profiles; live code uses the real previously verified refresh
chain. Fixed level text/bounded C-string copying, localized drawing and GPU
services are documented seams. No RNG or battle result is prescribed.

Existing conformance imports remain frozen at build/map-transition-oracle-source.
No prior expected fixture is edited. Frozen progression.py consulted before the
work has SHA fd5d20750a8eb567bb7f74e85c2bfd5730e80d17d1208746b4b539b1fc5128d6.
Original decompile/binary and helper hashes are recorded in the native manifest.

## Checkpoints and validation

Before implementation, the unchanged107 core/driver archived its exact9064 failed
tick. [Intake hashes](checkpoint-0.1.107-intake.json) pin that library, driver and
`pc_checkpoint_0_1_107_exp.ffs`. Migration first verifies the whole old failed tick,
then independently reconstructs its successful prefix before EXP routing. Existing
99..106 migrations, queued Poison, active strips, victory wait and post-gil saves
remain covered. The returned-field checkpoint reconstructs actual EXP, wallet,
HP/status, fields and released owners without double grants. Tests/snapshots do
not modify user saves or audio preferences.

Release build and all112 CTest targets pass, zero failures,1029.96s. The Windows
Diana/results/returned-field snapshots were visually inspected.

Exact-input Windows snapshots were inspected:
[weapon motion](battle-finish-diana.png),[results](battle-finish-results.png),
[returned field](battle-finish-field.png). Integer-only nearest-neighbor scaling
remains unchanged. The user's exact intermittent Diana stop still needs its
message/tick if it recurs; the independently reproduced rendering hole is fixed.

Next user-ordered milestone: original field main menu, real party/status and
navigation. Eligible AP/learned messages, drops, defeat/escape and other combat
commands remain explicit. Battle equipment and Change follow the field menu.

[GitHub Desktop commit description](commit-0.1.108.txt).
