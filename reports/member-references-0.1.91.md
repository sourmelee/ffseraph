# FFSeraph 0.1.91 — member/item references and live continuation

Validated 2026-10-20. Started at clean HEAD
`802305670b61f712cd6dead46c22bc8abc535bb3` (0.1.90). The user asked to continue
with the recommended member/equipment reference milestone. The local commit
containing this report is titled `Read persistent member and item references in the field`.
Resolve its exact ID with `git log -1 --format=%H -- reports/member-references-0.1.91.md`.

## Authority and implementation

Gameplay remains FFOracle 0.13.0, commit
`35d1207868f7ef3b072d0d529b5b08a56b4bdb96`; presentation remains 0.19.0, commit
`c0cc6681b255aace4c8695688b418df374d21897`. No newer sibling source or fixture is
adopted. The prior committed-development review is retained in
[0.1.89's report](help-dialog-0.1.89.md). FFOracle and FFSmith are untouched.
All original expected fixture bytes remain unchanged.

Source: GetReferenceChara (decompile line 121632), GetReferenceItem (122296),
GetItemData (141621), GetMemberNo and IsAbilityLearn, with frozen 0.13.0
event_refs.py/references.py and the original Android ARM binary. Exact hashes
are recorded in [the input manifest](member-reference-fixtures.json).
All 82 prior input entries, five party entries, 15 Help entries, 17 zoom entries
and 55 frozen gameplay source files verify. New evidence uses the already frozen
0.13.0 ARM helper; no moving Python imports are used.

Target 4 now reads persistent member records through borrowed providers; target
7 reads loaded item records. Signed bytes/halfwords, raw 32-bit values, current
job indexing, party first-match/-1, shared/personal ability bits, ignored-index
branches and original diagnostic/zero defaults are retained. The existing type-3
inventory stock path remains intact. Bank copies and map resets retain the same
providers; changes in the actual status records are visible immediately.

[Precise scope and ownership limits](../docs/FIELD_MEMBER_REFERENCES.md): missing
owners remain unsupported. New Game's 21 initialized members are preserved;
no other records are synthesized. Negative ability indices, magic reads outside
the owned member image and invalid item/null records remain explicit boundaries.
No item/learning mutation or generic service completion is introduced.

## Actual story

Both unchanged New Game input schedules execute the formerly blocked comparison:

```text
common 281 / block 2 / payload 18943 / opcode 0x3d
3d010204001f0004000000040207018900000000000000000004
member 0 / equipment slot 4 versus item 393 / identity
```

The real loop reaches work31=7, returns from common 281, continues through common
262 and enters common 267. The exact next unsupported packet is:

```text
Counter frame 7852 / established frame 8212
Map 1 / generation 12 / common 267 / block 32 / payload 7882 / opcode 0x3d
3d00020b00000004000000040609000000070000000800060022
Field reference target 11 requires an unimplemented service at event 267 block 32 offset 7882
```

Its left reference is target 11/parameter 0/type 4/index 4:
GetReferenceEtc -> GetSceneEffectActive. Its right operand is constant/input
target 9/type 7/index 8. No result or branch is guessed. The existing frozen
reference contract identifies the query; this is an ordinary next implementation
candidate, not a new research blocker.

Frames remain unchanged because this stop occurs later in the same event pass.
The view transition remains current 0/requested 1; the new 12-frame black fade
still has state/next 1/1 and progress/duration 12/12 before its first tail tick.
The visually inspected desktop capture correctly retains that black overlay.
Tests verify a nonblack map raster underneath, unchanged drawing state and no
premature view/fade advancement.

Party `[0,6,-1,7,-1,-1,-1,-1]`, Sol HP 71/MP 21, player event 125/layer 0/cell
(66,84)/direction 1 and actual load `[1,0,66,84,1,0]` survive. Counter result/RNG
remain 0x100/230; established result/RNG remain 0x200/144. Retries preserve frame,
party, members, battle words, RNG and completed lifecycle. All earlier combat,
return, reload, FullHeal, joins, Help and zoom checks remain asserted.

## Validation

- Release build passes: `build/member-final-compile-0.1.91.log`.
- Complete CTest: **92/92 pass**, zero failures, 145.52 seconds; summary
  `build/member-ctest-0.1.91.log`, full detail
  `build/member-ctest-detail-0.1.91.log`.
- Initial focused reference/both-route verification: 3/3 pass, zero failures,
  11.90 seconds; final packet assertions are included in the full run.
- 768 new original ARM records: 512 character queries, 256 item queries, zero
  return/diagnostic mismatches and zero NULL accesses. The original ability,
  party-position and item-lookup callees run natively; only printf is prescribed.
  Fixture/exporter/helper/binary hashes: [ARM report](field-member-arm.json).
- 51 existing evref member records compare return, diagnostics, pass and NULL;
  51 existing subref item records compare return, diagnostics, lookup order/ID
  and NULL. These are subsets of mixed families, not whole-family promotion.
- Native ownership checks cover live signed equipment reads, record updates,
  map-reset/provider lifetime, missing members/owners, unsafe aliases and ability
  short-circuit behavior; read-only queries preserve all supplied images/RNG.
- Desktop capture: `build/member-map1-0.1.91.png`, frame 7852, Map 1. Log:
  `build/member-preview-0.1.91.log`; exact artifact hashes are pinned.
- Frozen input entries and whitespace are checked before local commit.

Registered native **2635/0/1402**, field **1033/0/3172** across 18 transports,
350 separate effects and presentation **200/0/400** remain unchanged. All 150
whole actions, the full evref/subref families and the full producer family remain
pending. Separate groups/subsets overlap and are not a unique aggregate or a
game-completion percentage. Full 3D perspective/fog/GL, broader combat, menus,
audio, saves, field input and later story remain open.

## Reproduction and next choices

```powershell
cmake --build build --config Release
ctest --test-dir build -C Release -j 4 --output-on-failure
./build/Release/seraph_member_reference_tests.exe tests/fixtures/field_member_arm.txt ../Android/proper_obb build/event-oracle/field_evref_vectors.fov build/event-oracle/field_subref_vectors.fov
git diff --check
```

`tools/export_field_member_arm.py` regenerates the independent ARM evidence from
the pinned local harness/binary. It excludes stock, already verified separately,
and unsafe out-of-image aliases; it does not import live sibling modules.

Recommended next story milestone: connect the reached scene-effect active query
to its existing owner and follow both routes to the next real boundary. Other
reasonable choices are the deferred Memorandom command-memory correction from
the committed FFOracle review, or field perspective/presentation. Present these
choices before implementing another milestone. Keep one verified local commit;
never push. [GitHub Desktop description](commit-0.1.91.txt).
