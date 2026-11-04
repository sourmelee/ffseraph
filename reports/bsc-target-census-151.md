# Battle capability census — 2026-11-04

Runtime 0.1.151: generic BSC target owner enabled; admission predicates and historical outputs unchanged.

## Coverage and evidence tiers

| Metric | Count |
|---|---:|
| magic_records | 512 |
| command_records | 50 |
| bsc_distinct_records | 840 |
| bsc_slots | 2050 |
| reachable_instructions | 23768 |
| probe_contexts | 4580 |
| learned_records | 211 |
| admitted_learned | 67 |
| unsupported_learned | 144 |
| actual_menu_entries | 111 |
| distinct_scripts_with_observed_unsupported | 238 |
| distinct_scripts_with_target_boundary | 7 |
| new_admissions | 0 |
| genuine_re_blockers_demonstrated | 0 |
| raw_unsupported_script_contexts | 676 |
| original_null_precondition_contexts | 24 |

## Learned-record implementation gaps

All 144 stop at the existing family guard before payment/RNG. Categories below describe decoded dependencies behind that guard, not deeper executed failures.

| Capability | Records | IDs |
|---|---:|---|
| direct-resolution-family-integration | 12 | 67, 68, 69, 70, 101, 102, 103, 104, 107, 226, 227, 230 |
| elemental-resistance-status | 8 | 234, 235, 236, 237, 238, 239, 240, 241 |
| scripted-action-owner | 90 | 12, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 83, 84, 85, 87, 91, 95, 97, 98, 99, 100, 105, 108, 109, 110, 111, 113, 114, 115, 116, 122, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 157, 165, 168, 169, 171, 172, 175, 176, 177, 178, 180, 181, 183, 184, 185, 186, 188, 192, 193, 194, 195, 196, 197, 198, 200, 203, 220, 221, 223, 224, 225, 228 |
| status-application-family | 11 | 44, 71, 72, 86, 96, 106, 112, 222, 229, 231, 232 |
| sustained-song-dance-field-parameters | 15 | 117, 118, 119, 120, 121, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132 |
| weapon-element-enchantment | 8 | 243, 244, 245, 246, 247, 248, 249, 250 |

## Magic entry probes (all 512 records, spell context)

| Outcome | Contexts |
|---|---:|
| entered-family-service | 133 |
| leaf-returned | 1 |
| unsupported | 378 |

## Command dispatch probes (all 50 commands; no full-command completion claim)

| Outcome | Contexts |
|---|---:|
| command-child-dispatched | 29 |
| scene-dependency | 21 |

## BSC first boundary across entry contexts

| Outcome | Contexts |
|---|---:|
| absent-hook | 839 |
| actor-or-external-parameters | 180 |
| actor-status-flags | 6 |
| bsc-attack-suboperation | 2 |
| bsc-service-or-opcode | 413 |
| command-child-action | 4 |
| original-null-precondition | 24 |
| returned-in-context | 837 |
| scene-dependency-unmeasured | 1337 |
| scheduler-continuation-unmeasured | 28 |
| status-or-battle-condition | 30 |
| target-selection | 17 |

## Limits

- Three fixed actor/HP/status contexts do not exhaust branches or RNG.
- Stop at first unavailable native owner, scene callback or scheduler yield; do not fake continuations.
- Returned scripts are context returns, not action/payment/render/field-return conformance.
- Semantic capability behind the family guard is a dependency classification, not an executed deeper failure.
- Alias slots are deduplicated by original record identity. Cross-surface records are not added into a misleading unique total.

## All magic-table failures (spell context; includes enemy/command records)

| Capability | Records | IDs |
|---|---:|---|
| ambiguous-needs-inspection | 34 | 63, 64, 65, 66, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 88, 89, 90, 92, 93, 94, 204, 205, 206, 207, 208, 209, 210, 211, 242, 255, 268, 296, 308, 344 |
| direct-resolution-family-integration | 60 | 67, 68, 69, 70, 101, 102, 103, 104, 107, 216, 217, 218, 226, 227, 230, 253, 254, 278, 282, 283, 297, 298, 299, 300, 301, 302, 315, 318, 319, 321, 322, 326, 327, 342, 354, 355, 360, 362, 364, 368, 370, 379, 385, 386, 398, 403, 407, 410, 424, 432, 433, 446, 449, 460, 467, 468, 477, 481, 483, 494 |
| elemental-resistance-status | 17 | 234, 235, 236, 237, 238, 239, 240, 241, 256, 257, 258, 259, 260, 261, 262, 263, 264 |
| scripted-action-owner | 168 | 12, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 83, 84, 85, 87, 91, 95, 97, 98, 99, 100, 105, 108, 109, 110, 111, 113, 114, 115, 116, 122, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 157, 165, 168, 169, 171, 172, 175, 176, 177, 178, 180, 181, 183, 184, 185, 186, 188, 192, 193, 194, 195, 196, 197, 198, 200, 203, 214, 215, 219, 220, 221, 223, 224, 225, 228, 279, 280, 281, 284, 285, 286, 287, 289, 290, 292, 293, 294, 295, 323, 328, 363, 397, 402, 408, 409, 411, 412, 413, 414, 415, 416, 417, 418, 419, 421, 437, 438, 441, 442, 444, 445, 447, 450, 451, 452, 453, 454, 455, 457, 458, 459, 461, 462, 463, 464, 466, 469, 470, 471, 472, 475, 476, 479, 480, 488, 489, 491, 495, 497, 500, 501, 502, 503, 504, 505, 506, 507, 509, 510 |
| special-death-or-result-flow | 5 | 303, 314, 332, 333, 388 |
| status-application-family | 65 | 44, 71, 72, 86, 96, 106, 112, 212, 222, 229, 231, 232, 233, 251, 269, 270, 271, 275, 276, 277, 291, 304, 305, 306, 307, 309, 310, 311, 312, 313, 316, 341, 345, 347, 349, 350, 351, 352, 357, 369, 372, 377, 382, 383, 389, 390, 391, 395, 396, 401, 404, 406, 425, 427, 428, 431, 434, 435, 465, 473, 474, 478, 486, 493, 496 |
| sustained-song-dance-field-parameters | 15 | 117, 118, 119, 120, 121, 123, 124, 125, 126, 127, 128, 129, 130, 131, 132 |
| weapon-element-enchantment | 14 | 243, 244, 245, 246, 247, 248, 249, 250, 265, 266, 267, 394, 484, 508 |

## Replayed live route

Exact existing Castle Lux journal: frame 13424, map 600, generation 20; player motion action 2. Field menu available at this exact frame: False (the saved frame is during walking). Retained boundary: ''.

Observed maps: [0, 1, 100, 101, 200, 300, 301, 400, 600]; battle formations: [1, 2, 5, 150]; active command IDs: [0, 1]; active magic IDs: []. These are observations in this journal, not proof of all branches of those families.

Every magic, command and distinct script record, its references, dependency sites and individual observed first boundaries are in `battle-capability-census.json`.

## Reproduction

Run `tools/battle_capability_census.py` with the Python recorded in `build/CMakeCache.txt`. Requires the existing Release library, local retail archives and the original Visual Studio compiler. Use `--output build/census-repeat --no-build` for an independent rerun; compare the JSON byte-for-byte. The baseline HEAD assertions intentionally require review when HEAD changes.

Preservation: 2936 file hashes, 43 manifests and four real player saves verified. External sibling observations are recorded separately in preservation-observation.json; immutable Oracle blobs are consumed.
