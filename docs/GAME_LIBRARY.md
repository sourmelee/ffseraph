# Games of one's own: files, library and saves

Status: **implemented** in 0.3.9 (owner decisions 2026-12-25).
Final Fantasy Dimensions stays the default game. Other games, made with
FFArchitect, travel as one `.ffgame` file that holds only what their maker
changed and made. The launcher makes them playable from the player's own files.

## Decisions

- The library is in the launcher, not in the game. Final Fantasy Dimensions is
  always first in its list, always selected when the window opens, and cannot
  be removed.
- Each game has its own save folder. All games share the player's settings.
- Saves go on working after an update of a game, until its maker raises the
  save number.
- A game file never holds the original game's files, so it can be given to
  others who have their own.

## The game file (`ffgame/1`)

A ZIP with these entries. Names are flat; readers refuse anything else.

| Entry | Holds |
| --- | --- |
| `game.json` | What the game is and what it needs (below) |
| `changes/<file>` | One changed file of the game data, as pieces |
| `files/<file>` | A picture (PNG) or sound (Ogg Vorbis) of the maker's own, whole |
| `pictures/<file>` | A picture drawn over one of the original's, as pieces |
| `own/title.png` | Optional picture for the title screen |

`game.json`:

| Key | Value |
| --- | --- |
| `format` | `ffgame/1` |
| `id` | 8 to 64 characters `a-z 0-9 -`. Names the save folder and the saves; the same for every version of the game |
| `title`, `author`, `version` | One line each, up to 200 bytes of UTF-8 |
| `description` | Up to 4,000 characters |
| `saves` | Whole number from 1. The maker raises it when old saves cannot go on |
| `base` | `game` (`ffd`), `edition` (`1.2.0`, for messages only) and `files`: size and SHA-256 of every file of the player that is changed or copied from |
| `content` | `ffd-files`: the changes are files in the original's formats |
| `ruleset` | `ffd`: the rules built into FFSeraph |
| `needs` | Names of features the player must have. `own pictures and sounds` stands there when `own` or `pictures` does: the first launcher with a library (tag `v0.3.8`, never released) does not know these keys and refuses the game, instead of leaving the files out |
| `changes` | For each changed file: size and SHA-256 of the result, and `from`, the files its pieces come from |
| `own` | For each file under `files/`: size and SHA-256. Its name is one of the game's, or a new look or sound: `mc80_0.png`, `snd0_90.ogg` |
| `pictures` | For each file under `pictures/`: `size` (width and height), the SHA-256 of its RGBA pixels, and `from`, the picture it was drawn over |
| `title_picture` | `own/title.png`, when there is one |

A file under `changes/` is a row of operations (little endian):

| First byte | Then | Means |
| --- | --- | --- |
| 1 | u16 source, u32 offset, u32 length | Copy from the player's file `from[source]` |
| 2 | u32 length, bytes | New bytes |

A file under `pictures/` has the same operations over the RGBA pixels, row by
row from the top, of the picture `from`. `base.pictures` holds the size and the
SHA-256 of the pixels of each such picture. Pixels are compared, not files:
every tool that takes the pictures out of the game packs them in its own way.
`own`, `pictures` and `base.pictures` are missing when a game has none.

An unknown `format`, `base.game`, `content`, `ruleset` or entry of `needs` is
answered with "needs a newer FFSeraph". That is where later systems attach:
other base games, content in FFSeraph's own formats, own rules. A reader never
guesses.

FFArchitect writes these files (`ffarchitect/games/ffd/game_file.py`). It looks
for every piece of 12 bytes or more in the changed file's original and then in
all other data files, so that text, scripts and map parts of the original are
copied from the player's files, not carried along. It leaves alone runs with
four or fewer different values, such as a row of grass. A picture that shares
at least 5 % of its visible pixels with an original of its size counts as drawn
over it, and only its other pixels are carried. All other pictures and sounds of
the maker go in whole. The maker can also leave the own pictures and sounds out.

**Limits.** The base files must match exactly. Android 1.1.9 and 1.2.0 differ
only in `system_message.msd`; a game that changes names or descriptions there
works with the edition it was made from. A game still stands on the player's
Final Fantasy Dimensions files: the rules tables are the original's, and
everything the maker did not replace is too. A file can be up to 64 MB and a
picture 4,096 pixels a side.

## The library

`launcher/game_library.py`. Everything is in `library/` beside the launcher
(in the Mac app's data folder on a Mac):

```
library/<id>/game.ffgame              the file it was added from
library/<id>/entry.json               kept or play once, dates, what data/ was made from
library/<id>/data/                    the playable folder
library/<id>/ffseraph-game.txt        the card
library/<id>/title.png                the title picture, if any
library/<id>/ffseraph-music-loops.txt loop points of the player's music
library/<id>/saves/                   the saves
```

`data/` has hard links to the player's files, and the changed files and the
maker's own written anew; what is behind a link is never written to. The
original's other forms of a replaced file stay out: the `.dat` of a picture,
and the chiptune version (`sndc…`) of a song unless the maker has one too. A drive without hard links gets copies (about 190 MB a game). The
launcher takes the first of these folders whose files match: the selected game
data, the imported data, the packaged `obb_data`. Before each start it compares
names, sizes and times with what it made, and makes the folder again from
`game.ffgame` when something changed.

Play once makes the same folder and takes it away when the game ends, or a day
later if the launcher was closed first. Its saves stay. Removing a game keeps
its saves too; they work again when the game is added again.

The Mobile look is a choice of the player, not a part of a game: the launcher
passes the same imported textures to every game. They never cover a picture of
the maker's own (`own-picture` on the card).

Songs of one's own repeat between the Vorbis comments `LOOPSTART` and
`LOOPLENGTH`, both in samples; without them a song starts again from its
beginning. The table with the loops of the player's music counts only for the
very file it was made from.

## The card

The game reads `ffseraph-game.txt` beside its data folder, as it does the music
loop table. Without one the data is Final Fantasy Dimensions.

```
FFSeraph game card 1
id=the-lamp-of-hollowmere-3f0c2b7e
saves=1
title=The Lamp of Hollowmere
author=Jack
version=1.0
base=ffd
ruleset=ffd
title-picture=title.png
own-picture=mc80_0.png
```

Unknown keys are ignored. A `needs=` line, or another base or ruleset, stops
the start with a message (`src/game_card.cpp`). The title stands in the window
title, on the title screen (or the picture, at whole-pixel scale where it fits),
and over the save files.

Texts of a game with a card are measured by their letters (`ownGameTextWidth`
in `src/story_save.cpp`): 10 units each, 20 for letters as wide as high. The
original's texts keep the measure by bytes that recorded sessions rely on;
with it, a Greek line would break at half its width.

`--save-dir` names the save folder and `--settings-dir` the folder for the
settings. Without `--settings-dir` settings stay beside the save folder, as
before. Reports, screenshots and the list of seen texts stay with the saves.

**Export for device** copies the card and picture into the package
(`game-card=1` in its manifest). There the game keeps the saves in
`library/<id>/saves` and the settings where they always are.

## Saves

A save of such a game has the chunk `GAME`, required: u32 1, id, u32 save
number, ruleset, title, version. Saves of Final Fantasy Dimensions have none
and are the same bytes as before.

| Save | Loads when |
| --- | --- |
| Without `GAME` | The data is compatible as before, and no card is there |
| With `GAME` | Id, save number and ruleset are those of the card, whatever else changed |
| A session (made in a scene or battle) | The same, and the very same data |

When the data changed since the save, figures on the map start where the map
puts them. If the party's tile is gone or blocked, the party starts at the
map's own starting place. A map that no longer exists refuses the save. The
save list says why a save does not load. [Save format](NATIVE_SAVES.md)

FFOracle reads `GAME` and keeps it. Its Save Editor takes the names, records
and maps of the game from its `.ffgame`: the one loaded in Sources, or
`library/<id>/game.ffgame` beside the save, or the one the user opens.

## Checks

`game_card_contracts`, `game_data_package_contracts`,
`launcher/tests/test_game_library.py`. Run with the maker's test game
(December 2026, local only): made in FFArchitect, added, played, saved, updated with
the party's tile blocked, continued; then with a raised save number, refused.
A second one with own pictures and a song: see HANDOFF.
