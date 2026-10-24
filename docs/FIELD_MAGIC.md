# Field Magic, 0.1.120

Frozen milestone contract. Earlier menu, Items and story artifacts remain intact.

Open the field party menu with Esc, choose Magic/Skills and a member. Up/Down
selects that member's commands; Enter opens the adjacent spell list. Arrows move
through its original two or three columns. Q/E changes the caster from the command
or spell list, skips empty party positions and rebuilds the member's actual lists.
Esc/Backspace backs out through targets, spells, commands and the main menu.

Names, descriptions, MP costs, current MP and party HP/MP come from the retail
data and persistent owners. Unavailable spells remain visible and dimmed.
Casting requires a known/castable spell, field-use permission, enough MP and a
caster without KO, stone or silence. A toad can only cast the original allowed
Toad toggle. Teleport's field/provider test remains distinct from ordinary
availability, and its event execution is not enabled by this milestone.

Enter on a supported spell opens occupied-party targets. Up/Down selects one;
Left/Right switches one/all when the spell permits it. Successful HP/MP recovery,
status set/cure/toggles, revival and full restoration use the original field
UseMagic math and the shared persistent effect engine. Success charges the spell's
base byte MP cost once. Cancel and no-effect leave MP intact. Native variance may
still consume RNG on a full target; this is preserved. A successful cast rebuilds
availability and allows another cast, or returns to the spell list if MP is too low.

Field actors, event scheduling, inventory, wallets and map generation stay paused
or unchanged while browsing/casting. Spell effects update the actual members.
The field resumes through the existing original menu-close lifecycle. Integer-only
scaling, audio controls and player save slots retain their existing behavior.

## Derived ownership and compatibility

Commands derive from innate/equipped abilities, visible learned abilities, known
spell categories and side masks. Native QuickSort tie behavior and per-command
enable bytes are retained. Visible spell lists reuse the existing category-list
builder, including unknown placeholders, linked knowledge and column padding.
The final castable-spell refresh is connected specifically for new Magic menus.
Historical equipment, Status and Items refresh semantics remain unchanged.

New desktop menu openings record journal kind6, `fieldMenuMagic`. Kinds4/5 retain
their old capabilities. Separate capability and pending markers, plus the command/
spell lists, selection flags, columns and cursor, enter the complete fingerprint.
No native MenuClass field is borrowed for desktop metadata. Compatible97-119 saves
still validate; close/reopen a restored older menu to enable Magic. The Q/E masks
0x80/0x200 are accepted only in an active Magic command/spell list by the runtime.

## Preserved boundaries and presentation seams

Event-driven spells, Teleport/other special field services and their menu-close
handoffs stay unavailable with a notice, without spending MP or changing story
flags. This does not implement the Equipment, Ability, Job or Formation screens.
Android touch widgets, scroll geometry, resource handles, font and opaque frames
remain desktop presentation seams. Native command order, visible spell cells,
availability and numeric effects are claimed; full GameClass scratch/whole
MenuFunc images or GPU pixel parity are not claimed.

The shared native routine would dereference a missing caster for nonfixed healing
formulas. The PC keeps an explicit guard. Missing-caster native profiles use the
defined fixed-formula path instead of treating a NULL access as successful work.

## Verification

The original ARM fixture executes512 command discoveries,512 MakeList_Mgc calls
and512 UseMagic calls:1536 top-level invocations with zero NULL accesses in the
validated profiles. It checks native unstable command ordering/enables, visible
IDs/icons/columns/selectable flags, complete eight-member cast images, ordered
services, RNG consumption and MP costs. Profiles cover party aliases/holes,
personal/shared knowledge, hidden/unequipped abilities, sides, placeholders,
status restrictions, MP limits, Teleport answers and single/all effects.

IsMagicLearn's resolved bitmap, IsTeleportEnabled, exact memset, equipment refresh,
model allocation/clock, sound requests and GetRand are explicit isolated seams.
Production connects the existing knowledge resolver, equipment/stat refresh,
models, audio reservations and actual shared RNG. No PC-computed numeric expected
outputs are substituted for the original ARM results.

The genuine116 walking-Poison checkpoint contains Diana at23 HP/25 MP with Poison.
Her real learned Poisona (ID3, cost3) cures Poison; Cure (ID1, cost4) restores her to
38 HP/18 MP. A full-target repeat spends no MP. Command/list/target, post-Poisona,
post-Cure, returned-field and walking checkpoints all replay without injected
party, inventory, status or RNG state. Normal walking resumes at9245/Map1/gen13.
The complete historical119 active-Items fingerprint also validates.

A separate prepared copy of the retail party verifies whole-party Cure, one MP
charge, final-MP depletion, automatic return to the disabled list and refusal to
cast again. These prepared members and random words never enter the live journal.
See `reports/field-magic-fixtures.json` for exact source, binary, harness, asset,
fixture and evidence hashes, and the full validation inventory.
