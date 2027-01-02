# Game modules: the branch `modules`

Started 29 December 2026. This branch adds a second core to FFSeraph for games
with other rules than Final Fantasy Dimensions. It stays a branch until a first
chapter plays; `main`, its releases and its console work are not touched from
here. README and CHANGELOG are changed when the branch is merged, not before,
and no version is raised on the branch.

Plan, audit, format and the handoff of the whole program are in FFSentinel:
`docs/modules/HANDOFF.md`, `README.md` and `format.md` there. **This page is
the binding wording of the framework's rules for code.** Where a rule says
"owner", the owner of the project decided it on 29 December 2026.

### Prism Hall training rules (2026-12-31)

The optional `prism-training` provider runs alongside `ff7-materia`.
It uses the VII scale throughout. This original combination uses the
shared jobs, learning, spell stock and junction interfaces. It has no
Guardian Force dependency. Keep the existing VIII and IX providers for
games that need their own rules. The table contract is in FFSentinel
`docs/modules/format.md` under **Prism training**.

Choose a job for its stat bonus. Rank costs and the final mastery skill
come from `prism_jobs`. Changing jobs preserves gear and socketed stones.
Spend up to three Focus on passive skills in Abilities. Worn items teach
the skills listed in `prism_skills`. The VII battle provider awards AP
to the surviving members' skills and jobs when those doors are present.
Junction uses `prism_spells` directly. All four systems use the normal
save chunks. A field fight can opt in to rematches with `asked=1` and
`repeat=1`. Its first win still counts for story requirements.

Build the optional target `seraph_neutral_prism_tests` and pass the
local Prism Hall folder as its sole argument. It checks both drills,
AP, equipment changes, mastery, junction values, the Focus limit,
repeat and one-time fights and an in-memory save round trip. It
expects the initial training layout and rewards. The module stays
outside the repository.

Sunstone Court presets may leave any of the three training tables empty
to omit that system. With no skills, set job mastery to null. The normal
populated tables still work. Pass `--preset FOLDER` to the same test to
check a configured courtyard module, its menus, both side rooms, optional
import portals, the mixed rules save round trip and trainer setups.
The desktop player accepts `--module FOLDER --look NAME` to start with a
specific available menu appearance. Config still changes it during play.

### Original inventory in Slatewatch

The `prism-use` resources provider reads field remedies from each item
or spell. Empty `field` means battle only. The other values are `hp`,
`mp`, `both` and `revive`, with a positive `amount`. A cast spends MP
once and only if a target benefits. Only revival affects fallen allies.
With a shop provider, an NPC may open a store directly by specifying
`people.opens_shop` (shop row, -1 for no shop). This is separate from
edition-specific shop data.

Run `seraph_neutral_prism_tests --slate FOLDER` on the original local
Slatewatch preset for the merchant, field items, spell, pact, side
rooms, six victories, AP, equipment retention and save round trip.
The inventory and battle content are authored independently. The combat
formulas and timing still use the VII scale. Other modules are unchanged.

## The rules of the framework

### 1. Final Fantasy Dimensions stays sealed (owner)

Its battle, numbers, party pages and story saves are proven against the
original routine by routine and are not edited on this branch.

| Layer | Files | On this branch |
| --- | --- | --- |
| Platform | window, input, sound, pictures, text, menu canvas and looks, save container, launcher, ports | shared; changed only by adding a door that both cores can use. What exists keeps its behaviour for Dimensions bit for bit. Such a commit says "platform door" and passes the gate |
| Shared field | maps in memory, actors, walking, camera, messages, the motor, the view, the event machine up to `FieldSceneServices` | shared as it is; it holds only the field's own state |
| FFD core | `battle_*`, `player_stats`, `passives`, `equipment`, `ability_slots`, `magic_knowledge`, the party side of `field_*` (menu, job, items, equipment, formation, ability, magic, party ops, shop), `story_save`, `field_story` | **not edited** |
| Neutral core | `src/neutral/` | new |

Includes run one way: the neutral core may include the platform and the shared
field; it never includes a header of the FFD core, and nothing outside
`src/neutral/` includes it except the one place in the game shell that chooses
the core. The test `module_layers` reads the includes and fails otherwise.

The card of a game (`ffseraph-game.txt`) decides: `ruleset=ffd`, or no card,
runs the FFD core exactly as on `main`; any other ruleset runs the neutral
core. The neutral core is built only with `SERAPH_MODULES=ON`. With it off no
line of it is compiled and the programs are what they were.

### 2. A module has its own folder and its own names (owner)

Everything made for a module lies in `modules/ID/` beside the programs, under
names that fit its game: places as the game names its fields, people and
monsters by name.

    modules/ff7/
      module.json  ffseraph-game.txt  tables.ffmd
      maps/ tilesets/ figures/ monsters/ backdrops/ faces/ icons/ effects/
      music/ sounds/ scenes/ texts/ tables/

- **Nothing of a module is stored under the name of a file of Dimensions, and
  no file of Dimensions is replaced or stands in for a module's content.** The
  first map test did that (a figure in the file of Dimensions' first character);
  that way is closed.
- The neutral core **never builds a file name from a number** in Dimensions'
  way (`fldchr13_0.png`). A table, a map or a scene names a picture, a place
  or a song; the name is the file: `figures/cloud.png`, `maps/md1stin.map`.
  The shared field still works with numbers in memory; the neutral runtime
  hands them out when a map or a scene is loaded, and they mean nothing
  outside that moment.
- A file that is missing is said by name at the start of the game or of the
  map, never drawn as another file.

### 3. The look and the sounds of the menus (owner)

A look gives the frames and colours of the windows and the layouts of the
menus. FFSeraph's three looks draw their frames themselves; a module's look
brings its frame as a picture (below). The hand, the marks and the numbers
are "the game's own" in every look.

- **One list of looks, everywhere** (owner, 29 December): Dimensions' look,
  FFSeraph's default styles (Classic Advance, Pixel Remaster style), **and the
  style of every game module that is imported**. The same list is offered in
  every game, **in Final Fantasy Dimensions too**. A module's look is listed
  while the module is imported, and a new game of a module begins with its
  own (for Final Fantasy VII the provider `ff7-look` of the slot `look`).
- **A module's look is data there, drawn here** (built 29 December; this
  replaces "the frame is drawn by FFSeraph in that game's style", so that
  nothing of a game's style is drawn from memory or lies in this
  repository): the module's table `look` gives the four colours a window is
  filled from, the frame as a small picture (a corner, one line of each
  edge, a corner: the corners are drawn as they are, the lines along the
  edges), the hand that points at the chosen line, and the inks of the
  words with their shadow. In the module's own games the hand, marks,
  numbers and small pictures are the module's, in its `icons/`, built from
  the owner's disc on his machine. In Dimensions, with a module's look
  chosen, the hand and the marks stay Dimensions'. The words are in
  FFSeraph's fonts; a game's own letters are not a look.
- **The menu's sounds are the donor game's** where they can be taken from it
  (owner, 29 December): they lie in the module's `sounds/`.
- **A module that brings its own interface pictures and sounds starts without
  Dimensions imported** (owner, 29 December). Where a module has none of its
  own, the neutral core draws Dimensions' as the fallback, and only then must
  Dimensions be imported (`base=ffd` on the card). **One file of the neutral
  core opens files of the base game** (`src/neutral/look_ffseraph.cpp`), and
  the list of those files is written in it. Nothing else is ever taken from
  Dimensions.
- What this asks of the platform, not of the FFD core (the looks live in
  `ui_look.h` and the game shell): the list of looks becomes open; a module's
  look says its frame, its colours and which of the three families of layouts
  it follows; a card may say that it needs no base game. Dimensions with its
  three looks must stay the same pixel for pixel (the gate), and a new look's
  menus are shown to the owner in pictures before they reach `main`, as every
  look was.

### 4. A module is data; a provider is code here

A module names providers and brings tables. It carries no program code. A
provider is a part of the neutral core that fills one slot of a ruleset:

| Slot | Providers for Final Fantasy VII |
| --- | --- |
| `turns` | `ff7-atb` |
| `growth` | `ff7-levels` |
| `abilities` | `ff7-materia` |
| `resources` | `mp`, `items` |
| `equipment` | `ff7-equipment` |
| `battle` | `ff7-battle` |
| `limits` | `ff7-limits` |
| `monsters` | `ff7-ai` |
| `encounters` | `ff7-encounters` |
| `menus` | `items`, `magic`, `materia`, `equipment`, `status`, `order`, `limit`, `config`, `save`, `cheats` |
| `look` | `ff7-look` (its own style; FFSeraph's three looks stay in the list) |

A game's own rule is named `GAME-SYSTEM`; what no game owns has a plain word.

Final Fantasy Dimensions is a module too (owner, 29 December; the section
"Final Fantasy Dimensions as a module" below): `ffd-atb`, `ffd-levels`,
`ffd-jobs`, `ffd-abilities`, `ffd-magic`, `mp`, `items`, `ffd-use`, `ffd-parties`, `ffd-equipment`,
`ffd-battle`, `ffd-ai`, the pages `items`, `magic`, `equipment`, `abilities`,
`jobs`, `order`, `status`, `config`, `save`, `cheats`, the look `ffseraph`.

### 5. Every system is built in its mixable form from the start (owner)

Systems of different games are to be mixed later (Materia with another game's
jobs, Junction with another party size). So from the first provider on:

- **One provider, one folder** (`src/neutral/providers/NAME/`), one entry in
  the list of providers. It includes the neutral core's own headers
  (`src/neutral/core/`) and nothing of another provider.
- **Doors, not reaches.** What a provider needs from the rest of a ruleset it
  needs as a door by name; any provider may offer that door. `ff7-materia`
  needs `sockets` and `mp`; `ff7-equipment` offers `sockets` today, another
  game's equipment may tomorrow. The doors: `time`, `levels`, `sockets`,
  `equipment`, `mp`, `items`, `stocks`, `spells`, `commands`, `materia`,
  `junction`, `gf`, `actions`, `limit`, `jobs`, `abilities`, `cells`, `shops`,
  `refining`, `remodel`, `encounters`, `parties`. Each is an interface of the core; each
  provider's `offers` and `needs` stand in the list of providers and must
  equal FFSentinel's `data/module_providers.json`. A ruleset in which a need is
  not offered is refused at the start with a sentence that names both.
- **Nothing of a game outside its provider.** No number of party places, no
  layout of a character, no constant of a game in the core or in another provider.
  The party is data (how many fight, reserves, rows, a second party).
- **`Game::party`, `bag` and `gil` are always those in use.** Where a story
  leads several parties the others wait in `Game::parties` and `Game::packs`
  (`core/parties.h`; door `parties`), so whoever asks for the party or the bag
  need not know of them. With that door the party has places in reserve behind
  those who fight: **`Rules::fighting` says how many fight, and a battle takes
  only those**; the menu takes all. What everybody knows who carries a bag is
  `Game::together`, copied into `Character::together` by `tell`.
- **The core owns what all share:** the party; a character's values in stages
  (base, growth, job, equipment, sockets or junction, status, battle) to which
  providers add stages; abilities, each with the source that gave it; one
  question for every resource ("can it pay", "pay"); the places a character wears
  equipment; the events of a battle (action, damage, fall, end) that growth, AP
  and limit gauges listen to; the pages of the menu; the chunks of a save.
- **Tables by name.** A provider asks the module for a table and a column by
  name once and then reads plain numbers. A missing table or column is refused
  at the start by name.
- **One scale.** A provider keeps its game's formulas and ranges and says whose
  they are (`ff7`, `ff8`, or none). It never converts to another game's range
  itself. Until the shared middle scale exists (M10) a ruleset holds one scale.
- **Its own save chunk** with a version. A provider never reads another's.
- **A menu page draws on the page canvas** (`page_frame.h` on `page_view.h` and
  `page_style.h`; built for every module in `src/neutral/pages.*`) with FFSeraph's measures
  (`scene_pages.h`, `ui_look.h`). It does not draw windows, cursor or letters
  itself; the look does. So a game's own look can come later without a change
  to any page, and small screens, portrait and touch keep working.
- **Proven like everything here.** Each rule of a provider is compared with
  vectors cut from FFSentinel's reference rules, which are compared with the
  game's own program. Vectors in this repository use made-up tables; the run
  with a real module happens on the owner's machine. A battle has no reference
  rule in between: the game's own program fights battles on FFSentinel's bench,
  with made-up numbers or its own, writes down every state after every deed, and
  the provider must stand the same in each (`tests/neutral_battle_trace.cpp`).

Names in tables, doors and pages follow the owner's ruling of 29 December:
items, characters, chests (not things, members, boxes).

**A battle.** A game brings its battles by the door `actions`; the screen, the
bag, the party and the cheats are the core's. What a provider does:

1. `ActionsDoor::begin` gets the game, what each of the party is worth (reckoned
   by the ruleset, so whatever equipment, Materia or jobs a mix has is in it),
   the number of the battle, a chance and the speed, and gives a `Battle`.
2. `tick` lets one step of the clock go by (60 in a second); a game with rounds
   does nothing there and puts everybody into `ready` at the start of a round.
   `act` carries out one order that waits. `take` hands over what happened, in
   the order in which it is shown.
3. The menu asks and never reckons: `abilities` and `besides` (the commands),
   `can`, `choices`, `twice`, `sum`, `wheels`, `aims`, `order`. A command a
   game has alone needs nothing new here: it opens a list, a second list, a sum
   or wheels, or it is aimed at once.
4. `settle` writes back into the game, once: HP, MP, the bag, what was won.
   Growth goes through the doors `levels`, `materia`, `limit`.
5. Gauges, monsters' own acts and throws stand in providers of their own where
   another game could use them (`time`, `minds`); the names of statuses are the
   ruleset's.

6. Pictures are data: the tables `monster_pictures` and `backdrops` (FFSentinel
   `docs/modules/format.md`); a module without them is fought against plain
   shapes with names on a plain floor.

The screen (`battle_screen.*`, `battle_page.*`) is one for every game: whoever
offers the door `actions` has it, in every look and size, without a line of
its own.

What outlives a battle and no other door has (bytes a script keeps, how often
the party ran) stands in `Game` and is saved with it (chunk `BTLS`).

### 6. Saves

The `GAME` chunk names the module's id, its `saves` number and its ruleset. A
save of a module never loads as Dimensions, nor the other way. Dimensions'
saves stay byte for byte what they are.

A module's saved game is a file of its own kind (`*.ffmsave`, letters `FFMS`;
`src/neutral/save.h` has the layout), so nothing of Dimensions' container had
to change. It lies in `library/ID/saves/`, where the shell's custom games keep
theirs, thirty places a module.

- **By name.** Values and places of equipment stand in the file under their
  names. A module or an FFSeraph that has one more, or another order, goes on
  with an older save: what the file does not say begins as in a new game.
  What lies in the bag stands by its table and row, because the bag's numbers
  move when a table before it grows. Rows themselves are numbers: a builder
  puts new ones at the end, or raises `saves`.
- **Whatever the core holds is saved.** `sameGame` in `save.cpp` names every
  member of `Character`, `Game` and what is in them; a new one does not
  compile until it is compared there. **For whoever adds one:** compare it,
  and add an `Extra`, a chunk of its own with a version, written only where
  there is any of it: saves of every other module stay as they are. There are
  fourteen: stones (`STON`), jobs with abilities in cells (`JOBS`), spells held by number with what is
  set (`HELD`), guardians (`GRDN`), limit breaks (`LIMT`), what
  is learned from what is worn (`LRND`), cards, what the player knows how to
  make and the shops visited (`MADE`), the chests that are opened, by the mark
  the game itself knows them by (`CHST`), what battles leave behind and who
  stands in the back row (`BTLS`), the way (`ROAD`), the parties and bags
  that wait with what is known together (`PRTS`), the story (`STRY`), what one rides
  and where it waits (`RIDE`), the gauge of Trance where a game has no limit
  breaks (`TRNC`). Give `played()` in the test something to
  put there. A member that changes how old saves are read raises the version
  of its chunk, not of the file. `tests/fixtures/saves/` holds files of made-up
  games as this version wrote them; the test reads them for good. When a new
  chunk has come, `seraph_neutral_save_tests FIXTURES --freeze FOLDER` writes
  the one for its example; the files that are there are not written again.
  A second version of a chunk gets a file beside the first
  (`module_example_jobs-2.ffmsave`: `JOBS` 2, with abilities in cells), and so
  does a chunk that comes to an example later (`module_example_ff8-2.ffmsave`:
  `MADE`; `module_example-2.ffmsave`: `BTLS`; `module_example_jobs-3.ffmsave`:
  `PRTS`; `module_example_ff9-2.ffmsave`: `TRNC`).
- **Nothing is half taken.** Any damage, a newer kind of file, another
  module's, Dimensions', a thing the tables do not have: each is refused with
  a sentence, and the game that is played stays as it was. Every file is read
  back before it replaces one; the one before it is kept as `.bak` and stands
  in for a damaged or missing file (`file_replace.h`, shared with Dimensions).
- **Where the party stands** is the traveller's to say and to take up again
  (`Traveller::whereabouts`, `goOn`): the map by its name, the square, the way
  one looks, and the squares one can come back to. A map that is gone costs no
  game: where the module no longer has it, one stands where the module begins;
  on a square that is a wall by now, on the free one nearest to it.
- **Saving works everywhere for now**, because the maps have no save points
  yet. Whether a module keeps to its game's save points is the owner's to say
  once they are there.
- **Config** is kept for all modules in `library/module-settings.txt`, by name
  as well; a look of a module's own is chosen for that module alone.

### 7. What FFSeraph reads

The card as text, tables as one packed file (`FFMD`), maps and scenes as
packed files of the module's own, pictures as PNG, sounds as plain WAV or Ogg. **No JSON is
read for a module.** Every reader must find that each byte of a file belongs
to exactly one part, or refuse the file.

### 8. Local only, and clean

Built modules, their pictures, words and sounds, and captures that show them
stay on the owner's machine. This repository holds code, made-up test tables
and names. Desktop and Android come first; a console gets the neutral core
when its size has been measured there.

### 9. Test programs for Windows (owner)

The owner tests on Windows; this branch is built for him from Linux:

    cmake -S . -B BUILD -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-w64-x86_64.cmake \
          -DCMAKE_BUILD_TYPE=Release -DSERAPH_SDL_FRONTEND=ON -DSERAPH_ORACLE_TESTS=OFF \
          -DSERAPH_PLAYER_UPDATE=OFF -DSERAPH_MODULES=ON -DSDL2_DIR=SDL/lib/cmake/SDL2 -DSDL2_ttf_DIR=TTF/lib/cmake/SDL2_ttf
    cmake --build BUILD --target ffseraph_desktop

with `g++-mingw-w64-x86-64` (the posix thread model) and the MinGW packages of
SDL 2.30.11 and SDL_ttf 2.24.0. The program needs only `SDL2.dll`,
`SDL2_ttf.dll` and Windows' own libraries. A test program is built without the
updater, is never put into a release folder, and says which commit it is.
The route is proven: a program built this way at `d75540c` (GCC 13, the
unchanged game) started and played on the owner's Windows machine on 29
December 2026. The local folder `FFSeraph-modules-test/` is the place for
test programs and the modules they play. Releases stay with Visual Studio.

## The gate

Before the first change a record of the unchanged game was taken; every later
state of the branch is compared with it on the same machine.

    python tools/compat_record.py record --build BUILD --data GAME_DATA --out now.json
    python tools/compat_record.py compare docs/modules/baseline-linux-x86_64.json now.json

A record holds every test by name with its result, the pixel fingerprints and
times of the render workloads, a hash of every file the opening smoke run
writes and its time, what each given save answers to the data check, and the
sizes of the programs. No game data is in it. The comparison fails when a test
changed, pixels changed, a save answers differently, or a time grew beyond the
measured spread.

The first record is `docs/modules/baseline-linux-x86_64.json`: `main` at
`f2a561f` (0.3.10), Linux x86-64, GCC 13, Release, with Android game data and
the archived replay checkpoints in `reports/`. 352 tests pass; 24 fail before
any change (replays that cannot reproduce their checkpoint with the data at
hand, and two audio tests without a sound device); 2 are not run. Two records
of the unchanged build compare as the same. On a shared machine with two cores
the times of one build differ by up to 6 % between runs, so this record shows
large slowdowns, not small ones.

Every commit that touches a file outside `src/neutral/`, `docs/` and `tools/`
is compared twice: built with `SERAPH_MODULES=ON` and with it off.

Not covered by the record, and to be measured before a merge: frame work on a
handheld, the size of the console programs, Windows and macOS.

## Where the field ends and FFD begins

Measured on `f2a561f` by counting reads and writes at fixed positions of the
original's memory (a count by pattern, so approximate):

| Part | Files with such positions | Positions |
| --- | --- | --- |
| Battle, numbers, effects | 68 | about 5,400 |
| Field, events, shops, party operations | 28 | about 1,100 |
| Game shell and debug pages | 3 | about 300 |
| Saves | 4 | about 40 |
| Menus and look; platform, audio, pictures | 2 | about 260 |

Inside the field the line is clear. Maps, actors, walking, camera, messages,
the motor and the view hold only the field's own state and never a character's
image. The party side does: `field_menu` (344 positions), `field_story` (240),
`field_job`, `field_items`, `field_equipment`, `field_formation`,
`field_ability`, `field_magic`, `field_party_ops`, `field_shop`.

So the neutral core shares the first group as it is, through the table of
services the event machine already ends at (`FieldSceneServices`), and brings
its own second group: a runtime of its own in the place of `FieldStoryRuntime`,
and its own services for everything that reaches a character, the bags, a shop or
a battle. Three services take a character's image by name (`setMemberLevel`,
`changeMemberJob`, `refreshLearnedAbility`); the neutral runtime leaves them
unset and gives its commands their own.

Doors that are already there (read on `f2a561f`):

| Door | Where | Use |
| --- | --- | --- |
| The card refuses every `base` and `ruleset` but `ffd` | `src/game_card.cpp:45-46` | The switch: other rulesets pass when the neutral core is built in |
| The game shell makes the story runtime in one place | `src/linux_desktop.cpp` (`game(...)`, `std::make_unique<FieldStoryRuntime>`) | The one place that chooses the core |
| Field pictures come through a function given from outside | `FieldResources::Loader` (`src/field_resources.h`) | The neutral runtime gives one that reads the module's folder by name |
| Menus draw four interface pictures and the number picture | `sysimg0_0.png` to `sysimg3_0.png` (`src/field_menu.cpp`, `src/battle_hud.cpp`, `src/field_resources.cpp`) | What rule 3 borrows |

## Final Fantasy Dimensions as a module (owner, 29 December)

Rule 1 stands: the FFD core is sealed and stays the way the game is played.
Beside it the game becomes a module, `modules/ffd/`, whose rules are written
again as providers of the neutral core, so that its systems can be mixed
like any other game's and the parts every module needs are built once.

- **Not a wrapper and not a conversion** (owner): the sealed files are
  neither moved nor edited, and no provider includes one of their headers
  (rule 1, `module_layers`). A provider `ffd-*` is new code that reads the
  module's tables.
- **Proven twice.** A provider is equal to FFOracle's reference model on its
  vectors (FFOracle `tests/fixtures/*_vectors.json`, each cut from the
  original program), and where the sealed core answers the same question,
  equal to it on the owner's data, in a test or tool outside `src/neutral/`
  (the first: `tools/neutral_walls_check.cpp`).
- **Its ruleset is named `dimensions`.** `ruleset=ffd` on a card is and stays
  the sealed core. The module's card says `module=ffd`, `party=5 0 2` (five
  fight, two parties: Light and Dark; since 30 December `party=5 3 3`, below).
- **Everything of it is to be reusable** (owner): jobs with AP and the slots
  of abilities (doors `jobs`, `cells`: any game's job system may offer
  them), the two parties (the core keeps them, door `parties`), battle
  (`ffd-atb`, `ffd-battle`, `ffd-ai`: the nearest base for Final Fantasy V's
  Android module), and what every module needs: the menu's pages, the field's
  people, doors, chests, events and shops, the save.
- **Built beside VII, the shared parts first** (owner): the pages `items`,
  `equipment`, `status`, `order`, `config`, `save`, the party and the save's
  container are built once, laid out as Dimensions' own menus are, and both
  modules use them. Whoever builds one says so in FFSentinel's
  `docs/modules/HANDOFF.md` before beginning.
- **The owner tests the test room first**: a house of Lux (map 501 of group
  0, this repository's own walking fixture), a fight, the pages of jobs and
  abilities, a save.

| Step | Content | Done when | State |
| --- | --- | --- | --- |
| D1 | The module as data: FFOracle `tools/ffd_module.py` builds `modules/ffd/` (fifteen tables, the maps with the game's own walls, the figures); the map's marks for sides | The checker finds nothing wrong; both readers agree on its damaged files; the module's walls answer every step as the game's map does; its first map is walked | done 29 December 2026 |
| D1b | **The pages in Dimensions' layout for every module** (owner, 29 December: "Where are all the menus FFD used to have in FFSeraph? Why are they not in the modules?"): a platform door for the types of a drawn page, the frame the three looks share and the canvas; the neutral core's pages laid out with it, in the look the player chooses | Dimensions draws the same pixels; every page of every module fits every screen in every look | done 29 December 2026 (below) |
| D1c | Every figure's sheet as Dimensions has its own; the menus' picture is the battle pose; maps with all their layers | All modules built again pass the checker and are walked | done 29 December 2026 (below) |
| D2 | `ffd-levels`, `ffd-jobs`: experience and levels, a job's hundredths, job levels by AP, what a level teaches; seen on the test bench | Equal to FFOracle's `job_oracle` vectors and to the sealed core | done 29 December 2026 (below) |
| D3 | With VII's M4c: the party (two parties), the shared pages, the save's container; then `ffd-equipment`, `ffd-abilities`, `ffd-magic`, the pages `jobs` and `abilities` | A party is equipped, given jobs and abilities, saved and loaded | `ffd-abilities` and its page done 29 December 2026, `ffd-equipment`, `ffd-magic`, `ffd-use` `ffd-parties` and their pages 30 December (below), the save by its own lane; done |
| D4 | The field's side: people, doors, chests and the game's own events as scenes of a module (the event machine is shared already); shops | The house of Lux with its people and its door | first part done 30 December 2026 (below): all maps with doors, people and what they say, chests and songs; maps that go round, levels. Open: the events as scenes, shops |
| D5 | `ffd-atb`, `ffd-battle`, `ffd-ai` on the core's battle events | Equal to FFOracle's battle and action vectors; a battle is won and lost | |
| D6 | The test room as a Windows test program | The owner plays it | |

Measured on 29 December 2026 (D1), on the owner's files:

- The whole game as a module (FFOracle `tools/ffd_module.py --maps all`):
  1,192 of its 1,679 maps, 1,069,785 squares, 50,005 of them with only some
  sides open. `seraph_neutral_walls` asked 1,524,860 steps of the field's
  rule with the game's maps and with the module's: none answered differently,
  and all 688,570 walls are walls in both. (462 maps have a layer that wraps;
  they are written since 30 December.)
- `--check-module` reads the module (15 tables, 2,407 rows); the walker shows
  the house of Lux from the module's own sheets with Sol's figure, cut as
  `field_anm.dat` says; a table that leaves no side open and a stool with one
  side shut stop him as in the game.
- The Windows test program of `b85c34a` (the commit of D1) and the module
  are in the owner's test folder with `Walk FFD module.cmd`. It was
  not run by the agent: no Windows program starts in its workspace. The same
  files were read back and walked on Linux.
- **D1b, the door:** `FieldMenuText` and `FieldMenuPresentation` went from
  `field_menu.h` to `page_view.h`, `PartyPageStyle`, `SettingsPage` and what
  belongs to them from `party_pages.h` to `page_style.h`, the canvas (windows
  of the three looks, letters, hand, highlight) from `linux_desktop.cpp` to
  `page_canvas.h`: text unchanged, names unchanged. The four files that
  compile differently were put through the compiler's first pass before and
  after: every line is there in both, but for namespaces that are opened
  again and where one declaration comes from. The gate with the neutral core
  left out: all 343 tests answer as before (91 of them cannot run right with
  the data at hand, before and after), the render fingerprints and the 33
  files of the opening are the same, times within their spread; 2,484
  pictures of Dimensions' own pages (`--device-shots`: the party menu reached
  from a new game, shops, saves, settings and dialogue, in the three looks,
  with keys and with a finger, on twelve screens) are the same to the byte.
  Changes of `main` to the canvas have to be carried over to `page_canvas.h`
  when the branches meet.
- **D1b, the pages:** the test `neutral_menu_pages` draws every page of the
  made-up module in the three families of layouts, for nine screens (320 x 240
  to 540 x 1170), both font widths, buttons, mouse and finger: windows on the
  page and beside each other, text, cursor and pictures inside, no text cut,
  every line where a tap finds it, and drawing changes nothing. With a folder
  of modules as its second argument it does so with each of them.
- What a map of the game says and the format cannot yet: squares that hurt,
  hide or let one wade, a sky in the distance. The builder counts them.
  (Levels, counters and layers that wrap came on 30 December, below.)
- **D1c, the sheets** (owner, 29 December, after playing `683e063`: the
  sheets and walks of the module builders are to be made to the standard of
  FFSeraph and Dimensions; the menus show the battle pose at rest looking
  left; Final Fantasy VI's maps lacked layers): one layout for every sheet,
  the menus' poses by Dimensions' rule, layers on top, light, and squares
  that put a figure before a layer. **A module built before that day is
  refused** where its sheets have another size, with the words to build it
  again; FFSentinel's checker refuses its table by the old columns. Tests: the cells' places, a sheet twice as large drawn the same
  at every step of a walk, the squares that lift a figure, a new fingerprint
  of the whole view. Both readers of the format agree on 44,886 damaged
  tables and 4,202 damaged maps. The twelve planned providers of Final
  Fantasy I and II are in the list, so their modules open.
  The gate after it (only files of the neutral core, its tests and its
  reading tool changed): 343 tests answer as before with the neutral core
  built in, the render fingerprints, their times and the opening's files are
  the same.

Measured on 30 December 2026 (D3, the parties and what each learns together):

- **Equal to the original program:** 356 more of its own answers on made-up
  games (SetPartyMember, PartyMemberAway, SetUsePartyNumber, SetUseItemBagNo,
  MargePartyData with MargeItem and SortItem), 1,401 with those before; 8,095
  cases of the reference on the made-up module, 26,016 on the module's own
  tables, 4,001 of them of parties.
- **Equal to the sealed core on the owner's files** (a private program of both
  libraries): 300 lives by chance with 42,398 steps (another party, another
  bag, line-ups, comings and goings, places changed, things, gil, what is
  learned together, points, other jobs, all bags into one); three parties,
  three bags and 21 characters compared each time: 27,103,614 values, none
  different.
- **58 rules made wrong on purpose:** the tests notice all but four, of which
  three change nothing and one stands behind another check.
- **Whoever stands first in the party walks on the map** (`Traveller::follow`),
  dressed for their job, in every module that has a figure for them.
- **The page `order`** has a second form where a ruleset has the door: pick a
  place, then another, and they change; the same twice, or Left and Right,
  changes the row. Opened by the cheat *Party* it is the page it was.
- **The overview shows those who fight** and goes on to the others while a
  character is chosen; a window that has more above or below says so.
- **A module built before has to be built again** for it: `party=5 3 3`,
  `slot.resources=ffd-parties` and the table `parties`. Its saves are taken.
- **Not here yet:** when any of it happens, which is the story's (D4; two
  cheats until then), and magic shops, whose spells go to the bag.

Measured on 30 December 2026 (D3, magic and what is used outside battle):

- **Equal to the original program:** 122 more of its own answers on made-up
  tables (CreateMemberMenuCommand, QuickSort, MakeList_Mgc,
  MakeListToCommand, IsPotencialMagic, UseMagic, ItemEffect, IsItemSelect),
  1,045 with those before; 6,894 cases of the reference on the made-up module,
  43,515 on the module's own tables.
- **Equal to the sealed core on the owner's files** (the private program of
  D2, which now also casts, both sides with the same dice): 32,351 lists with
  359,155 spells and which of them can be cast, 8,555 spells cast and 8,245
  things used in parties of three, hurt and with statuses by chance;
  6,773,205 values with those before, none different.
- **Spells listed by command** (`Abilities::listsByCommand`): a `SpellList`
  says its command, how many spells stand side by side and whether anything
  that is set gives the command; a place without a spell stays free. The page
  `magic` then asks for the command first (`Menu::onCommands`), as
  Dimensions' own does. Rules that do not set it keep the one list.
- **A spell can be `closed`:** known, and nothing that is set opens it.
  `Rules::stops` says in words why a character cannot cast one now; the page
  is dim where it says anything.
- **The door `uses`** asks two more things, each with an answer of its own:
  what stops this one spell (`hinders`), and whether what a thing does is not
  built (`lacks`), so that nobody is asked on whom. The door `cells` says
  which levels of spells the abilities in use open (`schools`), the door
  `jobs` which spells the player's characters learn at all (`learnable`).
- **The gate:** 355 tests answer as before; seven times, each within its limit
  (at most 2 % apart) on one machine.
- **Not here yet:** the game's events (Teleport, tents, books), the screen of
  the Memory items, a battle's lists (D5).

Measured on 30 December 2026 (D3, equipment):

- **Equal to the original program:** 164 more of its own answers on made-up
  tables (IsEquip, IsPartEquip, IsBothHand, Equip, UnEquip, EquipTakeOffAll,
  IsEquipTakeOffAll, MakeSort, SetEquipStrong, CalcViewAtc,
  SetMemberEquipStatus), 923 with those of D2 and of the cells; 5,392 cases of
  the reference on the made-up module, 33,513 on the module's own tables.
- **Equal to the sealed core on the owner's files** (the private program of
  D2, which now also dresses): 21 characters of a new game, then lives by
  chance with 855 changes of job, 5,695 things put on or taken off, 2,343
  refused, 4,353 times Optimize, 1,492 times Remove all, 2,372 states with
  two weapons, 1,362 with one in both hands, the bag compared each time;
  5,726,544 values, none different.
- **The door `equipment` asks more**, each question with an answer of its own,
  so that no other game's provider had to change: may this be worn as the
  character is now (`mayWearNow`), what fits here (`among`), why is a place
  closed (`closed`), orders for the list (`orders`, `sort`), the strongest and
  nothing (`strongest`, `undress`), abilities worn things bring (`grants`).
  Where putting on one thing takes off another (`changes`), the provider
  changes what is worn and the bag itself, on a copy of the game; the copy is
  kept only if all went well.
- **The door `cells` says what the abilities in use let one wear** (`lets`):
  kinds, one weapon in both hands, a weapon in each.
- **The page `equipment`** gets a bar (Optimize, Remove all, the order) where
  a provider offers it; O sorts. As in the original, a new job goes on to the
  cells and from there to the strongest equipment for it, and so does an
  ability that changes what may be worn.
- **Things a game has and never gives** (column `unused` of a table in the
  bag) are left out by the cheat that fills the bag (`Rules::everything`).
- **The gate:** both programs built and timed on one machine, before and
  after: seven times, each within its limit (at most 4 % apart, mostly
  faster); FFD's tests answer as before.
- **Not here yet:** what worn things do in a battle besides (D5), a story that
  locks a place or frees it (D4).

Measured on 29 December 2026 (D3, abilities in cells):

- **Equal to the original program:** 759 of its own answers with those of D2,
  on made-up tables (SetMemberSlotAbility, AddMemberSlotAbility,
  ReleaseMemberSlotAbility, IsSetMemberSlotAbilityToUpper,
  CreateMemberSelectAbilityList, SortMemberSelectAbilityList,
  MakeList_AbilitySetCheck, SetMemberPassiveAbility), and 21,492 cases of the
  reference on the module's own tables.
- **Equal to the sealed core on the owner's files** (the private program of
  D2, which now sets abilities too): 21 characters of a new game, then 320
  lives by chance with 2,404 changes of job and 3,553 choices in cells, 594
  states with Recollect; 1,735,295 values compared, none different.
- **An ability in use** is chosen in the original's order: Attack, the job's
  own, the cells, what known spells bring; of two with one command the better
  stays. Its marks count once it is taken up, what it adds to a value only
  while it stays. Recollect takes the place of what level and job give: five
  numbers, 10 each in a new game (battles will change them, D5).
- **The page `abilities` has two forms.** Where the rules have the door
  `cells` it is Dimensions' own page: the places with what the job has by
  itself first, what can be set beside or below them, O for the order (job,
  type, cost). Else it is the list of learnt abilities of the door
  `abilities`. Neither names a game; `Menu::onCells` says which it is.
- **A new job empties the cells** (`Rules::change`), and the menu goes on to
  them, as in the original. What a job would make of the values is reckoned
  for both jobs with nothing worn and nothing set.
- **Not here yet:** what abilities say to a battle (D5).

Measured on 30 December 2026 (D4, the first part: the maps):

- **All maps of Dimensions that have tiles** are in the module (FFOracle
  `tools/ffd_module.py --maps all`): 1,655, with 4,408 ways, 7,913 people and
  things, 1,180 chests, 44 songs; FFSentinel `docs/modules/ffd.md`, "The
  maps", says how they come out of the game's events and what is simpler than
  there. From Lux one walks to 85 of them by 199 ways; the story leads to the
  rest.
- **`seraph_neutral_walls` with levels and lifts** (`NAME.map@0,1` names the
  layers of the game its levels are): 1,647 maps, 1,258,891 walls, 3,752,968
  steps, 1,437 lifts, none answered differently from the sealed core.
- **The core learned what those maps need, for every module:** maps one walks
  round, levels, what lies behind, tiles that move, layers with a pace, a
  level for ways, people and chests, and the chunk `LEVL` of a saved game,
  written only when somebody or some square to come back to is not on the
  first level. FFSentinel's made-up module `example-seams` has all of it; the
  test `neutral_seams` walks its route of 6,000 steps, and both readers judge
  19,124 damaged files of two of its maps alike.
- **A module without any of it is as it was:** 27,200 pictures of walks
  through ten modules are the same to the dot before and after.

Measured on 29 December 2026 (D2, levels and jobs):

- **Equal to the original program:** 625 of its own answers on made-up tables
  (AddAp, IsMemberAddApEnable, SetJobStatus, InitMemberAbilitySlot, the
  choice of abilities and commands, IsJobAllMaster, AddExp, LevelUp). They
  are in the test `neutral_ffd_rules`.
- **Equal to the sealed core on the owner's files** (a private program of the
  two libraries): all 21 characters of a new game, then 320 lives by chance
  of eight members and sixty steps each: 3,466 changes of job, 2,968 job
  levels, 9,410 levels; 1,464,412 values compared, none different. That
  comparison found a mistake the reference could not: the builder took the
  highest job level there is (20) for the cap a new game begins with (3).
- **Not yet what the sealed core gives:** abilities and spells the whole
  party has learned together, and jobs the story brings (D4; until then the
  cheat `everything` lets every job be taken).
- **The page `jobs`** is laid out as Dimensions' own: what to do in the bar
  (change a job, raise its cap for JP), the jobs four beside each other with
  the character dressed for each, then what the job would make of the values
  and what its levels teach. It asks the door and names no game; another
  game's jobs get the same page. Two cheats came with it: a level, and a
  level of the job, for the party.
- A job is changed in the core (`Rules::change`): what is worn goes back to
  the bag first, as in the original; HP and MP are kept, never above the new
  most.
- 13,608 pages of the example and the built module and 5,670 of the made-up
  module with jobs fit every screen in every look; the providers' and the
  pages' tests run clean under the address and undefined-behaviour checkers.
  The gate after it (nothing outside the neutral core, its tests and the build
  list changed): all tests answer as before with the neutral core built in,
  the render fingerprints, their times and the opening's files are the same;
  left out, the game program is the same to the byte.
- Drawing all sixteen modules of the owner's test folder showed one page that
  cut its text: Status on 320 x 240 with the wide font, with the long names of
  Final Fantasy IV's values. On a small page whose columns are too narrow for
  the names, all values share the whole page now; `neutral_menu_pages_pixel`
  draws that fixture.

## What is built

`SERAPH_MODULES=ON` builds the library `seraph_neutral` and links it into the
SDL game. So far (M3) it reads and judges a module, and **walks its first map
in a window**: the map and the figure drawn from the module's own sheets,
every step decided by the shared field's own rule. **The first rules of a
game are in** (M4a, M4b): a character's values, levels, what equipment does
and what Materia do for Final Fantasy VII, each equal to the reference rule
case for case. **They are at work in the module's menu** (M4c): Tab in the
module's window opens the pages its card names, with the party, the bag and
the stock of a new game; what is worn comes from the bag, stones from the
stock, and both cheats do what the card switches on. **The pages are
laid out as Dimensions' own menus are** (D1b): Items, Magic, Materia,
Equipment, Status, Order, Config and Cheats, in the look chosen in Config:
FFD, Classic (Advance), Pixel Remaster style, or the module's own (for Final
Fantasy VII the blue windows, the frame and the hand of the owner's disc),
with which such a module begins. Keys, a controller and the mouse work in
them. What is chosen in Config is kept while the program runs; there is no
file for it yet. Android Dimensions modules with the battle tables can play
supported story encounters. The opening tutorial and two later examples are
covered by the checks in HANDOFF.md.

    ffseraph_desktop                          the list of the modules in modules/ beside the program
    ffseraph_desktop --modules FOLDER         the same list of another folder
    ffseraph_desktop --module-pages modules/ff7 OUT [1280x720]
                                              every page of its menu in every look as pictures, without a window
                                              (they show the module's own pictures: they stay on that machine)
    ffseraph_desktop --module modules/ff7     one module; arrow keys, W A S D or a controller; Esc leaves

**Started without arguments, the program lists the modules beside it** (owner,
29 December): Up and Down, a controller or the mouse choose, Enter or a second
click opens, Esc in a module comes back to the list, R reads the folder again.
A module that cannot be opened stands in the list with the reason (no card:
its builder was older than the card, build it again). Final Fantasy Dimensions
is the first entry when its own files lie beside the program, and choosing it
starts the game as always. With no module in `modules/` the program starts as
it always did.

| File | What |
| --- | --- |
| `src/neutral/providers.def` | The slots, the doors and the providers, one line each. Equal to FFSentinel `data/module_providers.json` (its `tools/verify.py` compares). A provider is listed before its code exists; `built` says whether this FFSeraph can run it. None is built yet |
| `src/neutral/core/tables.*` | The reader of a module's packed tables (`FFMD`): tables and columns by name; refuses a file in which a byte belongs to no part or to two |
| `src/neutral/core/ruleset.*` | A ruleset from the card's lines; the check of slots, doors, scale, party and cheats, each refusal a sentence that names what is wrong |
| `src/neutral/core/map.*` | The reader of a module's own map (`FFMP`, `maps/NAME.map`): size, sheets by name, layers of tiles, walls, the start; lands exactly on the declared size. A square's mark is free, blocked, open whatever the sides say, or the sides of it that are open (the marks a map of Final Fantasy Dimensions' kind needs). Layers may lie on top of everything, also as light that is added, and a square may say which part of a figure stands before the layers over the figures (Final Fantasy VI's rule); files without these are read as before. Since 30 December also, all optional: a map one walks **round**, up to four **levels** with walls, fronts and lifts of their own, a colour or picture **behind** the layers, tiles that **move**, layers with a **pace**; `next` is the one place that knows which square lies beside another |
| `src/neutral/field_map.*` | The walls of the module's map as a map of the shared field in memory, and nothing else of it: the walker draws the squares itself, so a map may use any number of sheets. A square's mark is the layer's effect (the field's own table: 1 blocked, 2 open whatever the sides say), the sides it leaves open the pass bits of its chip (sixteen chips, the first of the first list). So `fieldMapPass` (the original's `CheckMovePass`) decides every step, with nothing of the shared field changed. Each level is a layer of its own, and a step over the seam of a map that goes round is asked at its edges. No file of Dimensions is read for it |
| `src/neutral/core/figure.*` | A figure from the module's table `figures` and the one layout of every sheet, Dimensions' own (FFSentinel `docs/modules/format.md`): 256 x 512 dots, cells of 48 every 50 from (1, 1); rows down, up, left (right is left turned over) with the standing pose first, then the battle looking left. Or the same with every measure twice as large, for who does not fit a cell. The table `outfits` says which figure a character has in a job (the menus' pictures); without a row it is the character's own |
| `src/neutral/core/values.h` | The values of a character, by name: a provider brings them, none is built in. A value is reckoned from what it starts from, hundredths added to it and a plain sum on top; the final of another value may be added (attack: strength); it has a least and a most, and a least in the end. Division is toward zero |
| `src/neutral/core/character.h` | A character as the core keeps it: what it has of each value by itself, what items added, HP and MP now, what it wears in each place, the stones in its sockets. Nothing of one game |
| `src/neutral/core/provider.*` | What a provider is: it brings values, adds its part to a `Stage` in turn, may settle what its game does after the numbers, and offers doors as interfaces (`LevelsDoor`, `EquipmentDoor`, `SocketsDoor`, `StonesDoor`, `JobsDoor`, `CellsDoor`), and meets the doors of others it needs. What a character can do is kept as `Abilities` (the menu of commands, lists of spells place for place, reactions, marks, what it does for the party); what the player chose as `Choices`. `reads` hands out a column only if `providers.def` lists it for that provider |
| `src/neutral/rules.*` | The one place that knows every provider: puts those of a ruleset together (growth, then equipment, then the rest), says which have no code yet, and reckons what a character is worth. It also begins a game (`newGame`) and holds what a menu changes: `use` (something of the bag on a place of the party), `cast` (a spell outside battle), `join` (somebody the player did not know, at the level the rules give them), `wear` (the character may wear it, the bag holds it, what was worn goes back first, stones whose socket is gone go to the stock), `put` (a stone between a socket and the stock) and the cheat `everything`. Each answers with a sentence when it refuses, and then nothing has changed. A provider is found by slot and name, because a name is one provider only within its slot |
| `src/neutral/providers/ff7-levels/` | Final Fantasy VII: experience, the level at so much of it, the step of a value to the next level with its throw (BATRES.X, 801B1320 to 801B16D8), and the level of who joins later (NAMEMENU.MNU, 801D14E8). Brings the six values and the most of HP and MP |
| `src/neutral/providers/ff7-equipment/` | Final Fantasy VII: what weapon, armour and accessory do (80020058): they lift the six, say with which elements and statuses a blow comes and which are kept out, give attack and defence their start. Brings attack, defence, magic attack and magic defence; offers the sockets of weapon and armour with their pairs |
| `src/neutral/providers/ff4-pixel-levels/`, `ff4-pixel-equipment/`, `ff4-pixel-magic/` | Final Fantasy IV, Pixel Remaster (its tables are not the cartridge's, so its rules have names of their own): experience by a table of totals, what a level brings (above level 70 one of eight sets by one throw), who may wear what, the nine numbers of battle that follow from it in the program's own single reals, the commands and the spells known from the start and by level. What is worn is a row of the table `items` |
| `src/neutral/providers/ff7-materia/` | Final Fantasy VII: Materia. Every Materia by itself (800197B8), pairs of a support Materia and another through the door `sockets` (80017E68), the menu of commands (8001B944), the numbers as hundredths and plain sums for the core (8001AEE4, 8001786C), Mega All (80019690), the magic menu in the player's order with what each costs (8001C0EC), summons, enemy skills, reactions, and the AP of a battle (8001726C, the door `materia`). Brings the values `experience_more` and `cover`. What reads like a fault is the game's and is kept |
| `src/neutral/core/look.*` | A module's own look of the menus, with nothing of one game in it: the four colours of a window's corners, the frame's picture with the size of its corner and where the filling begins, the hand's picture, the inks and the shadow, and the sounds by what happened in a menu. It may name a pattern (`fill`): a picture laid beside and below itself over the whole window. `readLook` reads the row for whichever provider asks |
| `src/neutral/providers/ff8-levels/`, `ff8-weapons/` | Final Fantasy VIII: experience and level up to 100, the HP and values a level gives by the character's own numbers, what a level brings for good with a Bonus ability set (80021A64, 80021C10, 8002257C); one weapon a character with its strength and hit. Weapons lie in no bag (`EquipmentDoor::fromBag`): the junk shop makes them (`ff8-remodel`); with the cheat `everything` any of the character's own can be put on |
| `src/neutral/providers/ff8-gf/` | Final Fantasy VIII: the guardians: level, HP with their own abilities, what each knows and can learn now (800369CC: a level opens an ability, or another ability does), whom they go with. Offers the door `gf` |
| `src/neutral/providers/ff8-junction/` | Final Fantasy VIII: which places the guardians with a character open, a spell at a place, Auto in its three orders, commands and abilities set, what happens when a guardian goes and comes back (801E5800 on), and what all that makes of the values, of elements and of statuses (80022E08, 800231E0). Offers the door `junction` |
| `src/neutral/providers/ff8-stocks/` | Final Fantasy VIII: thirty-two places of spells held by number, up to a hundred of each; two characters exchange them (801E626C). Offers the door `stocks` |
| `src/neutral/providers/ff8-use/` | Final Fantasy VIII: what items and spells do outside battle, on characters and on guardians, for one or for everybody the player knows; the statuses kept there; numbers raised for good (801E4394, 801E6DD0) |
| `src/neutral/providers/ff8-shops/` | Final Fantasy VIII: its shops (door `shops`; menushop 801E6ACC, 801E6C3C, 801E5E90): goods, prices, how many; what changes with Haggle, Sell-High and Familiar once a guardian knows them, so these questions of the door have the game with them; which shops come when called |
| `src/neutral/providers/ff8-refine/` | Final Fantasy VIII: what the guardians have learned for the whole party (door `refining`; menuabl 801F72C4, menuext 801E5880 to 801E64B4): nineteen abilities make things, spells and cards into others, by the level of the guardian; one calls a shop, one the junk shop, three work unasked. Keeps the cards |
| `src/neutral/providers/ff8-remodel/` | Final Fantasy VIII: the junk shop (door `remodel`; menushop 801E7E98 to 801E81A4) and the magazines (801E8AF0): which weapons are known, what each is made of and costs. The weapon that was worn is gone |
| `src/neutral/providers/ff9-levels/` | Final Fantasy IX: experience and levels; five values of a character's own to which every level won adds a trace of what was worn then; HP and MP of the level by strength and magic; who joins (80032C4C, 801F2560, 800333B0). Asks the door `equipment` what is worn (`lifts`) |
| `src/neutral/providers/ff9-equipment/` | Final Fantasy IX: weapon, head, wrist, body, add-on, all rows of one table; four values lifted, four of defence, elements laid on each other (80032E84, 801F31B0, 800BC0D0). A weapon can be changed, not taken off |
| `src/neutral/providers/ff9-abilities/` | Final Fantasy IX: what is worn teaches, points make it learnt for good; support abilities are set and paid with magic stones, and four of them lift HP and MP; the lists of the commands (801F0CC4, 801EFE2C, 801F26C4, 801F1A04). Offers the door `abilities` |
| `src/neutral/providers/ff9-use/` | Final Fantasy IX: what items and spells do outside battle, throw for throw (800654F8), and the seven statuses that outlast one |
| `src/neutral/providers/ff9-shops/` | Final Fantasy IX: its shops (door `shops`; 0/60: 801F57C8, 801F6F00, 801F8224): goods, prices, how many; synthesis, where a good has a recipe and takes two things out of the bag; which one value a thing is compared by |
| `src/neutral/providers/ff9-atb/` | Final Fantasy IX: the gauges of a battle (door `time`; 800BBF54 on): a round every four pictures, what Haste, Slow and Stop do with them, how long a status lasts and when it bites, the side that was surprised |
| `src/neutral/providers/ff9-battle/` | Final Fantasy IX: its battles (door `actions`): who begins, the menu of commands as the module's table gives it, the queue of orders, every rule of a blow (`blows.cpp`: the ninety and more the disc names by number), what is taught and learnt, what is left behind (`spoils.cpp`). `fight.h` is the whole flow. Evidence: FFSentinel `docs/games/ff9-psx-flow.md` and `ff9-psx-rules.md` |
| `src/neutral/providers/ff9-ai/` | Final Fantasy IX: the scripts of its battles (door `minds`): a machine of its own for the disc's script code, which runs beside the battle, answers, speaks, and ends one |
| `src/neutral/providers/ff9-trance/` | Final Fantasy IX: the gauge of Trance (door `trance`), what a blow adds to it, what it costs, and who has none |
| `src/neutral/providers/ff9-encounters/` | Final Fantasy IX: battles on the way (door `encounters`; 80038D3C): the danger that grows with the way, four battles a field, the same one less often twice |
| `src/neutral/providers/ff9-look/` | Any module: every row of the table `look` as a look to choose from, each with a pattern in its windows; the first is the one a game begins with (`Look::others`) |
| `src/neutral/providers/ff7-look/` | The provider of the slot `look` that reads the one row of the module's table `look` and the table `menu_sounds` (any module's: the code knows no game). `Rules::look()` hands it out; another look of the card, or FFSeraph's own, gives none |
| `src/neutral/core/game.h` | What a game holds while it is played, with nothing of one game in it: every character as they join, the places of the party, the bag place for place, the stock of stones, the player's order of spells, whom the player knows, whether the party stands at a save point, and where the game's throws stand |
| `src/neutral/providers/ffd-levels/` | Final Fantasy Dimensions: experience and levels (AddExp, LevelUp: `rules.h`), and what a level gives: HP, MP and one number for all five values, on top of it seven bytes of a character's own that no job scales (`Stage::fixed`) |
| `src/neutral/providers/ffd-jobs/` | Final Fantasy Dimensions: the job a character has (door `jobs`): its hundredths of what the level gives and one hundredth more for each of its levels, job levels by AP and what each teaches, how far one can be mastered (JP), how many cells it has for abilities, the abilities a job has by itself. The rules are plain functions (`rules.*`); FFOracle's `docs/formats/job_progression.md` holds the evidence |
| `src/neutral/providers/ffd-abilities/` | Final Fantasy Dimensions: abilities set in cells (door `cells`), each over as many as it costs; what can be set and in which order; which abilities are in use, so the commands, what they add to HP, MP and the five values, and Recollect. Plain functions in `rules.*`; evidence in FFOracle's `docs/formats/ability_job.md` and `job_progression.md` |
| `src/neutral/providers/ffd-equipment/` | Final Fantasy Dimensions: two hands, head, body, accessory; what a job (or who has none) and the abilities in use may wear, a weapon for two hands, one in both or one in each; the strongest of the bag, taking all off, three orders of the list; what is worn adds, one thing after the other, and which abilities it brings. Plain functions in `rules.*`; evidence in FFOracle's `docs/formats/equipment.md` |
| `src/neutral/providers/ffd-magic/` | Final Fantasy Dimensions: the commands of magic a character has, in the original's order, the spells of each place for place, and which of them the abilities in use open. Plain functions in `rules.*`; evidence in FFOracle's `docs/formats/field_use.md` |
| `src/neutral/providers/ffd-use/` | Final Fantasy Dimensions: what items and spells do outside battle (door `uses`), one routine for both, who cannot cast, and the statuses carried from one battle to the next. Plain functions in `rules.*`; evidence in FFOracle's `docs/formats/field_use.md` |
| `src/neutral/providers/ffd-parties/` | Final Fantasy Dimensions: three parties of eight places and three bags (door `parties`): who stands where after a line-up or when somebody comes or goes, everybody up again when one was down, all bags into one with their gil and what is known together. Plain functions in `rules.*`; evidence in FFOracle's `docs/formats/events.md` |
| `src/neutral/core/parties.*` | Several parties and bags of one game: which party is led, which bag is carried, and everybody told what is known together. Those that wait lie in `Game::parties` and `Game::packs` |
| `src/neutral/providers/mp/` | Any game: magic points (door `mp`): are there enough, and paying them |
| `src/neutral/providers/ff7-use/` | Final Fantasy VII: what items and spells do outside battle (door `uses`; ITEMMENU.MNU 801D1C08 to 801D2750, MGICMENU.MNU 801D1A08 to 801D2728), and the moods fury and sadness. It knows the items and spells by their numbers, as that game's menu programs do; the module's table says what the menu lets be chosen. What reads like a fault is the game's and is kept |
| `src/neutral/providers/ff7-limits/` | Final Fantasy VII: the limit breaks (door `limit`; BATTLE.X 800AD0FC, BATRES.X 801B17CC, LIMTMENU.MNU 801D042C, ITEMMENU.MNU 801D0D24): the gauge that an enemy's blow fills, the four levels, what is learned by beating enemies, by using a level's first break and from a book |
| `src/neutral/core/battle.h` | A battle as the core knows it, for every game: who stands there, orders, what a command opens (choices, wheels, a sum, a second choice), whom it can be aimed at, what happened, how it ended and what it brings. The doors `time` (gauges), `actions` (a battle by a game's rules) and `minds` (what a monster does of itself, and what its script sees of the scene). It has no window and no constant of a game. The section "A battle" says how to fill it |
| `src/neutral/providers/ff7-atb/` | Final Fantasy VII: the clock of a battle and the gauges (door `time`; BATTLE.X 800AE954, BATINI.X 801B0668, 801B085C) |
| `src/neutral/providers/ff7-ai/` | Final Fantasy VII: the scripts of monsters, battles and characters (door `minds`; the stack machine of BATTLE.X). It knows the language, not what a battle is made of: that it reads through `MindScene` |
| `src/neutral/providers/ff7-battle/` | Final Fantasy VII: its battles (door `actions`). `book` the module's tables; `fight` who stands there, the rows of orders, the clock, statuses that come and go; `deed` what an order becomes; `blow` hits, damage, statuses, stealing, transformations; `scene` what a script sees; `spoils` what a battle brings (BATRES.X); `ask` what a screen asks. What reads like a fault is the game's and is kept |
| `src/neutral/providers/ff7-encounters/` | Final Fantasy VII: the battles that come to whoever walks (door `encounters`; FIELD.BIN 800ABA70): the danger that grows with the way over the map's rareness, the four special battles before the six plain ones, not the same one twice where it can be helped, and what Materia say to all of it. A square is what one runs in eight of the game's pictures, one check |
| `src/neutral/fights.*` | **Fights that wait at a place** (30 December), for every module: the table `fights` (FFSentinel `docs/modules/format.md`, "Battles on the maps"). `Fights` says what waits on a square for this game, `Guards` draws those who are seen and closes their squares until they are beaten |
| `src/neutral/providers/ff7-shops/` | Final Fantasy VII: its shops (door `shops`; SHOPMENU.MNU 801D1CC4): what each sells, how many can be bought beside what the bag holds and the known characters wear, what is paid for a thing and for a Materia. Buying and selling themselves are the core's (`Rules::buy`, `sell`, `sellStone`), so another game brings only its goods and prices |
| `src/neutral/providers/items/` | Any game: the bag (door `items`). The module's table `bag` says which tables' rows lie in it and under which numbers, and how many of one it holds; there is a place for every number; `starting_bag` is a new game's. Putting in goes onto what is there, else into the first empty place, never above the most; taking out is all or nothing |
| `src/neutral/menu.*` | The module's menu as a model without a window: the entries of the card's slot `menus` in its order; a page about one character asks first whose; each page asking the rules through their doors. With their code: `status`, `equipment` (the list is what the bag holds that this character may wear, and beside it what the change would do, reckoned by the rules on a copy), `materia` (a stone between socket and stock; its level by hand only with `cheat=everything`), `items` (the bag; Enter asks for whom and uses, and the list stays open), `magic` (a character's spells; those for battle are dim; O spreads one over the party when something lets it), `order` (the party's places; with `cheat=party` anybody), `config` (what the window offers to choose), `save` (the places for saved games, when the window gives them: an empty one is saved to at once, a full one asks what to do), `cheats` (`everything` also halves the party's HP and MP, to have something to heal, and takes every place for a save point). The others say that they are not built. After a key it says what happened (`event`: moved, chosen, refused, back, used, worn), which is what a look's sounds are named by. It names no game |
| `src/neutral/save.*` | A module's saved games (rule 6): the file, `SaveFolder` with its thirty places, and `Saves`, what the menu's page `save` asks. A window without such a place has no such page |
| `src/neutral/settings.*` | What Config chooses, by name in a text file, for the next run |
| `src/neutral/module.*` | A module from its folder: card, ruleset, tables, and the map a new game begins on with its sheets found in `tilesets/` |
| `src/neutral/walk.*` | The walker: one figure on a module's map. Steps by `fieldMapPass`, the way between two squares by `fieldWalkPosition` (a square in six steps of the game, as measured on Dimensions' walking fixture), the view by `fieldCameraPosition`; tiles and figure drawn from the module's own pictures, the layers over the figures after it, but for the part of the figure that its square puts before them; layers on top last, light added. On a map that goes round the figure walks on over the seam and the picture is drawn across it; a lift changes its level when it arrives. Draws into plain pixels, so it is tested without a window |
| `src/neutral/travel.*` | **The ways between maps** (29 December): `Ways` reads the table `exits` by the columns every game shares (FFSentinel `docs/modules/format.md`, "Ways between maps"), `Traveller` walks a module's maps with a `Walker` for each: which way a step takes, the squares one can come back to (64), the next map read before the picture goes dark, six steps of the game down and six up. A way into a map the module does not have, or whose file is damaged, is told and not taken. It names no game; a module without these columns is walked on one map as before. The window shows what a place is called (`maps.title`) for two and a half seconds, takes Enter or A as the player's question, and, where the card has the cheat `everything`, G (Y on a controller) lets one walk through walls to look at places no way leads to on foot yet |
| `src/neutral/vehicles.*`, `core/fleet.h` | **Vehicles** (30 December, owner: "Yes please."): `Vehicles` reads the tables `vehicles` and `vehicle_squares` by the columns every game shares (FFSentinel `docs/modules/format.md`, "Vehicles"): how one gets in and out, what asking makes of it, its pace, its song, whether battles come, and which tiles it crosses, lands on and dives from. `Fleet` in `Game` has where each waits and which the party sits in; saved by name as the chunk `RIDE`. `Traveller` gets in and out, takes the ways a vehicle has of its own, leaves one before a door and finds it there again. The cheat *Vehicles* calls each to where the party can board it on this map, because no story gives them yet; beside *Tab: menu* the window says what Enter would do. It names no game |
| `src/neutral/people.*` | **People and chests** (30 December): `Residents` reads the tables `people`, `talk` and `chests` by the columns every game shares (FFSentinel `docs/modules/format.md`, "People and chests"), `Crowd` has everybody of the map one is on: who stands in the way, who walks about and where to, who answers when the player asks, what of the chests is drawn. `Traveller` moves them after the party in every step of the game and draws them with it, whoever stands lower in front. What a chest gives goes into the bag, the purse or, a stone (`stone`, a row of the ruleset's stones), into the stock (`openChest`), once, and only when all of it fits. Who or what `heals` (a spring, a bed) makes everybody the player has met whole (`Rules::heal`): HP, MP, what ails them. Who is on another level (`level`) neither stands in the way nor answers; who is on none (-1) is only seen. It names no game; a module without these columns has nobody, as before |
| `src/neutral/speech.*` | What somebody says: a window over the map in the menu's look, font and size, a page at a time; any key goes on. While somebody speaks nobody moves |
| `src/neutral/songs.*` | **Songs on the maps**, the rule (30 December): `Songs` reads the table `songs` and the column `song` of `maps` by the columns every game shares (FFSentinel `docs/modules/format.md`, "Songs on the maps"), `Playing` says which song plays when one comes to a map: the same goes on, another begins, a map that says nothing changes nothing, a number that is no song is silence. Which song a battle lays over the map's (`battles.song`, else `maps.battle_song`; none: the map's goes on) and which one a victory (`maps.won_song`) or the end of the game (`maps.lost_song`) it says too. No sound in it |
| `src/neutral/music.*`, `music_sdl.h` | The songs as sound: files of `music/` (Ogg Vorbis, or WAV of 16 bits) read on a thread of their own, played by FFSeraph's one mixer (`src/audio_mixer.*`) with the loop the table says, the song before fading within a quarter of a second. **For whoever wants a song of its own for a while** (a battle, the few notes of a chest): `Music::over(number)` lays it over the map's, which stands still to the sample; `finished()` says when a song that is played once is over; `back()` lets the map's go on, `back(true)` begins it again. A damaged or missing file is told and silent. `music_sdl.h` is the device. Config gains *Music* and *Sounds* (off, 1 to 10) and, where a game has two recordings of its songs, *Recording*; the cheat *Songs* lists every song that can be heard and plays it |
| `src/neutral/shelf.*` | What lies in `modules/`: every folder that holds a module or was meant to, by its title or with the reason why it cannot be opened; never throws. Folders whose name begins with `_` or `.` are left out |
| `src/neutral/pages.*` | The menu's pages as drawn pages (`FieldMenuPresentation`), laid out from the model with the frame every page of FFSeraph shares: the bar, the description, lists, small and tall screens, a finger's rows. Families of layouts: FFD, Advance, Remaster; a module's own look follows Advance's. A number whose rules are not built is left out, never made up. It names no game and draws no window or letter |
| `src/neutral/battle_screen.*` | A battle as the player steers it, a model without a window: lets the clock run (60 steps a second), asks for an order the way the rules say it is made up (command, what of it, how much, whom, the second of two, wheels), hands it in, shows what happened one thing after the other, and at the end what it brought. While something is shown the clock stands; by the setting *Battle clock* also while a list is open. A battle that is lost leaves the game as it was before it |
| `src/neutral/battle_page.*` | Its page, laid out with `page_frame.h` in the three families of looks, for wide, upright and small screens: the field with the party at the right (its sheets' battle poses) and the others at the left where the rules say they stand, moved apart until each can be seen; the party's window with HP, MP, limit and time; names, menu, lists; hands on whom it is aimed at; numbers over whom they concern. Pictures are drawn dot for dot, on a small field in their own single dots |
| `src/neutral/battle_art.*` | The module's pictures for it: poses out of `figures/`, `monsters/` by the table `monster_pictures`, `backdrops/` by the table `backdrops` |
| `src/neutral/portraits.*` | A character's picture in the menus, by Dimensions' own rule (`party_pages.cpp`): the figure as it waits in battle, looking left; on its knees with an eighth of its HP or less; lying with none. Only who has no figure is shown by a face, where it has at most 64 dots. Always dot for dot; what does not fit is not shown |
| `src/neutral/paint_sdl.*` | Puts a drawn page on the canvas (`page_canvas.h`): FFSeraph's three looks, or the frame, inks and hand of the module's own |
| `src/neutral/look_ffseraph.*` | The one place that opens a file of the base game (rule 3): the pointing hand, for a module without `icons/hand.png` when Dimensions is imported. With neither, a bar marks the line |
| `src/neutral/play.h`, `play_sdl.cpp` | The window (with `paint_sdl.cpp` the files of the neutral core that need SDL, built into the game program only): 30 steps a second, whole-number scale with nearest dots, a larger window shows more of the map. **A plain window of its own for now**: FFSeraph's display options, bindings and touch are not in it. Tab (Start on a controller) opens the menu (`MenuWindow`: the pages, the look, font and size chosen in Config, the hand, the mouse). Enter opens and takes, Backspace or Esc goes back, arrows go through columns and change settings, Q and E change the character; the mouse points and clicks, its right button goes back, its wheel steps. **With a look of the module's own the windows are drawn by it** (`Painter`): filled dot for dot from the four colours, framed by the picture from `icons/`, words in the look's inks over their shadow. **It also plays the look's sounds** (`Sounds`; `sounds/NAME.wav`, turned into the device's form once when the module is opened; the newest takes the place of the one before); without a device or a file it is silent and says so on the error output. The list of modules is still drawn as lines of text in two plain windows |
| `src/neutral/command_line.*` | `--list-providers`, `--check-module FOLDER` (`--module FOLDER` is the window's) |
| `src/game_card.cpp` | Platform door: with `content=module/1` on the card, rules other than `ffd` are taken. Without the line, and in a build without the neutral core, they are refused as before |
| `src/linux_desktop.cpp` | Platform door: the one place that asks the neutral core first (three lines) |
| `tools/check_module_layers.py` | The test of rule 1, 2 and 5 from the includes (`module_layers`, in every build) |
| `tests/neutral_tests.cpp` | `neutral_core_contracts`: the readers, the rules of a ruleset, the card's switch, a module from its folder, walking (the way of a step dot for dot, walls, the layer over the figure, a fingerprint of the whole view), the providers (the values they bring, the doors, sockets and pairs, **every vector of the reference rules**), the command line. Its module is made up. `seraph_neutral_tests --vectors MODULE FILE` meets the vectors of any module, for the owner's built one |
| `tests/neutral_save_tests.cpp` | `neutral_saves`: saved games of every made-up module among the fixtures, damaged and foreign files, the folder with its copies, the page, Config's file. With a folder of modules as a second argument the round trips are made with those as well |
| `tests/fixtures/module_example_vectors.txt` | 3,004 cases: FFSentinel's reference rules run on the made-up tables of the fixture (its `tools/module_vectors.py`; its `tools/verify.py` compares both files with its own) |
| `tests/neutral_ff9_battles.cpp` | `seraph_neutral_ff9_battles MODULE TRACE`, a private run and no test of the gate: a battle that the game's own program fought on FFSentinel's bench (its `tools/ff9_battle_bench.py`) is fought again with the same orders and the same throws, and everything about everybody must be the same after every step |
| `tests/neutral_ff9_blows.cpp`, `tests/fixtures/module_example_ff9_deeds.txt` | `neutral_ff9_deeds`: 196 deeds of FFSentinel's reference rules for a blow on made-up tables; `seraph_neutral_ff9_blows MODULE DEEDS` meets those of any module |
| `tests/neutral_ff9_plays.cpp` | `neutral_ff9_battles`: whole battles of the made-up module played by orders by lot to their end: each comes to an end, the same chance makes the same battle, what was won arrives, what a script says is said, who runs away is counted, and a kind of monster leaves a rare thing once. `… FROM TO [LEVEL]` plays battles of any module |
| `tests/neutral_ff9_tests.cpp`, `tests/fixtures/module_example_ff9*` | `neutral_ff9_rules`: 1,794 cases of FFSentinel's reference rules for Final Fantasy IX on made-up tables (its `tools/ff9_module_vectors.py`), and a game played with them: what is worn, set and paid for adds up. `--vectors MODULE VECTORS` runs any module's |
| `tests/neutral_ffd_tests.cpp`, `tests/fixtures/module_example_jobs*` | `neutral_ffd_rules`: 1,045 answers of the original program itself (`libjniproxy.so` on FFOracle's ARM bench, on made-up tables) asked of the plain functions, 6,894 cases of FFOracle's reference asked through the doors on a made-up module with jobs, abilities, equipment and magic, changing a job, raising its cap, mastering all, setting and taking out abilities, putting on and taking off, the strongest, a full bag, casting and using on one and on everybody, and what is refused. `--vectors MODULE FILE` asks a built module. Files by FFOracle's `tools/ffd_module_vectors.py`; `neutral_menu_pages_jobs` draws every page of that module |
| `tests/neutral_songs_tests.cpp`, `tests/fixtures/module_ways_songs.txt` | `neutral_songs_contracts`: the songs along the same route against FFSentinel's `tools/module_songs.py`; made-up songs whose samples count, so that every seam of a loop, every fade and every song laid over another is heard to the sample; damaged files. With a module of the owner: `--route MODULE ROUTE SONGS`, and `--files MODULE`, which begins every recording it has |
| `tests/neutral_ways_tests.cpp`, `tests/fixtures/module_ways*` | `neutral_ways_contracts`: the traveller against FFSentinel's `tools/module_ways.py` on its made-up module of four maps, 400 steps through 123 ways, the same square of the same map after each; the dark, what is told, damaged maps, walls that stop nobody. `seraph_neutral_ways_tests --route MODULE ROUTE` does it with a module of the owner |
| `tests/neutral_people_tests.cpp`, `tests/fixtures/module_people*` | `neutral_people`: everybody on two made-up maps against FFSentinel's `tools/module_people.py`, 4,000 steps, the same square, look and part of the way after each, and the same answers; chests and the bag, what is seen, what is refused, and 699 windows of speech on nine screens. `seraph_neutral_people_tests --route MODULE ROUTE` does it with a module of the owner |
| `tools/neutral_tables_dump.cpp` | For FFSentinel `tools/module_agree.py`: both readers of packed tables and of packed maps on thousands of damaged files |
| `tools/neutral_walls_check.cpp` | `seraph_neutral_walls ANDROID GROUP MAP FILE ...`, a private run on the owner's files: every step of a map of the module `ffd` asked of the field's rule twice, with the game's own map and chips and with the module's packed map; the answers must be the same |

A module's lines on its card (`ffseraph-game.txt`), beside the card's own:

    content=module/1
    module=ff7              the module's id; the card's id is module-ff7
    party=3 6 1             how many fight, reserves, parties
    slot.turns=ff7-atb      one line a provider, in the order of the menu's pages
    cheat=everything
    start.party=0 1
    start.map=md1stin       the map a new game begins on: maps/md1stin.map

Measured on 29 December 2026 against the record (Linux, GCC 13), at the end
of M3:

- **Neutral core left out:** the same as the record in every part
  (tests, pixels, answers of the saves, times inside the spread), with the
  new test `module_layers` passing; both programs are the record's size to
  the byte.
- **Neutral core built in:** the same tests pass and fail as in the record,
  with two new ones passing (`module_layers`, `neutral_core_contracts`); the
  same pixels, the same answers of the saves, times inside the spread. The
  game program is 156,752 bytes larger (+2.4 %): the neutral core itself
  (103,480 after M3a). Much of it is the C++ library's streams and file
  system; to be watched before a console gets it.
- **Played on Linux** (in a window under Xvfb, keys sent, pictures looked
  at): the module `ff7`, built on the owner's files into `modules/ff7/` under
  its own names. Cloud walks the cross-walk and the catwalk of the bridge
  before the No.1 Reactor (`maps/nrthmk.map`), stops at every wall, and the
  door's frame, a layer over the figures, hides him. No file of Dimensions
  is on the path of that run.
- **The module is built by FFOracle** (`tools/ff7_module.py`, by FFSentinel's
  recipe `data/ff7_module_recipe.json`), and with the owner's disc it carries
  the game's own tables: eleven tables of the kernel under the names and with
  the columns of FFSentinel's schema (12 tables, 678 rows, 46,216 bytes
  packed). `--check-module` reads them, and this reader and FFSentinel's read
  the same content from that file. No provider uses them yet (M4).
- A figure's walk shows no pose twice where its game has two strides (owner,
  29 December); Record Keeper draws one stride to the side, so the second is
  the same with the arm drawn back. That is the builder's work; the walker
  shows the columns in the order the table `figures` gives: 1, 0, 2, 0, four
  steps each, Dimensions' own walk.
- **M4a, the first providers** (29 December): `ff7-levels` and
  `ff7-equipment` give what FFSentinel's reference rules give, which are
  compared with the game's own program there: on all 1,596 cases of the
  fixture's made-up tables (in the test), on 17,506 more of them with other
  throws, and on 33,618 cases of the owner's built module with the game's own
  tables (a private run). A changed vector fails the test. The gate
  after it: with the neutral core left out, the same as the record and the
  programs to the byte; built in, the same tests, pixels, saves and times,
  and the game program has the size it had after M3, because nothing in it
  uses the rules yet.
- **M4b, Materia** (29 December): `ff7-materia` gives what the reference
  rule gives (FFSentinel `tools/ff7_materia.py`, `work_out` and `gain_ap`)
  on the 300 cases of the fixture, on 6,000 more of its made-up tables, and
  on 6,000 cases with the game's own tables (a private run; with levels and
  equipment 72,318 cases there). The gate after it: left out,
  the same as the record and to the byte; built in, the same tests, pixels,
  saves and times, the game program still the size it had after M3. The
  list of providers holds Final Fantasy V's six now (another lane's, planned).
- **M4c, first part** (29 December): each character as they join. The
  providers' hook `begin` fills a character from the module's table
  `starting_characters` (Final Fantasy VII: the records of the menu of
  names), equal to the reference rules on the fixture's 12 cases and, in a
  private run on the game's own tables, on 36 (with all rules 36,654
  there). The doors answer what a bench or a menu must ask: what a
  character may wear, how many rows a place has, the kinds of stones and
  the points of a level, which table names a spell or a command, how many
  of each of the player's choices there are. The test bench was looked at
  in a window on Linux with the game's own tables: all nine characters,
  equipment and Materia changed, levels raised, the order of spells.
  The gate after it: left out, the same as the record; built in, the same
  tests, pixels, saves and times, and the game program is 6,838,712 bytes
  (368,448 more than the unchanged game), because it now links the rules
  for the bench.
- **M4c, second part** (29 December): the party, the bag, the stock and
  the menu. The provider `items` gives what its rule gives (FFSentinel
  `tools/module_vectors.py`, `Bag`) on the fixture's 300 cases and on 3,000
  with the game's own tables; with all rules 39,655 cases are equal there.
  The tests change what is worn in every way the tables allow and walk the
  menu with 6,000 random keys: something is worn exactly when the rules
  allow it and the bag holds it, and nothing is lost or made. The menu was
  looked at in a window on Linux with the game's own tables: the first
  page, the bag, the cheat, a weapon from the bag with what it would do,
  Materia from the stock, the party chosen from all nine.
  The gate after it: left out, the same as the record; built in, the same
  tests, pixels, saves and times, and the game program is 6,939,352 bytes
  (469,088 more than the unchanged game).
- **M4c, third part** (29 December): the module's own look. `ff7-look`
  reads the table; the tests read the fixture's made-up look and decode its
  two pictures with FFSeraph's own reader. Looked at in a window on Linux:
  the fixture's made-up look, and Final Fantasy VII's from the owner's disc
  (first page, status, equipment with its list, Materia with the stock).
  A module whose rules have no code here keeps a menu that does nothing
  wrong (3,000 random keys in the tests). The gate after it, on the branch
  with the other lane's walls (`b85c34a`) under it: left out, the same as
  the record; built in, the same tests, pixels, saves and times, and the
  game program is 6,962,208 bytes (491,944 more than the unchanged game).
- For Windows the branch builds and links with all of this (MinGW, the
  command of rule 9). **It was not run by the agent**: no
  Windows program starts in its workspace. The owner runs it in his test
  folder.
- FFSentinel's readers and these judge damaged and whole files alike (every
  byte changed nine ways, every length): packed tables and packed maps of the
  example, none judged differently (FFSentinel `tools/module_agree.py`).
- On the made-up room of the tests the field lets a figure step from every
  free square exactly where no wall stands (84 steps tried: 56 pass, 28 are
  stopped).

Known and left: `game_card.h` reaches `field_story.h` through `native_save.h`,
because a save's state is Dimensions' own. The neutral core uses the card only
in `module.cpp`; its saves have a file of their own kind (rule 6) and need
neither.

- **M4c, fourth part** (29 December): items and spells used from the menu,
  MP, who joins later, the menu's sounds. `mp`, `ff7-use` and the joining
  of `ff7-levels` give what FFSentinel's reference rules give, which were
  run beside the game's own menu programs there (`tools/ff7_use.py`): on
  the fixture's cases and, in a private run on the game's own tables,
  97,766 cases with all rules. The tests use up things with random keys and
  find that nothing else is lost. The sounds are the module's files; what
  reached the sound device was written into a file by SDL's own driver for
  that and is the files' samples, one for each key as it should be. Looked
  at in a window on Linux: the bag, Cloud's Cure spread by All over the
  party, a spell for battle refused.
  The gate after it: left out, the same as the record; built in, the same
  tests, pixels, saves and times, and the game program is 7,112,600 bytes
  (642,336 more than the unchanged game).

- **M5, first part** (29 December): limit breaks and shops. `ff7-limits` and
  `ff7-shops` give what FFSentinel's reference rules give, which equal the
  game's own programs there (`tools/ff7_limits.py`, `tools/ff7_shops.py`):
  1,816 cases of the fixture and, in a private run on the game's own tables,
  133,869 cases with all rules of that game. The page `limit` shows the breaks
  of each level and sets one after a question; a shop is a page that no card
  names (`Menu::openShop`, for a script of the map), drawn by the page
  Dimensions' shops have, with what a thing would do for each of the party,
  worked out by the rules themselves. With the cheat `everything` every break
  can be learned, the purse filled and any shop of the game opened. The test
  `neutral_menu_pages` draws them on nine screens in three looks with buttons,
  mouse and finger; the tests buy and sell everything a shop has, and press
  4,000 random keys in one.
  The page of a shop moved out of `menu_pages.*` into `shop_page.*`, which
  knows no game, so that the neutral core can use it without a header of
  Dimensions' core (test `module_layers`); Dimensions' shops draw the same
  pixels as before. The gate after it: left out, the same tests, files, saves
  and pictures; the game program is 6,514,840 bytes (44,576 more, the shop's
  page now stands by itself), built in 7,587,464. The opening took 12.5 per
  cent longer than in the record, but so did the program of the gate before
  when measured beside it that evening (1.22 s against 1.15 and 1.19): the
  machine, not the program.
- **The first rules of a Pixel Remaster** (29 December): `ff4-pixel-levels`,
  `ff4-pixel-equipment` and `ff4-pixel-magic` give what FFSentinel's reference
  rules give (`tools/pr_rules_*.py`, equal to the Steam program on its bench).
  The rules of its battle and of its gauge lie beside them as plain functions
  (`ff4-pixel-battle/rules.*`, `ff4-pixel-atb/rules.*`): a blow, a spell, a
  status, Steal, a thrown thing, Kick, two casters together, what the fallen
  bring; how a battle begins, running, the gauges. They are no providers yet,
  because the core has no part of a battle that would ask them (M5). The test
  `neutral_pixel_rules` runs 3,302 cases on made-up tables, throw for throw; a
  private run on the game's own tables 81,371. The module's Status and Equipment
  pages show them, spells on the second leaf of Status. Using items and spells outside battle
  (`uses`) is not built for this game either.

- **M5, the rules of a battle** (30 December): `ff7-atb`, `ff7-ai` and
  `ff7-battle` against Final Fantasy VII's own program (BATTLE.X, BATINI.X,
  BATRES.X on FFSentinel's bench, `tools/ff7_battle_bench.py`): the same
  characters, bag, battle and throws; then after every deed the same HP, MP,
  statuses, marks, gauges, waiting orders, bag, gil, words of the scripts and
  places in the table of throws, and at the end the same experience, AP, gil,
  items, levels, Materia and limit breaks. In private runs
  on the game's own tables 6,000 battles, 117,456 states and 5,733 results, and
  on made-up tables 1,500 battles, 23,236 states and 1,477 results: none different.
  The repository keeps 80 battles with made-up tables
  (`tests/fixtures/module_example_battles.txt`, test `neutral_ff7_battles`), and
  `neutral_battles_by_lot` plays battles as a screen does, through `core/battle.h`
  alone: whatever is offered must be taken, nobody acts twice on one gauge,
  nothing is brought twice. **Not proven or not built:** the third bit of a
  thrown weapon's row (MEDIUM); commands with target bits the game's own
  commands do not have; the chance to meet first (it belongs to the field); the
  countdown some battles run under.
  The gate after it: left out, the same as the record in everything; built in,
  the same tests, files, saves and pictures. The opening takes as long as
  without them when both are measured in turn.
- **M5, the battle's screen** (30 December): the cheat *Battles* lists every
  battle of the game (Left and Right ten on, Q and E a hundred); the chosen one
  is fought there and then. Left of the menu's first column lies what the rules
  put there (*Change*), right of its last the other (*Defend*); Q and E ask
  somebody else who is ready, held together the party runs; O or the stick
  switches between one and all. Config has *Battle speed* and *Battle clock*.
  The test `neutral_battle_pages` plays battles with keys by lot and looks at
  what is drawn in three looks, nine sizes, two fonts and with buttons, mouse
  and finger: nothing off the screen or over another window, no text cut, a tap
  finds its line, a lost battle changes nothing; 200 battles with 42,156 pages
  in a private run on the game's own tables. **Not built:** the game's shows of
  spells (a hit is a flash and a number), sounds and songs of a battle, a
  battle met on the map, the order page's rows.

- **Final Fantasy VIII's rules and menu** (29 December, owner: "in the same
  spirit as the FFVII module"): seven providers, `ff8-levels`, `ff8-weapons`,
  `ff8-gf`, `ff8-junction`, `ff8-stocks`, `ff8-use` and `ff8-look`, equal to
  FFSentinel's reference rules, which are equal to the game's own menu programs
  on its bench (`tools/ff8_junction.py`, `tools/ff8_use.py`). The test
  `neutral_ff8_contracts` runs 375 cases on made-up tables; larger runs, 7,042
  on these and 34,606 on the disc's own tables, are equal too. The doors are new and
  name no game: guardians, spells held by number, places where a spell stands.
  **The menu got two pages and more of the old ones:** Junction with three
  leaves (guardians; commands and abilities; spells at their places, with Auto),
  each choice shown with what it would make of the values; GF with what each
  learns next; Magic counts spells instead of MP and exchanges them (O, or Swap
  with a pointer); items on guardians; elements and statuses as a third leaf of
  Status. The test `neutral_menu_pages_guardians` lays all of them out in three
  looks for nine screens, with two fonts and for buttons, mouse and finger. With
  `SERAPH_MODULES` off the build is the same to the letter (sources, commands
  and order), as nothing outside `src/neutral` is touched. There is no battle and no Draw yet.
- **Final Fantasy VIII: refining, shops and the junk shop** (29 December, late
  evening): `ff8-shops`, `ff8-refine` and `ff8-remodel` give what FFSentinel's
  `tools/ff8_trade.py` gives, which equals the game's own menu programs on its
  bench: 469 cases of all ten providers of VIII on the fixture and, in a private
  run on the disc's own tables, 10,658. The page `ability` lists what the party
  has learned; behind it refining (what is held of what it takes, what comes
  out and who has room for it, how often), the shops the party has been to, and
  the junk shop, where a weapon is shown with its parts, its price and what it
  would do before it is asked. A magazine is read in Items and stays. New in the
  door `shops` are the same questions with the game in them, as a price can
  depend on what the party has learned; other providers need not change. Two
  cheats more: *Remodel* opens the junk shop, *Make room* leaves half of
  everything, because after *Everything* nothing more would fit.
- **Saved games** (29 December, for all modules): the file, its folder, the
  page `save` (save, load, delete, which is asked twice) and what Config
  chooses. The test `neutral_saves` makes 400 games of each made-up
  module in which everything that can change has changed (stones, jobs, held
  spells, guardians and what is learned among it), and each comes back as it was and is the
  same file again; every bit of a file turned over and every length it can be
  cut to is refused; 60,000 files changed with a check that fits are refused
  or are a game the rules can reckon, also with the compiler's checks for
  memory and numbers on. Three members left out on purpose were each noticed.
  From a hundred points of a walk through the made-up maps a second traveller
  goes on where the first one stood and walks alike from there. A private run did the same round trips with three
  modules of the owner's. Played on Linux in a window with keys sent to it, in
  Castle Baron of the Pixel Remaster: up the stairs, saved, the program closed
  and started again, loaded; the picture of the map is the same to the dot,
  the stairs lead back down, and the chosen look was still chosen. The page is in
  the pages test, on every screen. The same with the Windows program in Wine,
  and the test `neutral_saves` too. **Not played on a real Windows yet.**
  The gate: left out, the files the build is made from are the same, so the
  game is.

- **People and chests on the maps** (30 December, for all modules): people
  stand and walk about by the game's own clock, stand in the way or do not,
  turn to who speaks to them, also over a counter, and say what the module's
  table `talk` has. Chests give what they hold and stay open, also in a saved
  game. A module needs nothing for it but the columns in its tables; the first
  is Final Fantasy IV of the Pixel Remasters (492 people in a new game, 396
  chests), where 30,000 steps through 96 ways agree with the reference. Seen
  on Linux in a window with keys sent to it: the town of Baron, somebody who
  speaks, three chests of the castle opened. **Not in it yet:** what a story
  changes (everybody is as in a new game), who walks along a line, shops
  behind a counter, fights in a chest, doors that open before one's eyes.

- **Battles on the maps** (30 December, for all modules): after a step that
  ends on another square and takes no way, first a fight that waits there is
  looked for (the table `fights`: a rectangle of squares, a battle, a mark that
  it is won, who is seen standing there, what is said before and after), then
  the ruleset is asked for one that comes by chance (door `encounters`,
  `Rules::walked`). The map closes, the battle's screen takes its place, and
  after it one stands where one stood. What the rule keeps between two squares
  are whole numbers only it understands (`Game::road`); they, the marks and the
  cheat *Battles on the way* are saved (chunk `ROAD`). **How another game gets
  it:** a provider in the slot `encounters` with `here`, `step` and `wake`; its
  `ActionsDoor` may override `met` where a battle one meets differs from one
  that is chosen (a first strike), else nothing. `ff7-encounters` gives what
  FFSentinel's `tools/ff7_encounters.py` gives on 300 cases of made-up tables,
  and that equals the game's field program on 20,000 ways with 385,355 checks.
  With the first strike in them 1,500 more battles of the owner's module went
  as in the game (25,619 states, none different). **A battle that is lost** ends the
  game (owner, 30 December): the words, the song of `maps.lost_song`, then a
  saved game, a new one, or out of the module. Nothing of the lost game can be
  saved (`Menu::toLoad`). A battle chosen from the cheat *Battles* stays without
  consequences.
  **Not in it yet:** fights in chests, and that a story changes which of a
  map's two tables is used.
- **The songs of battles, stones in chests, rows** (30 December, for all
  modules): the window lays the battle's song over the map's as the map closes,
  another when the battle is won, and the map's goes on where it stood when it
  is left; a module needs only the columns. Final Fantasy VII's own sound
  program does the same on FFSentinel's bench: every track stands where it
  stood. A recording of the window on Linux shows it: the first battle without
  a song of its own, the map's song eleven seconds in before the victory and
  going on from there after it, the reactor's song, the battle's from its first
  note. **Rows:** `ActionsDoor::rows()` says that a game's party stands in two;
  then O (or the right stick) on the page `order` sends whoever stands at the
  chosen place to the other one, and the portraits show it. `ff7-battle` says
  yes; a ruleset with the door `parties` has them in its own page `order`.
- **The first chapter to be played through:** Final Fantasy VII's bombing
  mission on five maps of the owner's module, from the platform to the Guard
  Scorpion, was walked on Linux with keys sent to the window: five maps, ten
  ways, four chests, three people, two fights that wait and one by chance.
  There are no scenes, no bomb and no way back against the clock yet.

- **Scenes and a story** (30 December, for all modules): what a story does on
  the maps is rows too, `scenes` and `scene_steps` (say, walk, stand, battle,
  join, song, sound, shake, fade, go ...), and no code for a further game.
  `core/story.h` has the story in `Game`: a number, marks and a countdown,
  saved as the chunk `STRY`; `When` is what people, ways, fights, scenes and
  `map_changes` (other songs, no battles by chance) ask before they are there.
  `scenes.*` plays them over the `Traveller`: `StoryStage::tick` takes the
  place of `Traveller::tick`, `Effects` is what happens to the picture,
  `fulfil` what is asked of the rules, the rest is the window's. The rule is
  FFSentinel's `tools/module_scenes.py`; `neutral_scenes` walks 4,000 steps
  with it on a made-up module, everybody square for square and every scene as
  far. A countdown stands at the top right on the map and in a battle, goes on
  while somebody speaks and in the menu, and ends a battle when it runs out.
  While the menu is open nobody moves any more, and it does not open in a
  scene or on the way through a door.
  Every short sound goes to one device with three voices: the menu's, that of
  a scene (table `effects`), and one that is heard again and again until the
  scene ends it; it waits while a battle or the menu stands before the map.

- **Vehicles** (30 December, for all modules): the rule is FFSentinel's
  `tools/module_vehicles.py`. The test `neutral_vehicles_contracts` goes its
  route of 600 deeds on a made-up module with a vehicle of every kind (carried
  along, boarded by a step or by asking, one that takes off, one that dives,
  one that is gone when one gets out) and is after each on the same square, in
  the same vehicle, with every other where the reference has it; 25,000 deeds
  of other routes were run beside it. A vehicle goes round where the map does.
  The first game with it is `ff3-famicom` (a private run: voyages of 4,000 and
  2,500 deeds from Ur and over the continent, in five of its six vehicles):
  chocobo, canoe, the Enterprise as ship and in the air, Cid's airship, the
  Nautilus with the ground of the sea.
  What is not there: a vehicle that a scene brings, one that flies by itself,
  a view from above.

- **Final Fantasy IX's rules and menu** (29 December, owner: "in the same
  spirit as the FFVII and FFVIII module"): five providers, `ff9-levels`,
  `ff9-equipment`, `ff9-abilities`, `ff9-use` and `ff9-look`, equal to
  FFSentinel's reference rules, which are equal to the game's own programs on
  its bench (`tools/ff9_rules.py`, `tools/ff9_use.py`). The test
  `neutral_ff9_rules` runs 1,193 cases on made-up tables; a private run on the
  disc's own tables 34,434. **New for every game: the door `abilities`** (what
  a character can learn, how far it is, what gives it now, what is set and
  what setting costs, in a value of the ruleset) with its page Abilities, and
  a cheat that gives the points of a battle; with the cheat Z and X forget and
  learn. Items and spells get the game's throws (`Throws`). A module may bring
  more looks than one: Final Fantasy IX has its grey windows and its blue ones.
  The page is laid out in every look for nine screens in the test
  `neutral_menu_pages_abilities`. There is no battle and no Trance yet.

- **Final Fantasy IX: shops and synthesis** (30 December): `ff9-shops` gives
  what FFSentinel's `tools/ff9_shops.py` gives, which equals the game's shop
  program there; `neutral_ff9_rules` has 1,732 cases now, a private run on the
  disc's own tables 45,459. **The door `shops` for every game:** a good may have
  a recipe (`Good::recipe`, `takes`), and a shop that `makes` its goods has one
  entry, *Synthesize*, shows what the pointed-at one takes and how much of it
  is there, and buys nothing; `Rules::buy` takes the parts out of the bag. A
  number behind which no shop stands is left out (`there`), a thing may be
  judged by one value (`compares`), and the page says how many are worn.
  *Make room* halves the bag, as nothing can be made while it is full.
  Platform door: `ShopPage` (`shop_page.*`) has a name for its entry, a word
  for what is done, and what an offer takes, all empty for Dimensions; 60,000
  of its pages by lot are the same as before to the last number. Shops open
  from the cheat *Shops*: nobody stands behind a counter yet.

- **Final Fantasy IX: its battles** (30 December, owner: "Go for all of
  them"): `ff9-atb`, `ff9-battle`, `ff9-ai`, `ff9-trance` and
  `ff9-encounters`. Whole battles were fought by the game's own program on
  FFSentinel's bench and again by these providers, with the same orders and
  throws: 69 battles (54 different ones), 1,001,259 steps, alike to the last one, among them those
  of the first disc's story that the owner's chapter has. **New for every
  game:** the door `trance`, a gauge a battle fills and a menu shows, with a
  chunk of its own in the save (`TRNC`); a script may run beside a battle and
  not only when its monster's turn comes (`MindHost`, `Mind::beside`); it may
  put numbers into what it says; what a battle taught is named on its last
  page (`Grown::learnt`). More than 256 bytes shared by scripts are saved.
  **Known limits:** the quiz of Ragtime Mouse (battles 941 to 944) has no
  windows for its answers and does not end; summons and attacks are shown by
  name and number, without the original's pictures of them; the gate never
  reads a disc, so the comparison above is a private run.

## Steps

The owner tests menu and battle together, so the first thing handed over is
the test room (M6).

| Step | Content | Done when | State |
| --- | --- | --- | --- |
| M0 | The record of the unchanged game and the tool that compares | Two records of unchanged `main` compare as the same | done |
| M3a | `SERAPH_MODULES`, `src/neutral/` with the list of providers and the check of doors, the include test, the card's switch, readers for the card and `FFMD` | The gate passes with the option on and off; a module with an unmet need is refused by name | done 29 December 2026 |
| M3b, the map | A module's own map file, read and walked by the field's own rule | A made-up room: every step agrees with its walls; both readers agree on damaged files | done 29 December 2026 |
| M3b, the rest | Figures by name and their sheets; drawing a map from its own sheets; the loop in the game shell (`--module FOLDER`); the reactor's bridge built into `modules/ff7/` | The reactor map is walked from `modules/ff7/`; no file of Dimensions is changed or named | done 29 December 2026 |
| M4a | A character's values by name in stages; the doors `levels`, `equipment`, `sockets`; `ff7-levels`, `ff7-equipment` | Equal to the reference rules on every vector, made-up tables and the owner's | done 29 December 2026 |
| M4b | `ff7-materia`: every Materia, pairs, the menu of commands, the lists of spells, AP; what a character can do, in the core | Equal to the reference rule on every vector, made-up tables and the owner's | done 29 December 2026 |
| M4c, first part | Each character as they join (`begin`, `starting_characters`); the doors' answers for a menu; the test bench in the module's window (Tab) | Equal to the reference rules on every vector; every character, piece of equipment and Materia can be tried on the bench | done 29 December 2026 |
| M4c, second part | `items` (the bag); the stock; a game with its party; wearing from the bag, stones from the stock; the menu's pages as plain text, both cheats as entries | Equal to the rule on every vector; a party is equipped and given Materia from bag and stock; nothing is lost or made | done 29 December 2026 |
| M4c, third part | A module's own look as data (`look`, `icons/`), read by `ff7-look`; the module's menu drawn by it | The fixture's made-up look and VII's are drawn; a missing picture falls back to plain windows | done 29 December 2026 |
| M4c, saves | The file of a saved game for every module, its page, what Config chooses kept between runs | Everything a game holds comes back; no damaged or foreign file is taken | done 29 December 2026 |
| Maps, people and chests | Everybody on a module's maps, what they say, what lies in the chests | A route of the reference agrees step by step, made-up and the owner's; what is opened is saved | done 30 December 2026 |
| M4c, the rest | The module's look in FFSeraph's one list of looks and the pages on FFSeraph's canvas (platform work, shown in pictures first) | A party is equipped, saved and loaded | |
| M5, first part | `ff7-limits` and `ff7-shops`, the pages Limit and a shop; monsters, attacks, battles and scripts as tables of the module | Equal to the reference rules on every vector; a level is set, things are bought and sold | done 29 December 2026 |
| M5, the battle's rules | The core's part of a battle (`core/battle.h`); `ff7-atb`, `ff7-battle`, `ff7-ai`; rewards | Equal to the game's own program on the bench; battles are won, lost and run from | done 30 December 2026 |
| M5, the battle's screen | One screen for every game that has the door `actions`, on the page canvas in the chosen look; reached from the cheats | Battles are won and lost through it | done 30 December 2026 |
| M5, battles on the maps | The door `encounters`, `ff7-encounters`; the table `fights` | Equal to the reference rule on every vector; one is met, fought and left on a map | done 30 December 2026 |
| M6 | The test room as a Windows test program | The owner plays it | |
| M9, the rules of the menu | VIII: levels, weapons, GFs, Junction, stocks, items and spells outside battle, their pages, its look | Equal to the reference rules on every vector, made-up tables and the owner's; every page laid out without a fault | done 29 December 2026; battle, Draw and shops wait for M5 |
| M11, the rules of the menu | IX: levels, equipment, abilities with AP and magic stones, items and spells outside battle, the page Abilities, its two looks | Equal to the reference rules on every vector, made-up tables and the owner's; every page laid out without a fault | done 29 December 2026; battle, Trance, shops: done 30 December 2026, whole battles equal to the game's own program on the bench |
