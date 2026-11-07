# FFSeraph 0.1.171 — Cover and the Northern Cave entrance

Cover now executes its existing action record after the physical attack
redirects the hit. The covering actor takes the protected actor’s row and
draw priority, moves 16 pixels in front, and plays the guard pose. The
existing scheduler handles the 15-frame wait for a static attacker and
the shorter wait plus release signal for an animated attacker. The return
restores row, position and natural draw priority, clears both actor
references, and releases the pending action before selecting the wait pose.

The implementation follows FFOracle’s `chr_action_protection` in
`ffd/battle/action.py` at `d381498251cbd7c3053787617a654087571c21f0`.
That source is identical at the previously reviewed `5ade2287` pin and
has SHA-256 `764a5b1e406ef9c1e069b145ae3e8e8711b47c30db665b1553f16c5c595ca61e`.
`ChrActionProtection` in the local Android decompilation supplies the
object priority and guard animation operands. The same static and animated
position and row cases were run through the executable model and the C++
action tests. The live specimen exercises the static attacker branch.

| Mobile story checkpoint | Evidence |
| --- | --- |
| Chocobo Forest, map 800 | Field control at frame 21186. Reached from Castle Lux by walking and using ordinary battle inputs. |
| World map, formation 8 | The 0.1.170 stop at frame 22037 reproduces with its original fingerprint. Retrying the failed input with 0.1.171 shows Cover at frame 22038. Aigis steps in front of Glaive in the desktop snapshot. |
| World map after victory | Attack and confirm inputs return control at (89, 46), frame 22561, generation 41. Gil rises from 345 to 392. |
| Northern Cave Entrance, map 905 | Walking north reaches (16, 17) and stops at frame 23795, generation 43, with `Actor motor wrap/attribute planes not implemented`. |

Local replay pairs and input scripts are in `build/cover-171`. The exact
Cover frame is `cover-exact.png`, with `cover-before.png` from the preceding
checkpoint. The old Cover stop is `build/lux-shops-170/northern-cave/route-next.ffs`,
SHA-256 `86362640a2fdc0ffcfb704b965fb07009cf481b669b243f2cb63da952455d839`.
The route tools use ordinary inputs, verify the original and upgraded
checkpoint fingerprints, and write their output outside the player slots.

The full census matches 0.1.170 across 4,580 contexts, covering 512 magic
records, 50 commands, and 840 distinct battle scripts. The learned survey
has 67 admitted IDs, 144 unsupported IDs, and 111 menu entries. Cover is a
passive battle capability and adds no learned entries. All six focused
Release checks passed, and 3,901 historical artifacts matched their hashes.

The automatic stop log supplied five Android captures, copied with their
preceding checkpoints to `build/lux-shops-170/manual-stop-intake`. The
Northern Cave capture (sequence 211) reports the same movement guard as the
Mobile story run. Map 905 has the same hash in both asset sets
(`f275b0358cc9b3661ccb1005626c9f7e337aee1ef6db7be42398ec322f953304`).
Layers 0 and 1 wrap on X, and both have empty attribute planes. The next
batch should implement the shared horizontal wrapping path through actor
position, movement and collision. Both entrance replays can serve as
integration cases. The remaining captured stops concern field opcode
`0x7a` (`SetCharaFlags`), Ivory Slash (225), Raging Fist (115), and battle
script `SET_VALUE` type 6. They are separate from the Cover recovery.
