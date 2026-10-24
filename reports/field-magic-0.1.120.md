# Field Magic 0.1.120

Started from clean56749a410c804edfa72609c1848c11682207f34c. The user continued
following the recommended field Magic target. The enabled screen now covers
actual command/spell discovery, availability, caster/member selection, single/all
targets, effects, MP payment, repeat/cancel/no-effect, saves and field return.

## Pinned authority

The fourteen immutable source/blob records in `upstream-review-0.1.120.json`
compare field-use/equipment models, vectors, oracle, tests and format documentation
at existing menu pinb17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b and inspected
committed head3b798b8beb6b3d5b587182600a2aa6cb926a14e8. They are unchanged.
No newer update is adopted. Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96
and presentationc0cc6681b255aace4c8695688b418df374d21897 remain authority.
Smith02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc stays untouched. Only immutable
blobs and the frozen ARM harness are used; sibling working files are not imported.

## Independent native verification

The new fixture runs512 original CreateMemberMenuCommand,512 MakeList_Mgc and
512 UseMagic invocations (1536 top-level calls). It checks native unstable sort
order and command enables, visible spell IDs/icons/columns/selection flags,
complete eight-member cast images, ordered refresh/model/sound services, MP costs
and random draws. Known personal/shared spells and abilities, aliases, holes,
side masks, hidden/unequipped abilities, placeholders, MP/status/Toad restrictions,
Teleport answers, full/partial HP/MP, cures, revival and single/all effects are
covered. The fixture regenerates exactly:
`3ad0ffa43d4e8b2d5c816504a30bb2b153e6e55ce8c6ffcfe2c0c0f947131691`.

The initial harness probe used the party selector where an active-bag selector
was needed; original layout21730 corrects that setup. Missing-caster probes also
exposed original NULL dereferences for nonfixed formulas. Validated native
profiles use the defined fixed path when no caster exists, with zero NULL hits;
the PC separately checks and retains the undefined-path guard.

Resolved IsMagicLearn answers, IsTeleportEnabled, exact memset, equipment refresh,
model allocation/clock, SE/SE2 and GetRand are named isolated seams. Production
connects existing real owners and refresh/resolver chains. No model-derived
numeric expected output is substituted. Visible list behavior is verified;
unused scratch bytes, full MenuFunc and GPU pixel parity are not claimed.
The shared item effect implementation retains all prior original Items fixtures.

## Actual gameplay and replays

The original116 walking-Poison checkpoint supplies genuinely injured/poisoned
Diana at23 HP/25 MP. Her existing learned Poisona costs3 MP and removes Poison.
Cure costs4 MP and restores38 HP, leaving18 MP. A repeated Cure on that full
single target spends no MP. Caster switching, target cancel, all-toggle and
read-only drawing are exercised. Field actors/events, inventory and wallet stay
unchanged during the menu. No live members, items, status, flags or RNG state
are injected to make the scenario pass.

All seven full checkpoints replay:

| State | Frame | Map/gen | Fingerprint |
| --- | --- | --- | --- |
| commands | 9171 | 1/13 | 3618481536231804611 |
| list | 9181 | 1/13 | 13466626049643892222 |
| target | 9191 | 1/13 | 11622661105518358746 |
| poisona | 9192 | 1/13 | 7228776505156936809 |
| cure | 9204 | 1/13 | 2772116202161796639 |
| return | 9244 | 1/13 | 3069892078694359513 |
| walking | 9245 | 1/13 | 13254710689180683281 |

The historical119 active Items checkpoint also reproduces its complete8773010205048207321
fingerprint with its old capability. New journal kind6 and separate metadata
allow new Magic while keeping kinds4/5 behavior. Compatible97-119 saves validate;
old restored menus gain Magic after closing/reopening. Q/E masks are accepted only
in their active command/spell-list context.

A separate prepared copy of the retail party verifies whole-party Cure with one
charge, depleted MP returning to the disabled spell list, and refusal to cast
again. This fixture changes copied HP/MP and uses explicit random words; it never
enters the live story journal. The older, farther castle-return route at7209/
Map1/gen14 and player save slots remain intact. This is a menu milestone, not a
claim that the story progressed beyond that existing branch.

## Validation and limits

All136 unique Release CTest target names pass:6 focused checks in138.74s and
130 remaining checks in481.68s. Names are checked against generated Release
CTest definitions, so filtered numeric IDs cannot hide duplicates or omissions.
The final package builds; original Magic and frozen Items comparisons also pass
after packaging. Actual list, targeting and post-Cure PNGs are inspected, including
portrait/hint spacing, dimmed Libra, MP costs and restored HP/MP.

Event-driven spells, Teleport/special field services and native menu-close event
handoffs stay unavailable without MP loss. Equipment, Ability, Job and Formation
screens remain future work. Font/geometry, keyboard mapping and allocation handles
are desktop seams. Integer scaling, audio behavior and existing story boundaries
are preserved. All283 old frozen artifacts from eleven109-119 manifests match.
Exact evidence hashes are frozen in `field-magic-fixtures.json`.

The GitHub Desktop description is `commit-0.1.120.txt`. Local commit only; no push.
Next choices are field Equipment or continued story exploration.
