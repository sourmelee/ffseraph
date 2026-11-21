# Mazewood campfire illumination — 0.1.255

Follow-up in 0.1.256: [the palette-selection correction](field-palette-selection-256.md)
resolves Alba's silhouette and establishes the original Mobile scene's different
light instructions. The 0.1.255 captures and findings below remain historical evidence.

2026-11-21. FFSeraph starts at
`e5b1fb95373738d193a4d93b924690db62c57460` (0.1.254), matching live GitHub.
FFOracle starts at `52b77fd52e7ba1e5c389b61d50e22796eefc70f8` (0.40.0),
also matching GitHub. Both main worktrees were clean; existing linked worktrees
were preserved. No push. The primary Map 801 campaign checkpoint is untouched.

## Scene identity and original mechanism

The reference is **Mazewood, Map 103, story bank 3 (Dark Chapter 2)**.
The preserved route first enters Map 103 at (20,44). Walking normally to the
event-11 approach tile (20,37) starts the resting sequence and calls **event 1**.
No story flags, events or map transitions are forced.

Event 1 resets/hides the traveling party, places the four scene actors around
the fire, establishes nighttime and starts the light before Diana speaks:

- Block 21 resets the actor palette (target mask 2).
- Block 22: `27 03 4b 4b db 00 00 01 00 01 00 00`. Palette mode index 3
  selects original mode 2, RGB **(75,75,219)**, zero duration, one loop,
  target kind 0 / mask 1 (map chips). This produces the blue nighttime terrain.
- **Block 23:** `25 06 33 01 07 00 00 00 08 00 00 00 00 08 00 00 0c`.
  Effect **6/51**, observe ID 1, draw order 7, variant 0; both endpoints
  attach to **actor/event ID 8**, flags **0x3c**. Actor IDs are resolved to
  runtime slots; those numeric namespaces must not be confused.
- Block 32 changes the separate flame actor to field animation parent **18**,
  character image **92**, palette **0**, sequence **1** (`fldchr92_0`).
  This sprite is separate from the illumination.
- **Block 37:** message **181**, Diana's `<cha0>...`, resolving to “Sol...”.
- Gramps's actor 6 is shown/moved by block 108 onward. His first laugh is
  message 203 at block 113; his post-entrance response is message 193 at
  block 182. The illumination remains live throughout both.
- **Block 284**, opcode `0x26`, removes observed effect 1; the scene restores
  ordinary appearance, sets flag 1:203 and returns control.

No `0x96` screen filter supplies this scene's darkness or glow. Illumination
6/51 contains a non-drawing parent and **two filled kind-7 triangle fans**;
it has no image or `btlanm_sp` animation dependency. Its source archive is
`btlefc_sp.dat`; the existing evaluator supplies the original repeating
30-frame key tracks, including linear color/radius interpolation.

Both fans use blend **2 = SRC_ALPHA, ONE**, with **16 rim vertices at 22.5°
steps**. The inner radius is **40**, scale 1. The outer radius is animated
around 80 in local coordinates, with **scale 2**. Initial packed RGBA:

| Fan | Center | Rim | Radius/scale |
|---|---|---|---|
| Inner | `ff7a0f77` | `ff7a0f00` | 40 / 1 |
| Outer | `ff2b0f77` | `ff2b0f00` | 80 / 2 |

At Diana's captured frame, controller elapsed is 191 but its displayed keys
were evaluated at 190, before MoveEffect increments elapsed. The outer radius
is then 84.1667 before scale. This clock ordering was preserved. The live
endpoints are (0,0) relative to the effect camera, so the light center is
**(320,192)** in the 640×384 field. Attachment follows the fire as camera/actor
positions change. Original draw order places it over the terrain and actors;
dialogue/UI is a later pass.

## Root cause and correction

The light was initialized, updated, sorted and drawn. FFSeraph reversed its
center and rim colors during rasterization, yielding two bright rings.
The original `FillCircle` takes **center first, rim second**. FFOracle's
graphics model and the original GL arrays agree. Its effects.md §3.4 had
reversed argument labels even though §4.2 and the model were correct.

`field_effect_player.cpp` now passes the colors in native order for every
field circle and the shared helper used by battle effects. The existing logo
special case already used the correct colors and remains visually unchanged.
No new radial effect, color, radius, curve, map exception or asset edit was added.

The old torch assertion expected zero center alpha and increasing outward
brightness. It was corrected using native evidence, with stronger decreasing
falloff checks. Historical fixture files and expected outputs were not rewritten.

FFOracle **0.40.1**, `a8b7fe7054478d259ec2dbe4f6a356b80e242215`, corrects only
the contract labels and adds an explicit native-derived color-array test.
Its renderer/model behavior remains unchanged. The export's authority pin
remains the original 0.40.0 code revision because those oracle tools did not change.

## Native and live verification

[Native manifest](field-circle-arm-255.json) pins the original ARM64 binary,
retail effect archive, FFOracle tools and synthetic parameter fixture.
`tools/export_field_circle_arm.py` runs original controller initialization,
SetViewParam and Draw down to GL for 6/51, 6/52 and 6/58: **24 profiles,
32 fans**, all matching FFOracle. The frozen fixture contains parameters,
not copyrighted effect records or images. Default execution verifies;
`--write` refuses to replace existing evidence. These are GL-array comparisons,
not original-device GPU pixel comparisons.

Authentic source checkpoint:
`build/play-248/checkpoints/c2n1-103.ffsave`, frame **582886**, position
**(20,44), layer 0**, page 2, flag 1:203 clear. Persistent fingerprint
**15744620487303381821**; SHA-256
`d214583557d92d4ced1dd61f00d14ec0d99ef00710162538209e164464a16ca0`.
This is an archived copied continuation, not an independently demonstrated
uninterrupted campaign. Its initial ordinary reload is outside the cutscene;
normal walking is necessary to start the real approach event.

| Capture | Frame | Runtime fingerprint | Event stage |
|---|---:|---:|---|
| A | 583360 | 5644460139813774940 | Light live; waiting before Diana's line |
| B | 583506 | 8816149562667059760 | Event 1, block 37, message 181 |
| C | 584597 | 16424496985316662028 | Event 1, block 113; Gramps approaching |
| Arrival | 585551 | 8447232322712401518 | Event 1, block 182; entrance complete |
| D | 587037 | 17463820663885209238 | Control returned; light and endpoint objects released |

All four A/B/C/D frames, fingerprints and RNG counts match the pre-fix run
exactly. Android and Mobile asset variants match all five stages. The new
story test writes separate `.ffsave` captures, verifies the actual 6/51 data
binding, live fire endpoints and draw order, and restores B deterministically.
Expanded 960×528 views preserve every pixel of the original central 640×384
region. Restoring the older **0.1.254** B session in 0.1.255 also preserves
its endpoint and renders byte-identically to the new B capture.

The supported Mobile asset directory has identical story/effect/animation
archives to Android, with converted art. This verifies both FFSeraph launchers;
it does **not** establish identical illumination in the original DoCoMo/JVM
release. A corresponding native Mobile capture was not performed.

## Results and visual limits

- **10 distinct focused CTests passed** across the final runs: new circle
  contracts; both live campfire routes; attachment contracts/rendering;
  field story rendering; screen filters; battle effects; native saving;
  historical title checkpoints. Logs: `build/campfire-255/focused.log`
  (8/8, 89.85 s) and `story-complete.log` (3/3, 3.63 s; circle overlaps).
- **31 FFOracle checks passed**: graphics state/matrices/images/shapes/vectors,
  effect lifecycle synthetic/vectors and keyframe vectors. Native 24-profile
  checks are separate. Full current **325-test** local suite not run.
- New circle regression fails before the correction and passes afterward.
  Early test-driver failures were a wrong build-target name and confusing
  actor IDs with slots; the latter was corrected by resolving slot ownership.
- Reference: `screenshots/campfire.jpg`, SHA-256
  `d29bb377a4f5a4cf3975615a8a65ad04423fe3abceb28a691407ea4ad412de31`.
  Before/after 640×384 and expanded images, sessions and logs are kept under
  `build/campfire-255`; native scene tests use unique directories under
  `build/campfire-story-255/{android,mobile}`. No original screenshot or
  proprietary checkpoint is committed.
- `build/campfire-255/campfire-comparison.png` shows identical Diana-line
  gameplay before/after, with the inverted rings replaced by warm falloff.
  B changes 85,903 pixels; D is byte-identical after effect cleanup.
  These are field-only frames; dialogue text/state is recorded separately.
- **Alba remains a dark silhouette in both before and after images.** This
  pre-existing appearance/palette seam was not fixed or hidden. Pixel-perfect
  screenshot parity and an interactive original-device comparison are not claimed.
- All 36 protected player/Debug save hashes, the archived source checkpoint,
  and the original reference image remain unchanged. Native save format stays
  unchanged; archived runtime cutoff advances to 254. No new ability admission
  or advancement of the primary Map 801 campaign is claimed.

## Reproduction

Build `seraph_field_circle_tests` and `seraph_campfire_story_tests`. Configure
`FFSERAPH_CAMPFIRE_CHECKPOINT` to the verified native source above (not shipped).
When available, CMake registers `field_campfire_story` and
`field_campfire_story_mobile`; otherwise those optional route tests are absent,
while the retail circle contract remains available with local assets.

Next investigate the separate character-silhouette owner, then resume the
preserved Bubbly Water campaign. No original-behavior uncertainty blocks this
Android illumination correction.
