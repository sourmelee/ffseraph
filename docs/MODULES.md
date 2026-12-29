# Game modules: the branch `modules`

Started 29 December 2026. This branch adds a second core to FFSeraph for games
with other rules than Final Fantasy Dimensions. It stays a branch until a first
chapter plays; `main`, its releases and its console work are not touched from
here. README and CHANGELOG are changed when the branch is merged, not before.

Plan, audit and format are in FFSentinel: `docs/modules/README.md` (stream M of
its roadmap) and `docs/modules/format.md`.

## The rule of this branch

**Final Fantasy Dimensions stays sealed.** Its battle, numbers, party pages and
story saves are proven against the original routine by routine and are not
edited here. Other games run on a neutral core beside them:

| Layer | Files | On this branch |
| --- | --- | --- |
| Platform | window, input, sound, pictures, text, menu canvas and looks, save container, launcher, ports | shared; changed only where a module needs a door, and then for both cores alike |
| FFD core | `battle_*`, `player_stats`, `passives`, `equipment`, `ability_slots`, `magic_knowledge`, the party side of `field_*` (menu, job, items, equipment, formation, ability, magic, party ops, shop), `story_save`, `field_story` | **not edited** |
| Neutral core | `src/neutral/` (to come) | new; nothing of the FFD core includes it |

The card of a game (`ffseraph-game.txt`) names its `ruleset`. `ffd`, or no
card, runs the FFD core exactly as on `main`. Any other value runs the neutral
core. A build can leave the neutral core out (`SERAPH_MODULES`, to come).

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

## Steps

| Step | Content | State |
| --- | --- | --- |
| M0 | The record of the unchanged game and the tool that compares | done |
| M3 | The card accepts other rulesets when the neutral core is built in; a module's map is walked | next |
| M4 | Party, numbers, abilities, resources, equipment, saves, menus from providers, cheats | |
| M5 | Battle with the rules of Final Fantasy VII | |
