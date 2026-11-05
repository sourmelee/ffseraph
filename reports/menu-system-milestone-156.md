# Config and save-menu integration — 0.1.156

Date:2026-11-05. Baseline Seraph HEAD:
`c01d19c8634f5eaea27457bdbaecaa5546aeeef8` (0.1.155).
Scoped Oracle authority:`10d02645de06db1880a7a95488c8aeeff42ece88`.

The party menu now exposes Config, Quick Save and the original-gated Save
entry. This follows the user's revised priority before further story work.
Seven PC Config controls reach their actual gameplay/audio owners. Save uses
the existing protected checkpoint slots; Quick Save has a dedicated file and
title continuation. Story progression remains on hold.

## Coverage

| Party-menu capability | Before | After |
|---|---:|---:|
| Implemented command entries | 4 | 7 |
| Remaining command families | 6 | 3 |
| New entries | — | Config, Quick Save, Save |
| Config controls exposed on PC | 0 | 7 |

All ten main entries are inventoried. Job, Ability and Row remain implementation
gaps. A Save entry disabled by the original eligibility script is classified as
an original gate, not an unsupported screen. The new frontend opening profile
is explicit; frozen older menu profiles and their predicates remain intact.

The complete battle rerun covers512 magic records,50 commands,840 distinct BSC
records and4,580 contexts. Every magic/command/script outcome and aggregate
metric matches the retained152 baseline. Learned admission remains67/211,
with144 bounded IDs and111 actual battle-menu entries. Unsupported raw script
contexts remain676:24 original NULL preconditions and652 implementation gaps.
No spell admission predicate or historical expected output changes.

## Authority adoption

Adopt now: original Config property groups, menu selection and save/suspend
control flow, and the real field save-eligibility common. The existing Oracle
models for menu text, engine-called commons and map headers provide the
integration contracts. Config's numeric callback boundary is source-delegated;
named original calls supply a scoped conformance matrix for that boundary.

The Save script exposed the missing map-load initialization of special variable
5:6 (FC byte0xdc36). The source and existing ARM-verified map-header model set
it to1 on every map load, including reload. That confirmed implementation gap
is integrated without approximating save permission or inventing a new rule.
The new adopted-state fingerprint covers the value and later VM writes.

Review only: Android binary save storage, the fifteen-slot original scene,
automatic suspend timing, device touch/orientation controls and billing widgets.
The native PC keeps its established `.ffs` checkpoint, slot and audio adapters.
The original save-format contract is not a requirement to replace those owners.
Existing gameplay, presentation and menu pins stay unchanged. Oracle/Smith
remain read-only. No genuine original-behavior uncertainty is demonstrated.

## Runtime behavior

Config exposes BGM/SE levels, Wait/Active, Return/Remember, six battle speeds,
six battle-message speeds and the existing Original/Chiptune adapter. Music and
both effect channels have separate category gains under the existing host
master/mute control. Changing volume does not restart or stop channels. Timing
and command memory use the fields already consumed by battle initialization,
the ATB scheduler and command completion. Settings persist in replayed saves.

Save evaluates common `(constant word0x0c | byte0x1d)` and requires its actual
bank2 variable0 result to equal1. It preserves the common's VM side effects.
The logical drawing query runs in the deterministic menu model; rasterization
is read-only. Activation checks the gate again. Lux's town specimen disables
normal Save, while the world-map specimen enables it. The host overlay reuses
three story slots, the protected fourth debug slot and default-keep overwrite
confirmation. Back returns to the party menu.

Quick Save defaults to No, then performs normal menu closure before an idle-field
checkpoint is written to `quick-save.ffs`. Success returns to the title, where
Continue Quick Save loads it. Cancellation writes nothing. The previous file
and all numbered slots survive write failure; the live game stays recoverable.
Cancelling a candidate load preserves the current game. This is the original
Suspend intent with an explicit deterministic PC-storage handoff, rather than
an implementation of Android's binary resume record or automatic suspend.

Input kinds13–15 append after existing kinds. Host acknowledgements and explicit
preference metadata add no game ticks and never inject actors, items, positions
or progression. `StoryReplay` performs no physical save writes. New state fields
are hashed only after system-menu adoption, so old journals keep exact checksum
shapes. Existing active-menu saves can be closed and reopened into the new profile.

## Conformance and representative proof

| Original matrix | Cases |
|---|---:|
| Config states, including signed slider boundaries and every value-ID group | 464 |
| Main selection: Config/Quick Save/Save, masks, keys and Save gate outcomes | 48 |
| Recorded top-level original calls per export | 512 |

The two sealed exports are byte-identical. Widget, input, audio, hardware and
save-eligibility callbacks are explicit prescribed services; no complete Android
widget parity is claimed. The original binary, source, helper, model and fixture
hashes are pinned. All exported values are synthetic, with no NULL hits or
retail packets/text committed.

The actual Win32 frontend test exercises seven Config controls, field actor/RNG
suspension, both Save outcomes, Quick Save No/Yes, title continuation, cancelled
load, failed write, numbered-slot protection, overwrite cancellation/confirmation
and field return. Four complete checkpoints replay exactly and reject altered
state checksums. Independent whole runs produce identical checkpoint journals
and result metadata. Read-only captures of Config, confirmation, title, slots,
resumed and returned fields are inspected; PNGs remain in build storage.

The world source was saved with its previous party-menu profile already open.
The test closes that menu through ordinary Escape before opening the new profile;
it does not reset the menu or force field control. Test save/preferences/diagnostic
paths are isolated. A development diagnostic overwrite was recovered from its
matching retained automatic capture, and test diagnostics now have their own
directory. The original player last-stop and item-reward capture remain intact.

All262 Release CTests pass with eight workers. The validation report pins tested
sources, both native libraries, executables, conformance, full test log and
preservation checks. All3,046 baseline hashes and four current real saves remain
exact. The frozen155 library and118 exact headers remain reproducible. The
unrelated Mobile launcher is untouched; nothing is pushed.

## Integration outlook and next batch

The live story boundary remains playable Lux at15181/map500/generation22.
Diagnostic menu work introduces no new story map or natural battle. Route
coverage remains ten distinct maps and formations1,2,5,150. The new active
systems are seven PC Config controls, original save permission, normal save
handoff and explicit suspend/continuation; Android save import/export is separate.

Next, implement the generic battle item-reward/result owner using the retained
Android-assets capture from0.1.151, frame14535/map1/generation20:

```text
BattleScene retained BattleScaduleWin item drops require original item-result ownership: formation 1 from Map 1
```

That is a confirmed implementation boundary matching the user's report. The
complete and before checkpoints, metadata and text are retained read-only.
Consume current Oracle victory/reward authority, cover inventory/payment and
result-screen sequencing, then replay this actual encounter. Story advancement
stays paused while that blocker is addressed. See
[the menu owner and reproduction notes](../docs/MENU_SYSTEM.md).
