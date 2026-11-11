# Zantetsuken death: ChrActionExec action 27 (0.1.213)

Audit snapshot: 2026-11-11.

`EneActionZanntetuDead` (libjniproxy.so_new.c:100672) is the death of an enemy
cut down by Zantetsuken (Odin, Iai). It runs from the actor's action stack
like action 24 (`EneActionDead`, `docs/RANDOM_ENCOUNTERS.md`).

| Step | Original behaviour | FFSeraph | Confidence |
|---|---|---|---|
| 0 | Start the disappearance, reserve secondary sound 0x68, battle wait at least 60 (`0x7df8`), set bit 2 of `0x7df4`, go to step 1 | `execBattleZantetsukenDeathAction` | MEDIUM (decompile) |
| 1 | Reset the action; for an enemy set `+0xb4` bit 0x80, then animation 9 when the model is animated (`+0x628`), else hide the model | same | MEDIUM (decompile) |

The disappearance (`beginBattleZantetsukenDisappearance`):

- Every monster texture gets an event fade to black, 0xa0 strength over 0x3c
  frames.
- A static monster (`+0x628` = 0) is also cut into three horizontal strips:
  particles of life 60, each a third of the image height, sliding sideways by
  width / 60 per frame (rows 0 and 2 left, row 1 right) and losing 1/60 alpha
  per frame (`SetColorVelocity`, bits 0xbc888889).
- A static monster made of several images stops ("Zantetsuken strips require
  a static monster model"): no retail case was found.

Evidence: decompile; `party_action_contracts` checks the step writes and the
three strips. No original frame has been compared (LOW for the exact look).
Saves from before 0.1.213 that stopped on action 27 keep their recorded stop.
