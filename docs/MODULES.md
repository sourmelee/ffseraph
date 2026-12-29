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
the core. M3 adds a test that reads the includes and fails otherwise.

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
  first map test did that (a figure in the file of Dimensions' first member);
  that way is closed.
- The neutral core **never builds a file name from a number** in Dimensions'
  way (`fldchr13_0.png`). A table, a map or a scene names a picture, a place
  or a song; the name is the file: `figures/cloud.png`, `maps/md1stin.map`.
  The shared field still works with numbers in memory; the neutral runtime
  hands them out when a map or a scene is loaded, and they mean nothing
  outside that moment.
- A file that is missing is said by name at the start of the game or of the
  map, never drawn as another file.

### 3. One door to Dimensions' files: the look of the menus (owner)

The menus of the neutral core are drawn with Dimensions' interface pictures
(windows, cursor, numbers), so a module with the look `ffseraph` needs the
player's imported Dimensions data and its card says `base=ffd`. That is the
only thing a module takes from Dimensions. In code: **one file of the neutral
core opens files of the base game** (`src/neutral/look_ffseraph.cpp`), and the
list of those files is written in it. A game's own look is a later provider of
the same slot and then opens none.

### 4. A module is data; a provider is code here

A module names providers and brings tables. It carries no program code. A
provider is a part of the neutral core that fills one slot of a ruleset:

| Slot | Providers for Final Fantasy VII |
| --- | --- |
| `turns` | `ff7-atb` |
| `growth` | `ff7-levels` |
| `abilities` | `ff7-materia` |
| `resources` | `mp`, `things` |
| `equipment` | `ff7-equipment` |
| `battle` | `ff7-battle` |
| `limits` | `ff7-limits` |
| `monsters` | `ff7-ai` |
| `menus` | `things`, `magic`, `materia`, `equipment`, `status`, `order`, `limit`, `config`, `save`, `cheats` |
| `look` | `ffseraph` |

A game's own rule is named `GAME-SYSTEM`; what no game owns has a plain word.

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
  `equipment`, `mp`, `things`, `stocks`, `spells`, `commands`, `materia`,
  `junction`, `gf`, `actions`, `limit`. Each is an interface of the core; each
  provider's `offers` and `needs` stand in the list of providers and must
  equal FFSentinel's `data/module_providers.json`. A ruleset in which a need is
  not offered is refused at the start with a sentence that names both.
- **Nothing of a game outside its provider.** No number of party places, no
  layout of a member, no constant of a game in the core or in another provider.
  The party is data (how many fight, reserves, rows, a second party).
- **The core owns what all share:** the party; a member's values in stages
  (base, growth, job, equipment, sockets or junction, status, battle) to which
  providers add stages; abilities, each with the source that gave it; one
  question for every resource ("can it pay", "pay"); the places a member wears
  things; the events of a battle (action, damage, fall, end) that growth, AP
  and limit gauges listen to; the pages of the menu; the chunks of a save.
- **Tables by name.** A provider asks the module for a table and a column by
  name once and then reads plain numbers. A missing table or column is refused
  at the start by name.
- **One scale.** A provider keeps its game's formulas and ranges and says whose
  they are (`ff7`, `ff8`, or none). It never converts to another game's range
  itself. Until the shared middle scale exists (M10) a ruleset holds one scale.
- **Its own save chunk** with a version. A provider never reads another's.
- **A menu page draws on the page canvas** with FFSeraph's measures
  (`scene_pages.h`, `ui_look.h`). It does not draw windows, cursor or letters
  itself; the look does. So a game's own look can come later without a change
  to any page, and small screens, portrait and touch keep working.
- **Proven like everything here.** Each rule of a provider is compared with
  vectors cut from FFSentinel's reference rules, which are compared with the
  game's own program. Vectors in this repository use made-up tables; the run
  with a real module happens on the owner's machine.

### 6. Saves

The `GAME` chunk names the module's id, its `saves` number and its ruleset. A
save of a module never loads as Dimensions, nor the other way. Dimensions'
saves stay byte for byte what they are.

### 7. What FFSeraph reads

The card as text, tables as one packed file (`FFMD`), maps and scenes as
packed files of the module's own, pictures as PNG, sounds as Ogg. **No JSON is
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
          -DSERAPH_PLAYER_UPDATE=OFF -DSDL2_DIR=SDL/lib/cmake/SDL2 -DSDL2_ttf_DIR=TTF/lib/cmake/SDL2_ttf
    cmake --build BUILD --target ffseraph_desktop

with `g++-mingw-w64-x86-64` (the posix thread model) and the MinGW packages of
SDL 2.30.11 and SDL_ttf 2.24.0. The program needs only `SDL2.dll`,
`SDL2_ttf.dll` and Windows' own libraries. A test program is built without the
updater, is never put into a release folder, and says which commit it is.
Built and linked on 29 December 2026 at `d75540c` (GCC 13); whether it starts
on Windows is the owner's first check. Releases stay with Visual Studio.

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
the motor and the view hold only the field's own state and never a member's
image. The party side does: `field_menu` (344 positions), `field_story` (240),
`field_job`, `field_items`, `field_equipment`, `field_formation`,
`field_ability`, `field_magic`, `field_party_ops`, `field_shop`.

So the neutral core shares the first group as it is, through the table of
services the event machine already ends at (`FieldSceneServices`), and brings
its own second group: a runtime of its own in the place of `FieldStoryRuntime`,
and its own services for everything that reaches a member, the bags, a shop or
a battle. Three services take a member's image by name (`setMemberLevel`,
`changeMemberJob`, `refreshLearnedAbility`); the neutral runtime leaves them
unset and gives its commands their own.

Doors that are already there (read on `f2a561f`):

| Door | Where | Use |
| --- | --- | --- |
| The card refuses every `base` and `ruleset` but `ffd` | `src/game_card.cpp:45-46` | The switch: other rulesets pass when the neutral core is built in |
| The game shell makes the story runtime in one place | `src/linux_desktop.cpp` (`game(...)`, `std::make_unique<FieldStoryRuntime>`) | The one place that chooses the core |
| Field pictures come through a function given from outside | `FieldResources::Loader` (`src/field_resources.h`) | The neutral runtime gives one that reads the module's folder by name |
| Menus draw four interface pictures and the number picture | `sysimg0_0.png` to `sysimg3_0.png` (`src/field_menu.cpp`, `src/battle_hud.cpp`, `src/field_resources.cpp`) | What rule 3 borrows |

## Steps

The owner tests menu and battle together, so the first thing handed over is
the test room (M6).

| Step | Content | Done when | State |
| --- | --- | --- | --- |
| M0 | The record of the unchanged game and the tool that compares | Two records of unchanged `main` compare as the same | done |
| M3a | `SERAPH_MODULES`, `src/neutral/` with the list of providers and the check of doors, the include test, the card's switch, readers for the card and `FFMD` | The gate passes with the option on and off; a module with an unmet need is refused by name | next |
| M3b | A module's own map file, its sheets and figures by name; the neutral runtime walks it | The reactor map is walked from `modules/ff7/`; no file of Dimensions is changed or named | |
| M4 | The core's party, values, abilities, resources and equipment; `ff7-levels`, `ff7-equipment`, `ff7-materia`, `mp`, `things`; the menu pages; saves; both cheats | Vectors equal; a party is equipped, saved and loaded | |
| M5 | `ff7-atb`, `ff7-battle`, `ff7-limits`, `ff7-ai`; the battle screen; rewards | Vectors equal; a battle is won and lost | |
| M6 | The test room as a Windows test program | The owner plays it | |
