# Player abilities in 0.1.217

Starting FFSeraph commit `caa6fed` (0.1.216), branch `feature/player-abilities-tent`.

## Result

**All 97** player abilities that stopped in the Debug-party sweep before 0.1.207
now return their turn (96 in 0.1.216). Against the 0.1.213 sweep no ability
that returned in both runs changed its HP or status outcome.

| Owner | Original routine | Evidence | Confidence |
|---|---|---|---|
| A base / target anchor reads the actor object's `+0x1c` / `+0x20` | `MtxEfcData::CalcAnchorPosition` (libjniproxy.so_new.c:38781) | ARM run (scratch probe): with `+0x1c, +0x20 = 111, 222` and `+0x28, +0x2c = 333, 444` the anchor is (111, 222); baseStart / targetStart read the copies taken at SetBaseObj / SetTargetObj | HIGH |
| `+0x1c` / `+0x20` are set only by MovePos callers, to the move's destination | MoveBasePos (c:79495), MoveActionPos (c:96351), ChrActionStart, ChrActionAttack, ChrActionProtection, ChrActionMoveBasePos, ChrActionEnd, AppearBtlCharacter, BSC MOVE | decompile; FFSeraph sets `placement.home` at the same sites (step forward 376 / 400 + 12 × slot matches c:97968) | HIGH for the sites read, MEDIUM that no site is missed |
| A layer bound to an object writes its drawn position `+0x28..+0x30` | `MtxEfcData::SetViewParam` (c:39415) | decompile | HIGH |

Before this release FFSeraph read and wrote one position, so a layer bound to
the actor it is anchored on fed back on itself every frame.

## Newly completed (1)

| Spell | Name | Script | Sweep result |
|---|---|---|---|
| 195 | Moogle Dance | 186 | returns in 248 frames; caster home at x 400 (was ≈ 36,700, then about 3,000 frames walking home) |

## Timing changes from the same fix

25 other abilities return at a different frame than in 0.1.213, with the same
outcome. 22 are shorter, the largest being dances, songs and arts whose
effect is bound to the caster: Drain Samba (128) 210 → 144, spell 85
136 → 71, spell 171 296 → 183, spell 129 191 → 123. Three are 2 frames longer
(spells 97, 178, 184): their effect starts while the actor is still walking,
and the anchor is now the walk's destination.

## Saves

Story checkpoints are input journals. A journal recorded before 0.1.217 is
replayed with the old anchors; if its history reached a frame where an actor
stood off its destination during an effect, the journal gains a
`battleEffectAnchorProfile` input (old anchors) at its start and an adopt
input at the save point. Checked: Jack's slot-10 and slot-13, the sweep's
prefix checkpoint, and two new 0.1.217 checkpoints written on top of an older
prefix (Moogle Dance, Drain Samba) all replay to their recorded state.

## Limits

- No original frame of a dance effect was compared; the anchor read and the
  write fields are what the evidence covers.
