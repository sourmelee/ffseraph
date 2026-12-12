# Heliogabalus escape-deck field resume

The Map 450 specimen is the exact session captured at frame 1921553
in `build/campaign-324/escape-deck`. Its paired 0.1.324 direct
checkpoint restores actor 12 at (0,3) and actor 13 at (0,4).
Four steps east start event 28, which waits indefinitely for the
actors to complete their movements. The original exact session
preserves the staged positions (17,21) and (19,25).

Quick Save and automatic idle recovery now write an `ACTR` chunk.
It follows the original Suspend ownership split. The persistent game
record carries party and story state, and the actor resume block
supplies the field positions, logical animation state and command
queues. A resume rebuilds the field and texture bindings from game
data, then installs the actor state before the first field tick.
Numbered saves made through the retail Save scene still use
`init_load`. Existing saves and exact journals load as before.

FFOracle's `save_oracle.py diff --n 24 --family resume,suspend` ran
48 original ARM cases with zero differences. FFSeraph's file representation
keeps its own logical actor words and stable texture keys.

The verification probe replayed the archived exact specimen to produce
a new quick-save file with 31 actors and no input journal. It cold-loaded
at frame 1921553, matched the saved actor words and queues for all five
staged characters, and rendered without changing the game state. The
same four steps east then passed the movement wait and reached Map 600
at frame 1922864. The route continued to Map 3 at frame 1923961.
The same direct file also cold-loaded, rendered and advanced 42 ticks
with Mobile artwork. Automatic story capture, native save, title and
system menu contracts passed. The direct specimen and route logs are
under `build/campaign-325/escape-regression`.

Old direct saves omit the actor data. The exact session or preceding
map-entry recovery is needed to reconstruct that data. Builds predating
this version and save tools without `ACTR` support reject the new block.
