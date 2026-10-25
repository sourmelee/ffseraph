# Battle execution survey and enemy physical magic

Milestone 0.1.123 starts from clean commit
`c7d54cb7aedc2f5ae6888796e6ce6933f603c476` (0.1.122).
The separate Sol/Nacht lab is the source for a repeatable execution survey.
No player save is rewritten and normal story progression is retained.

## What the survey proves

`ffseraph_battle_sweep` restores the frozen prepared 122 lab with its original
seed 1397051970 and fixed-width 10 text layout. It uses collision-aware ordinary
walking, avoids nearby range/warp events, starts a real encounter and reaches
Sol's actual command menu. The observed entry is frame 7611, formation 1, after
84 walking frames and 126 battle frames. It never injects a formation, HP, MP,
RNG draw or action into the live scene.

There are 211 learned player spells/F-Abilities. The default White8/Black8/
Summon8 loadout and learned F-Ability passive expose 111 of them in four actual
battle menus: 24 White, 24 Black, 14 Summon and 49 F-Abilities. The other100 need
additional loadouts or Job/Ability screens. A spell being learned, displayed
or enabled is distinct from its complete execution being implemented.

All 211 records receive a separate entry probe on copied leaf arguments, with
RNG rebound to a throwing tripwire. These are deliberately **not live battle
clones**. The 208 unsupported records stop at the family guard with copied
battle/member images, MP and RNG unchanged. The three existing spells enter
their implemented service sequence. The live runtime's fingerprint remains
unchanged by the probes.

Six independent full live replays then use real command, list and target input:

| Spell | Actual result |
| --- | --- |
| Cure 1 | Casting, target effect, native MP payment and action return |
| Libra 2 | Casting, target effect, HP/weakness messages and action return |
| Poisona 3 | Casting, target effect, native MP payment and action return |
| Fire 25 | Explicit native-family boundary, no MP payment |
| Chocobo 49 | Explicit native-family boundary, no MP payment |
| F-Ability 155 | Explicit native-family boundary, no MP payment |

Success requires parent action 10, a native spell child, the expected bank 4
target effect, exactly one MP payment and complete stack return. The fresh lab
is at full HP without Poison: Cure does not prove recovery from an injury here,
and Poisona does not claim a live Poison cure here. Those behaviors retain their
earlier native fixtures and real Diana story tests. Negative representatives
must reach their own executing actor's family boundary with MP unchanged;
an absent/disabled UI choice or an unrelated enemy stop fails the survey.

The tool writes before, active-effect, returned and stopped checkpoints.
Every distinct generated state is independently reconstructed with StoryReplay;
duplicate source states are deduplicated. Expected failed states are verified
as failures, not rewritten as successful actions. JSON distinguishes actual
menus, isolated probes and complete live routes. No rasterization is required
inside the survey loop.

Run `ffseraph_battle_sweep <retail-assets> <archived-reports> <output-directory>`.
The optional `--cases 1, 2, 3, 25, 49, 155` selects representative routes. Its output
directory is separate from real player slots and automatic capture storage.

## Enemy requests and Goblin Punch

The latest actual 0.1.122 automatic capture stopped at frame 12092, Map 1,
generation 15, formation 2, opcode 0x65 at script PC 4167, selected enemy 6. The
packet `65025a0000010a010150` weights Attack 90 and Goblin Punch 336 ten.
The original subtract-then-`<1` boundary gives 91/100 Attack and 9/100 magic,
consuming exactly one native Rand(100); the implementation never rerolls.

An explicit-target enemy request now supports native command types 1 (magic)
and 2 (item). It stores the raw ID and source type, installs action 18 and
preserves the existing attack field. The original request does not consult
member spell knowledge, MP or spell/item data; later owners perform their
checks. Party requests, default targets, non-null status-effect release and
unowned branches remain explicit boundaries. Type 2 request support does not
claim item-borne spell execution or consumption is implemented.

Goblin Punch uses the plain physical-backed HP spell family: HP family 1,
mode 1, formula 8, with no script, status, timed effect, persistent aura,
palette/group tint, Reflect, Runic or drain dependency. A strict data predicate
admits only the owned combination. It uses original weapon setup and physical
damage, native hit/element/target math, signed pending HP, casting 2/use 11/
effect 12, normal target effects and stack return. Enemy mode 2 uses the existing
native weighted party-target owner. The late enemy seal check uses IsMagicUse,
not the party member's learned/castable bitmap. The effect's original wait is
scoped to the new physical family.

The actual captured route now deals 14 HP damage to Sol (71 ->57), plays
bank 4/entry 0 and returns at frame 12148. Three new full desktop-layout checkpoints
replay exactly. Migration first reproduces the old failed partial state, then
rebuilds its independently captured successful prefix without the failed tick.
A changed old fingerprint is rejected. No partially executed old tick is
accepted as a new successful state.

The current data has 33 enemy records satisfying the numeric family predicate.
This is a data-family admission count, not33 separately completed live routes.
No additional player spell is admitted: player physical formulas still depend
on unowned scripts, MP/drain or visuals. Historical Cure/Libra/Poisona images,
including their existing attribution behavior, remain unchanged.

## Original-binary evidence

`enemy_magic_request_arm.txt` contains 249 original ARM invocations: 111 complete
normalized battle request images, 96 IsMagicUse cases and 42 weighted-opcode
profiles. The request contract test also checks23 retained unsupported cases.
`physical_magic_arm.txt` contains 312 original invocations: 128 formula 8 damage,
64 pending HP, 40 casting, 48 use and 32 effect phases. Both compare native RNG
consumption; physical action profiles also compare complete normalized battle
images and ordered animation/effect services. There are zero NULL-call hits.

The shared object, decompile, helper, exporters and fixtures are SHA-256 pinned
in the new reports and artifact manifest. Both fixtures regenerate exactly.
No existing oracle fixture is regenerated or edited. Object/pointer identities
are normalized; prescribed RNG words and recorded platform animation/effect
services are explicit seams. Whole GPU/widget behavior is not claimed.

Committed FFOracle HEAD3b798b8 and FFSmith02eb9f4 remain clean and untouched.
Immutable action.py, magic.py and script_attack.py blobs are unchanged from
gameplay35d1207. The battle-script documentation adds only Mobile-specific
preservation details; Android remains the authority. No newer code update is
adopted. Existing gameplay0.13.0, presentation0.19.0 and menu pins remain in use.

## Next subsystem batches

1. Plain White/Black HP spells together with the original target palette mode 2
   and global tint ownership. Fire is the representative regression route.
2. Status and timed-effect spells, including their removal/display ownership.
3. MP changes, drain and special damage formulas.
4. Summon/action scripts and F-Abilities, followed by broader loadout coverage.

Original mode 2 target palette needs CreatePaletteFade and SetPaletteEvent with
the actual target's red/alpha/timing state. The existing mode 1 fade is a different
owner and cannot stand in for it. Script-bound summons and F-Abilities should
remain guarded until their complete dependency families have native evidence.
Job/Ability screens remain a separate milestone. The frozen Slot 4 lab and
normal Slot 3 are ready for their respective follow-up work.
