# Map 2014 Bomb Self-Destruct

Starting revision `0d4b9fdb1959661e89a42e74140ac5b2d9d9a4bb`.
The reported 0.1.223 stop was spell 323 in formation 96 at frame 180108.

## Behavior

Magic record 323 starts bank-1 script 323. The script calls ATK_CAST
with the same magic record, then owns the target effect, caster HP
loss, and apply sequence. FFOracle
`40054778383c45c64c444536c5444e986958e3e8` specifies the payload
in `ffd/battle/magic.py` and the dispatch in
`docs/formats/battle_scripts.md`. The shared interpreter now admits
that script. The shared ATK_CAST resolver accepts its special-10 HP
payload and uses the existing mode-4 arithmetic. The record follows
its script entry, so the default action-32 Self-Destruct remains
outside the change. Party ability 178 already uses script 166.

The original ARM ATK_CAST routine matched all 42 spell-323 profiles
for the battle image and RNG draw count. The existing all-bank-1
payload survey now matches 110 of 113 records. The remaining three
guards are 328, 388 and 502. The original library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The regenerated local survey fixture SHA-256 is
`7b23e0cf8a3811823b7d5f06febac854fd0d30e1880655a35e9023edc32e981c`.

## Battle and return

The focused route player loaded `build/bomb-224/map2014-source.ffsave`
at layer 0, tile (3, 11), and requested the retail formation directly
through field-to-battle handoff. Bank 0 formation 96 contains Mud Golem
23 and Bomb 33. Normal Attack and Defend input brought Bomb from 95 to
25 to 9 HP so its AI selected Self-Destruct. The exact screenshot
session had no saved replay in the automatic stop directory.

Two Mobile runs and one Android run matched. Self-Destruct was queued
at frame 177378 and Bomb was KO at frame 177479, with three RNG draws
between those observations and state fingerprint
`17113567146560251534`. The battle was won and returned to Map 2014
at frame 178427. The native continuation has persistent fingerprint
`119159541689901782` and SHA-256
`b5128cb911e79efbf4a62bcac62edd571bbe125d9e914a4fe007423001f303d4`.
Results and input traces are under `build/bomb-224`. This validates
the encounter path. Main-story advancement and the full battle census
were outside the pass.

Four focused Windows CTest entries passed: shared action admission,
script payload, battle script runtime and native saves. All 21 launcher
saves matched their intake hashes. Both standard launcher scripts passed
the title-screen smoke test with the installed 0.1.224 executable.
Automatic stop entry 331 remains open.
