# FFSeraph 0.1.131 — Sleep, Paralysis and compatible cures

Started clean at `2803e0c47924a452f4af7ff5059c8066ab2c4fc9` (0.1.130),
2026-10-27. Sleep 29 and Basuna 10 now have bounded native spell execution;
existing Esuna 20 also clears these newly owned ailments. Compatible enemy
records 343/356/373 share the owner. Their individual encounters and a learned
player Paralysis spell are not claimed. Other actual cure bits stay guarded.

## Implementation and real routes

Native addition clears guard work, initializes quarter-timers and accumulated
recovery to -25600, applies Sleep/Paralysis and cancels commands/ready-ring
entries. Cure clears the original timer/chance words and commands. Existing
basic status and poison order is preserved. Intervals process Paralysis,
Sleep, then poison with original skip/Stop rules, speed and shared RNG. The
original hard thresholds differ: 80000 for Paralysis, 80008 for Sleep. Sleep
uses raw MND; Paralysis uses boosted VIT. Native signed wrap/truncation and
palette/pose refresh ordering are retained. Static enemy tints and overhead
sysanm 3 sequences 2/4 use existing palette fingerprints and borrowed GUI images.

Seven real menu casts pay their original cost exactly once. Sleep costs 7 MP,
Basuna 10 and Esuna 15. Sleep against Nacht returns at 7778, Basuna at 8070, and
the cured party reaches victory/results and field return at 8375. Enemy Sleep
preserves an actual miss at 7774 before a successful retry at 8094. No target
palette is applied on the miss. Undamaged enemy recovery completes at 10609
after 2,515 blocked passes and 29 accumulated-chance changes. An actual enemy
physical hit wakes Nacht at 8727 using the native 0xc00 clear request. Sleep and
Esuna return at 7778/8109 in the separate cure route. No HP/MP/RNG/status/action/
formation state is injected into any of these real routes.

Friendly physical target mode 0 remains unsupported. Its actual failed state
16268125528701309538 at 7891 is preserved and fully replays with its exact
boundary. The physical-wake proof uses a real enemy hit. Natural recovery is
separately checked on an enemy whose HP remains unchanged throughout recovery.

Paralysis has no learned player spell in the retail catalog. A clearly isolated
adapter injects pending addition/cure requests, then uses actual runtime
reflection, status, command, model, palette and recovery services. Recovery
completes at 8631; the subsequent Basuna-mask request clears native timer work.
No saved-input replay or player-selected Paralysis claim is made for this setup.

The old130 Sleep failure 11021759665017122019 verifies before rebuilding its
independent successful prefix 15557277579691468276 at 7661, Map 1/generation 14,
MP 111. Altered captures reject. Migration names the five newly owned family
IDs 10/29/343/356/373. Generic status and interval stops first reproduce their
old partial image, then only rebuild a newly owned first failed request.
Gradual stone and mixed/unowned requests keep their boundary.

## Verification and preservation

All 179 Release CTest targets pass, zero failures, 1246.87s with four workers.
The new live target fully replays 30 saved files (16 unique checkpoint
states), plus the retained friendly-target failed state. The 211-spell survey
admits 31 player IDs and retains 180 family boundaries; actual default menus
still expose 111 records. Six isolated retail effect probes execute Sleep,
Basuna, Esuna and enemy Paralysis effects, sample visible pixels and restore
object/animation/controller ownership. They are separate from actual player
input, numeric-native comparisons and full checkpoint replay.

Four independent native families compare 7,728 original ARM calls with zero
NULL hits: 1,024 spell phases, 2,816 status/interval calls, 3,696 palette calls and 192
read-only animation requests. Full normalized battle images, RNG and ordered
services/command queues are compared. The palette matrix covers 6,496 complete
controller/texture frame states, 224 actor images and 224 restored states.
Drawing compares 127 complete animation requests; 480 retail raster samples are
separate adapter coverage. All four fixtures regenerate byte-identically.
No whole Android GPU pixel parity is claimed.

All 855 earlier frozen artifacts/22 manifests and all four actual player saves
match their initial bytes. No player save is written. Normal Slot 3 remains
runtime 0.1.128, frame 13360, Map 1/generation 19, state 3246270881843632667. Slot 4
remains the separate Sol/Nacht level 30 lab. Original capture, retained boundary,
new checkpoints, source/asset identities, validation logs and screenshots are
frozen in the milestone manifest.

Gameplay0.13.0:35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
Presentation0.19.0:c0cc6681b255aace4c8695688b418df374d21897.
Menus:b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b.
FFOracle:3b798b8beb6b3d5b587182600a2aa6cb926a14e8.
FFSmith:02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc.
Twelve immutable blobs confirm relevant Android code unchanged from the gameplay
pin; only Mobile documentation differs. Both sibling trees stay clean and
untouched. No newer update adopted. Original binary/decompile/harness and
exporter/fixture identities are pinned in the native reports.

Fixture SHA-256:

- Spell phases: `2e2222724d4cb1b21f20408c82203cc894eca0f3ea0559498f62f6b5dc4b6d6c`.
- Incapacitation lifecycle: `b1661ae03adc4769aa0972840b036529bd1f776a8caa468871e1dbe010f3e7df`.
- Palettes: `2b1d464842bffca9016c8a495784522aef96a6594e9f09ce99c9cf97c5f9098d`.
- Overhead draw requests: `9a2bcf074566e9414fd7df459c3e359efde0b05e6050dcf6763becc16ad8cbb2`.

Next choices are revival/KO recovery or confusion/Berserk and command overrides.
Other target modes, actual unowned cure bits, scripts, transformations,
interception/refunds and persistent effect payloads retain explicit boundaries.
Preserve ordinary Slot 3 and the Slot 4 lab. Local commit only; never push.
