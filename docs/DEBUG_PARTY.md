# Sol and Nacht debug lab, 0.1.122

Slot 4 is a separate debug save. Slots 1–3 remain ordinary story saves and cannot
be overwritten by a debug session. An ordinary session cannot overwrite Slot 4.
Loading an ordinary save replaces the debug runtime and removes its grants.

The prepared party contains Sol (member 0) and Nacht (member 4), both level 30.
Each has full HP/MP, mastered compatible jobs and every nonzero original ability
record learned. The native six-cell Freelancer loadout is White Magic Lv8,
Black Magic Lv8 and Summon Lv8: IDs26/-1/36/-1/46/-1. Learned abilities are not
all simultaneously equipped. Debug, guest and helper ability records remain
merely learned and are not forced into the active loadout.

Each character has thirteen compatible jobs: shared jobs1–8, then Light
9/11/13/15/17 for Sol and Dark10/12/14/16/18 for Nacht. Availability follows the
original job side byte. The profile selects playable records with availability
flag2, distinct from AP-progression flag1. Freelancer has flags2, base four cells,
and its original mastery20 exception supplies two more. Debugger, unknown and
guest jobs are excluded. Current job is Freelancer; the ordinary Jobs/Abilities
screens still require their own functional implementation.

The profile learns211 actual player spells:162 named spells in categories1–15
within the original personal-bit domain, plus49 positive Fusion recipe outputs.
It excludes sentinel/blank rows, enemy spells, item-trigger helpers and records
above255. Native command levels and casting restrictions still apply. The default
loadout enables White, Black and Summon; other learned skills are not falsely
made usable without their original command/slot requirements.

There are496 stocked item records: type0 ordinary items at99 and equipment/other
inventory types at90, leaving space for equipment returns. Three original named
records are inspection-only: Formation book417, World Map418 and key record419.
Native AddItem rejects type25 key records. Owning ordinary World Map418 also
enables an unfinished AddScriptButton request; the user chose to keep that item
catalog-only until the button is implemented. No script packet is skipped or
acknowledged as supported. All499 named records are represented in the catalog.
Original internal diagnostic items are included as data, not silently executed.

Grants use named boot records, not only English labels:31 named item records have
no English system-message name. Debug menus identify missing translations as
Item #ID or Spell #ID. Ordinary menu labels remain unchanged. The catalog lists
field-use restrictions and separates the three service-dependent records.

The debug save is derived from a verified copy of actual Slot 3, which is an older
Map1/generation13 route. Its desktop text-layout fingerprint is
3088041598417776957. The committed Castle Lux generation14 story checkpoint remains preserved.
During this work actual Slot3 advanced to frame11664/Map1/generation15; that
newer ordinary file is preserved and a copied snapshot replays successfully.
No story progression save is replaced by this lab.

Preparation is an explicit, versioned desktop journal action (kind8), not native
campaign progress. It requires a fresh idle controllable field, changes only the
two persistent members, active party and active inventory, and records a debug
marker in the state fingerprint. Personal ability/spell bits avoid shared-bank
pollution. Story flags, map, NPC registry, event roots and wallets are preserved.
The normal runtime has no debug marker or altered fingerprint branch.

The complete input journal reconstructs the verified source prefix, preparation
and later actions; it has no external dependency on Slot 3 after creation.
Creation verifies the new checkpoint before writing and refuses to replace an
existing output. The GUI tool accepts --debug-source and --create-debug-save.
This is explicit preparation, never an automatic grant during an ordinary load.

Tests scan every stocked record, all compatible member/jobs,299 actual command
lists and390 equipment lists. These checks establish parsing, unlock ownership
and list construction. They do not establish that every spell/action execution
handler exists. Existing unsupported boundaries and automatic capture remain
available when further testing reaches unfinished behavior.
