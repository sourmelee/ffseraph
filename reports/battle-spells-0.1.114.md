# FFSeraph0.1.114: spell selection and complete early White Magic

Started clean at ec4f0b351d55544e70b677a7a40ff78fef9d7580 (0.1.113).
The agreed battle-command slice is complete for the actual early party:
Equipment, Change, Focus and Diana's Cure, Libra and Poisona now have verified
command/return paths. See [the spell dependency inventory](../docs/BATTLE_SPELLS.md).

FFOracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and FFSmith
02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc remain clean and unchanged.
No newer committed model updates were available or adopted. Existing gameplay,
presentation and scoped menu pins remain unchanged. Exact git blobs and hashes
are in [the reference review](upstream-review-0.1.114.json). Neither sibling was
modified, and no moving working tree was consumed.

## Delivered behavior

Native category order/knowledge, placeholders/padding and castability feed the
battle spell list. It uses the real column count, original category glyphs,
description, MP cost and current MP. Back returns to commands; target Back keeps
the spell list. Availability follows castable bits, Silence/Toad and native costs.
The actual spell is charged once when casting begins, then finishes its native
casting/effect/application/action stack and returns to the next battle turn.

Cure uses original healing and all-target scaling through the existing pending
HP/number lifecycle. Libra shows enemy HP and weakness messages. Poisona removes
the actual enemy-applied poison/venom through the original pair-clearing rule.
Their effects include real nested controllers, textures, frame-selected drawing,
Libra outlines and normal resource release. Top-message spell glyphs use the
existing original system atlas. Rendering preserves gameplay/RNG. Desktop font,
window skin and software raster differences remain explicit display seams.

## Independent and actual-play evidence

[Original ARM evidence](battle-spells-arm.json):1280 original invocations,
zero NULL accesses.320 cost,256 hit,256 numeric damage/healing,64 poison-clear,
256 enable and128 category-list profiles. Lookup, raw RNG, knowledge/text-copy
seams are recorded. The unchanged pinned battle menu fixture additionally passes
17 spell-start and20 spell-check full-BC image comparisons.

Five real input journals verify single-target Cure (return8517), Libra (8687),
Poisona without an ailment (8519), all-party Cure (8522) and actual poisoned
Poisona (8840). MP25 becomes21/24/22 as appropriate. Cure queues healing;
Libra shows HP and weakness text; poisoned Poisona clears the status supplied
by the archived enemy attack. No spell knowledge, MP, inventory or status is
injected into the live routes. Menu and active spell-effect saves reconstruct;
rendering nested effects and Libra shapes is read-only.

The independent113 spell-list captures remain unchanged: frame8306/Map1/gen12,
failed partial9866144438831722742, successful prefix14458346686501124476.
Recovery checks the original failed tick before replaying the successful prefix.
An altered partial fingerprint rejects. Compatible97-113 checkpoints are accepted.
No player save or archived evidence is overwritten. This recreated journal is
separate from the user's screenshot's unrecorded inputs.

The archived Defend-heavy prefix can reach the unrelated enemy ACTION branch
at BSC4188 after the spell menu opens. That branch remains unsupported. The five
successful spell routes use explicit normal-attack journals. Later spell IDs,
Reflect, Runic, special/timed statuses, field magic, further target modes and
other spell/item execution families retain named boundaries. Passing these
flows is not a claim of whole-game or all-magic completion.

## Verification

All124 CTest targets pass in507.45s, including complete existing results/EXP/field-return,
Equipment, Change/Focus, audio, walking, automatic capture and save regressions.
All three final targeted native/menu/save checks pass in45.14s after the
message-reload audit fix. The repeated retail message load keeps512 spell labels
instead of accumulating another copy. See battle-spells-final-114.log.

All28 prior113,28 prior112,30 prior111,23 prior110 and16 prior109 artifact hashes
verify unchanged. Original fixtures/expected outputs were not rewritten.
[Asset hashes](battle-spells-assets.json), [artifact manifest](battle-spells-fixtures.json)
and [GitHub Desktop description](commit-0.1.114.txt) are recorded. Local commit
only; nothing pushed.

The next agreed batch is the field event/actor/root-query family and the reported
castle gate stop. Walking Poison and functional field-menu screens keep their
separate implementation boundaries.

[Spell list](battle-spells-menu-114.png), [Cure](battle-spells-cure-114.png),
[Libra](battle-spells-libra-114.png), [poisoned Poisona](battle-spells-poisona-114.png).
