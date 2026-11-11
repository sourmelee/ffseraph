# Player abilities in 0.1.218

Starting FFSeraph commit `a8bea84` (0.1.217), branch `feature/player-abilities-tent`.

## Result

**96 of 97.** Moogle Dance keeps its stop again: it needs the destination
effect anchors of 0.1.217, which are no longer the default.

## Why 0.1.217's default was withdrawn

The anchor rule itself stands (ARM, see `player-abilities-milestone-217.md`).
What 0.1.217 did not show on Linux is how far it reaches:

| Check | 0.1.216 rule (drawn position) | 0.1.217 rule (destination) |
|---|---|---|
| First New Game battle, hit knockback (slot 0, bound and anchored on itself) | slides to about 419 and walks back | 405 → 403 → 402.4 → … → 400, as the original |
| `battle_damage_live_story` (exact counters at frame 4393) | RNG 5 | RNG 6: fails |
| `debug_party_live_story` (re-saves a 0.1.121 journal copied before replay) | passes | replay mismatch: the harness drops the profile input the replay adds |
| `native_save_contracts` continuation | no stop | reaches "Spell action target mode 6" (an unowned enemy action) in cycle 3 |
| Windows quick set | 39 / 39 | 36 / 39 |

The full Windows set (about 75 minutes of live stories) was not run with the
new rule; it holds more exact-frame goldens.

## What 0.1.218 does

- `FieldStoryRuntime::legacyEffectAnchors_` is true by default: new games,
  native saves and every journal except 0.1.217 ones use the drawn-position
  anchors.
- A 0.1.217 journal replays with the destination anchors (and any
  `battleEffectAnchorProfile` inputs it holds); at the save point the replay
  appends a profile input that switches back. Checked: two 0.1.217 sweep
  checkpoints replay; one continued for 400 ticks under 0.1.218 and re-saved
  replays to frame 9909.
- Script 186 stays listed; `BattleSpellServices::destinationAnchors` admits it
  only with the destination anchors.
- `battle_effects_contracts` covers both rules.

## To adopt the faithful anchors

1. Default `legacyEffectAnchors_` to false and give new journals the
   destination anchors (`legacyAnchorJournal_` in `story_save.cpp`), with a
   profile input for older journals as 0.1.217 had.
2. Fix the test harnesses that copy `source.journal` before replay
   (`debug_party_story_tests`, `field_*_story_tests`, `map_name_story_tests`,
   the castle / item-result probes) to take `replay.checkpoint().journal`, as
   the game does.
3. Regenerate the exact-frame goldens with the full Windows set.
4. Own "Spell action target mode 6" (reached by the native-save continuation).
