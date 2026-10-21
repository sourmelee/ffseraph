# FFSeraph 0.1.103 — original enemy disappearance

Started from clean e6c1d88459afbd6c2e81f7e5b895a84898f8fc37 (0.1.102).
The user's confirmed order remains 1 → 4 → 3 → 2: random encounters;
original field main menu/status/navigation first; battle equipment; Change.
This checkpoint continues random combat. No push or sibling repository edits.

## Committed upstream review

FFOracle was clean at 41d53be43a621727387c2b59d94ee2127ae21ee7. Its six
new commits since 34bdd251 add exact/palette-independent tileset genealogy,
leave-one-chapter-out checks, conservative map context, fuzzy review and an
independent context assessment. They offer future map reconstruction tools,
not corrections to battle disappearance. Fuzzy candidates require independent
map evidence. The ffd/battle, ffd/field and tests/fixtures paths are unchanged.
No newer runtime model or fixture is adopted. [Exact review](upstream-review-0.1.103.json).

Gameplay 0.13.0 / 35d1207868f7ef3b072d0d529b5b08a56b4bdb96,
presentation 0.19.0 / c0cc6681b255aace4c8695688b418df374d21897 and
scoped Item / b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain fixed.
FFSmith remains clean at 859a2b0d7e998a31f59af43c4f84b8cd122a1be4.
Only exact committed FFOracle blobs were read; neither sibling was modified.

## Original behavior and evidence

EneActionDead (decompile 90026), MtxParticle Initialize/Exec/Draw (49574,
49716,49760), manager Exec (50119), PaletteExec (171773) and original
SoundCtrl reservation/stop now drive action 24. The static image's fixed
color/event1 profile fades over 20 ticks. Its real logical dimensions select
max(3,height/8) horizontal strips. Original model home coordinates, fractional
UV rectangles, ordered allocations, strip velocities and native retirement are
preserved. An exhausted pool skips individual strips, as the original does.
The source model hides once; step 100 stops SE2, resets the action and maintains
KO/visibility or sets animated death sequence 9. Missing images and animated
actors follow their distinct native branches. No disappearance RNG is added.

The PC software raster handles this specific GL_BLEND profile, floating UV
edges and original particle-before-sprite order, including mirrored battle
coordinates. The game canvas retains integer-only nearest-neighbor scaling.
Other palette, particle, death variants and HUD owners retain explicit bounds.
Original death/flee effects 13/11 use the secondary channel; stopping them leaves
music and primary effects independent. Scene finalization releases occupied known
particle payloads; unknown payloads preserve the previous unsupported boundary.

The new immutable ARM fixture uses the original library and exact gameplay-pin
harness. It covers 40 profiles: varied logical sizes (including fractional strips),
empty/exhausted/ample pools, missing images, invalid textures, static/animated
models, flee flags and existing waits. It checks whole normalized BC images,
124 full initial particle images, 2,852 whole particle frame hashes and native
DrawImageEx projections, 920 palette/manager states and exact SE fields across
22 frames. 4,928 original top-level calls, zero NULL hits. Only texture/manager/
animation/draw host services are prescribed; no RNG or battle result is mocked.
[Exporter, fixture, binary and harness hashes](disappearance-arm.json).
Existing expected fixtures and registered conformance inventories are unchanged;
these scoped projections do not promote an entire native family.

## Live encounter and saves

The unchanged Counter opening and real Right/Up walking enter formation 4 at
8064, Map 1/generation 12/cell 71,77. Its first enemy now finishes disappearance;
19 active-particle rasters and 14 attack-flash rasters are checked without advancing
state. All13 strips execute260 native particle steps and retire before combat resumes, and the KO model remains hidden.
Original battle-local totals remain 9 EXP / 2 gil / 1 AP, zero drops; persistent
members, money and inventory are unchanged before victory.

The next actual stop is 8287 / Map 1 / generation 12 / RNG 522:
`BattleScene retained SetAtkTargetBuf requires original enemy fallback selection: formation 4 from Map 1`.
Implement original SetAtkTargetBuf (81740) fallback selection next, then continue
toward ordinary end checks, victory/rewards and field return. Random combat is
not complete. The user's screenshot at 5800/formation 2 identified the same
action24 boundary; this checkpoint's full live replay uses formation4, without
claiming to reproduce their exact input history.

Before production edits, an unchanged 0.1.102 core and isolated capture driver
archived the failed 8259 disappearance tick. [Archive provenance](checkpoint-0.1.102-intake.json).
The complete old failed-tick fingerprint verifies before rebuilding its successful
prefix; continuation creates the real strips once. The compatibility guard covers
this exact action24/step0 boundary across formation numbers, including the reported
formation2. Old 0.1.99/100/101 upgrades still verify. An active-disappearance save
replays complete particle images, allocation order and identical pixels. The new
fallback-stop checkpoint and frozen retry are also checked. No user saves or
preferences are touched by tests/snapshots, and old files are never rewritten.

## Validation

The first full run passed106 targets and exposed Windows stack overflow
0xc00000fd in the existing field test. Expanded native palette start/end work
made its inline512-slot arrays exceed the stack budget when several scene owners
were local. Palette storage now lives on the heap with independent value copies;
its native slot count and behavior are unchanged. No test limit or expected output
was relaxed. The full release suite passes after this correction.

Release build and all107 CTest targets pass, zero failures,297.90s. Three actual preview frames were inspected; the final-release mid-disappearance PNG is byte-identical after the storage correction.

[Checkpoint hashes](disappearance-fixtures.json),
[GitHub Desktop description](commit-0.1.103.txt).
