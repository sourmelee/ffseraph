# Scripted enemy model replacement in 0.1.242

Starting commit `18ae1a1e4d4dc4b61ebc4fe396692b894b77c51d`.
The copied DroidDeck Map 2603 entry has SHA-256
`9625eea3f1559510bf34502c34f57d6bee51fcc3e8e5a615d9d484fab88a0cee`.
The previous runtime reproduces opcode 0x35 at PC 7250, frame 379095,
fingerprint `4724965084553624840`.

ENEMY_MODEL reads a model word, variant byte and animation flag. It
uses the selected enemy's alternate model and queues the same
transformation action as status-driven swaps. Root and nested
actions use the original scheduling paths. The instruction ignores
party and invalid selections. An absent enemy receives the queued
result bit and yields without allocating a model. An existing model
loads in its alternate controller, and the original action retires
the old texture and resumes the saved script PC.

FFOracle's `ffd/battle/bsc_exec.py` and `ffd/battle/action.py` specify
the instruction and action. Its census locates 95 ENEMY_MODEL sites
across 20 bank-0 records, including scripted bosses. The live proof
covers one encounter. The native script test covers root and nested
actions, animated and immediate flags, absent and invalid selections,
and the historical missing-opcode stop. The original ARM dispatch
matched 64 isolated profiles. It used Baugauven's model with
synthetic selection, action depth, flag, and variant inputs. The
library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The existing 3072-profile frozen petrification and transformation
comparison also passes, including full images and ordered services.

Both asset sets load model 89, variant 0, at frame 379096. The native
battle renderer observes the old and new textures alternating while
HP and MP stay at 9980 and 1250. At frame 379121, bank 1 commits
texture 20, the palette owner for texture 19 releases, and both
runs match fingerprint `6832226565967743495`.
The script resumes through SHAKE_STOP
and more dialogue. Formation 155 next stops at frame 379141, PC 7276
(0x53 SET_POS, selected party slot 4). Both runs have fingerprint
`188220739663706811` and 68777 RNG draws. The script requests Elgo's
new base position (360, 150) in absolute mode. FFOracle models
SET_POS in `ffd/battle/bsc_exec.py`.

All five focused CTest cases passed, covering script runtime, enemy
models, petrification, the transformation adapter, and title
checkpoint replay. This milestone adds zero learned-spell admissions.
The live encounter remains in progress. Logs and the ARM probe are
in `build/baugauven-transform-242`. All 24 existing save and replay
files matched their starting hashes.
