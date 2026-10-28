# Offensive F-Abilities — 0.1.141

Started clean at `1db1ee4e6b631a2ce61243b194bd82c68cd10470` (0.1.140).
No newer upstream update is adopted. Original binary, decompile, private harness,
retail record/asset/message, original capture, fixture and render hashes are frozen.

## Scope and original behavior

Nine previously bounded F-Abilities now use the existing original HP, timed
status and effect owners. There is no new scalar math or presentation owner.
Retail command 5 is named F-Ability, verified directly from the original
message table. The earlier Blue naming survives only in internal identifiers
and evidence filenames; the UI retains the original retail name.
Only category 16 HP damage with supported formulas 1/2, optional timed Stop,
owned flags and effects enters this family. Drain, MP damage, other mixed
statuses, scripts, specials and extra/shake dependencies stay explicit.

| ID | Retail name | MP | EFD entry | Result |
| --- | --- | ---: | ---: | --- |
| 155 | Magic Missile | 8 | 131 | HP |
| 156 | Magic Bomb | 10 | 129 | HP |
| 160 | Magic Bomb 2 | 16 | 134 | HP |
| 163 | Aqua Breath | 22 | 137 | HP |
| 170 | Dark | 32 | 147 | HP |
| 174 | Deep Freeze | 38 | 146 | Stop |
| 187 | Tempest | 42 | 164 | HP |
| 189 | Magic Bomb 3 | 48 | 165 | HP |
| 199 | Dark Star | 86 | 169 | HP |

Aqua Breath and Dark Star target the original all-enemy row (-4), in native
model order, with one shared effect. Aqua Breath's explicit tint overrides
the normal screen state. Dark Star's 0x200 priority path sets and clears
foreground work and eligible target priority flags. Other spells use native
per-target effects, target palettes, default black preludes when requested,
reflection, source attribution and existing damage application. Deep Freeze
queues Stop in the same target-damage pass; the original timer owner applies
and advances it. Status immunity and target scaling remain original.

Reviewed scripted examples stay guarded: Piercing Blast 161, Self-Destruct 178,
Grand Delta 183, Meltdown 184, Shock 193 and Gigaflare 203. Their nonzero
scripts require a separate native script milestone. White Wind 173 stays
owned by the previous current-HP formula family. General F-Ability support spells,
command/loadout families, Runic/refunds, field activation and Auto-battle
remain outside this admission.

Before implementation the unchanged 140 library, all 110 headers and frozen
140 helper were preserved. Real F-Ability menu input independently captures all
nine original failures before MP payment. The first driver attempt learned
that Aqua Breath uses the all-enemy row -4, preserving the three completed
captures before continuing. Original complete failed states verify before
successful-prefix reconstruction; altered states reject. No golden rewrite
or live combat-state injection is used.

Independent native evidence executes 4,176 original ARM calls: 576 scalar,
576 HP, 576 complete target-damage, 1,008 cast, 864 use and 576 effect phases.
It compares whole normalized images, RNG and ordered external services,
with zero NULL hits and byte-identical regeneration. It covers both sides,
self targets, resource refusal, reflection, misses, defenses, elements,
Stop queue/immunity, shared effects and tint/priority state. Isolated cases
are distinct from real-input live coverage. Eleven retail asset probes
execute all nine effects, both shared target partitions, sample pixels
and restore resource ownership. No original GPU pixel parity claim.

Actual input-only routes resume each original failure, pay the exact cost
once, deal HP damage and complete results/field return. A separate Shell/Reflect/Deep Freeze route returns damage to a surviving
party member and checks applied Stop, frozen ATB and expiry. Every distinct
complete saved
file is fully replayed; only byte-identical entire files within each
session are deduplicated. Final counts, evidence hashes and limits are in
the accompanying milestone report and immutable fixture manifest.

All four real saves and all previous frozen artifacts remain unchanged.
No newer upstream update or save-format change is adopted. Existing mutable
HP/group preflight tests explicitly retain their old category-16 boundary;
their original frozen expected outputs are preserved.

## Original captures and actual returns

The unchanged 140 library, 110 headers and unchanged frozen 140 helper were
preserved before implementation. All 18 original before/failed files verify
byte-for-byte. Original library/header/helper/driver/command hashes verify;
the source comparison permits only the recorded CRLF/LF normalization.
Complete failed states verify before prefix reconstruction, altered states
reject and every resumed cast pays the exact original MP cost once.

| Spell | Original stop | Successful prefix state | Failed state | New cast return | Field ready |
| --- | ---: | ---: | ---: | ---: | ---: |
| 155 | 7646 | 9649414050758270798 | 16868058740498775711 | 7756 | 7949 |
| 156 | 7659 | 1577701201079664428 | 1668932267100310327 | 7749 | 7932 |
| 160 | 7663 | 4977924840548024147 | 13046013550495060000 | 7763 | 7946 |
| 163 | 7665 | 642995499820501611 | 3683430926997741044 | 7795 | 7858 |
| 170 | 7688 | 15386789691073487975 | 6359256233088529101 | 7788 | 7955 |
| 174 | 7705 | 4167828705393632039 | 144715988301879244 | 7855 | 8010 |
| 187 | 7713 | 18126772064840815362 | 5519606208965417781 | 7849 | 8008 |
| 189 | 7711 | 15367903938961966679 | 9953656162488527060 | 7831 | 7994 |
| 199 | 7740 | 12926030749694752166 | 17912147272588966267 | 7930 | 7993 |

All original stops are Map 1/generation 14, MP 111 before payment. Every result
route completes in the original battle and restores a controllable field.
The separate Shell/Reflect route returns Deep Freeze from Goblin 5 to Sol 0.
It queues 615 HP loss, leaves Sol at 389 HP, applies Stop, holds ATB/menu ownership
while stopped and expires at 8831 before results and field return.

## Final verification

All 220 Release CTest targets pass: 219 in the full run, followed by the
corrected survey's successful rerun (2178.96s combined; full run eight workers).
New evidence compares 4,176 original ARM calls, zero NULL hits, and regenerates
byte-identically. All 85 saved files are read/checksummed; all 63 distinct
complete files are fully replayed. The 211-spell survey now has 54 admitted
player IDs and 157 family boundaries; actual menus expose 111. Six inspected
renders match complete fully replayed checkpoint bytes.

Native breakdown: 576 scalar, 576 HP, 576 full target-damage, 1,008 casting,
864 use and 576 effect calls. Whole normalized images, RNG and ordered service
requests compare to original ARM expectations. Formula 2, immunity and other
edge variants are explicit isolated inputs; retail records seed every cohort.
Eleven retail probes execute all nine effects, sample pixels and restore all
owners, including both partitions of shared Aqua Breath and Dark Star effects.
All live checkpoint bytes match their earlier smoke route files. Each distinct
complete input journal fully replays; no partial-journal shortcut is used.
The output archive prefixes session IDs to preserve repeated checkpoint names.

## Test corrections retained for review

Initial original capture discovered the actual all-enemy row -4 for Aqua Breath;
the first three successful captures were preserved before continuing. The nine
live resumed routes passed; the initial extra test attempted an enemy-only
Deep Freeze on a party member and could not submit it. A real Reflect setup
replaced that invalid menu request. Follow-up checks initially mistook Defend's
bit20 for Shell and Deep Freeze's timed mask 8 for Sap. Existing native Stop
expectations were already correct. Read-only replay inspection confirms Sol
HP 389/B8=2; corrected checks use Shell factor 24 and Stop timer/ATB/expiry.
The full run also exposed the survey’s stale support classification for Magic Missile; its existing success/MP checks now include the newly owned family, and the survey rerun passes. These attempt logs are archived. No gameplay or frozen expected-output change
was made to accommodate a test. Current native fixture regenerates exactly.
Retail message inspection also corrects earlier Blue terminology to F-Ability;
historical internal filenames/identifiers are retained, original UI unchanged.

## Preservation, upstream and next choices

All 1,773 earlier artifacts / 32 manifests retain exact working and raw Git bytes.
All four real saves retain their original hashes. Slot 3 remains runtime 128,
frame 13360 / Map 1 / generation 19 and loads read-only in the updated desktop build.
Slot 4 remains the level 30 Sol/Nacht lab, World Map catalog-only. No save-format
change, new resource owner, live-state injection, sibling write or push.

Gameplay `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` (0.13.0), presentation
`c0cc6681b255aace4c8695688b418df374d21897` (0.19.0) and menu
`b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b` remain exact. Oracle 0.32.0
`f2b061fcabb7b15fe212040406983e415ed1e5f7` and Smith
`02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc` are unchanged. Oracle was already
dirty, including its harness. Only immutable Git blobs and the private pinned
harness are consumed. The five relevant battle modules remain byte-identical
to the gameplay pin. Memorandom and 22-byte 0x96 SetScreenFilter/camera/backdrop
corrections stay review-only. Other command, support, script, field, Runic/
refund and Auto-battle boundaries stay explicit. No original GPU parity claim.

Next choices: support F-Abilities, separately pinned field presentation/story,
or Memorandom. The user chooses before the next implementation.
