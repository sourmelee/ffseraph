# Underwater Temple Temptation and guard route

FFSeraph 0.1.269 starts from 0.1.268 at
`cb12341e9f169e149047de15a1938706aaba4ece`. FFOracle authority
`b913dbefd22cb44987d5195b772adb431a9007ab` remains read-only.

## Shared action admission

Both Map 1004 prefixes restore at frame **911484**, runtime fingerprint
**5630011332369963949**, RNG **210054**. On 0.1.268 one neutral
input reproduces the stop before spell **437** starts the script.
The retail Temptation record uses bank-1 script 437 and queues Confuse
(`0x400`) through the ordinary magic payload. It has zero MP cost and
no HP/MP damage payload. Script 437 already fits the shared BSC owners
for fades, target save and restore, per-target random branches, effects,
ATK_CAST, damage, apply and action end. 0.1.269 admits the reviewed
record to that runner.

The original Android ATK_CAST images for all **42** spell-437 profiles
from `tools/export_script_payload_arm.py --all` match FFSeraph, including
RNG count. These cover one or two targets, hit, miss and immunity. The
original Android library SHA-256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The retail `bsc.dat` SHA-256 is
`2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1`.
The script uses the FFOracle BSC and status contracts in
`docs/formats/battle_scripts.md` and `docs/formats/battle_resolution.md`.

Both live replays execute the action from frames **911494–911592**.
Four living targets receive the visual effect. One cast branch queues
and applies Confuse to party slot 1. The action consumes six RNG draws,
preserves the guard's 468 MP, and queues no HP damage. The two fade
waits and the damage and apply phases complete. A sampled action frame
renders on both asset sets. The new optional live CTests consume the
preserved checkpoint through `FFSERAPH_TEMPTATION_CHECKPOINT`.

The existing whole-corpus probe ran **4,580** fixed contexts. The one
observed change since 0.1.266 is spell 437's spell-source entry, which
advances from the family guard to the animation service. The three
isolated bank-1 script profiles retain two yields and one absent hook.
The full action and victory are verified by the live route. Learned
admissions and other observed contexts are unchanged. The raw results
are in `build/temple-269/corpus-probes.jsonl`.

## Campaign continuation

This is the copied Chapter 4 route, with its existing 20× reward rates.
Both asset sets win Formation **147** and regain field control on Map
1004 at frame **912508**. The exact runtime fingerprint is
**10551736845270139485** and RNG draws total **210393** at that point.
The native probe settles at frame **912537**, persistent fingerprint
**16313694482156432216**. Both stable saves and renders are in
`build/temple-269/{android,mobile}-first/`.

| Segment | Input | Endpoint on both asset sets |
| --- | --- | --- |
| 1004 | Two tiles up | Map 1005, frame 912609 |
| 1005 | One tile up, talk to the mermaid, then walk five tiles up from the resulting save | Map 1006, frame 912864 |
| 1006 | `200022000000033311` via the reachable passage | Map 1007, frame 913288 |

Direction strings use 0 up, 1 down, 2 left and 3 right.
Map 1007 is Underwater Temple 3F. Its ordinary and bounded native saves
are in `build/temple-269/{android,mobile}-1006-exit/` at **(15,5)**,
layer 0, with runtime fingerprint **6423310967989506926** and **210447**
RNG draws.

The first attempt at the third Formation 147 guard ended in a defeat.
From the ordinary Map 1007 save, the copied party used one Elixir on Dusk
and twelve group Cure casts through the normal menu. Dusk's HP went from
9 to 4841 and he paid 48 MP for the casts. Both recovered saves have
runtime fingerprint **18261573316583580437** at frame **913415**.
Seventeen steps down and an interaction start the guard fight.
Both copies win and return at **(15,22)**, frame **915774**, exact
fingerprint **258301615722064012**. The defeat traces and the recovery
checkpoints remain in `build/temple-269`.

Two steps down reach Map 1008. The mermaid is reachable by walking
`11113333333` and talking up. Five steps up from that copied save
reach **Map 1009, Underwater Temple 3F**, position **(5,14)** on
layer 0, frame **916341**. Both assets match runtime fingerprint
**9511357354099943256** and **211214** RNG draws. Both exact sessions
restore and render. Both ordinary saves cross-load and settle at frame
**916383**, persistent fingerprint **16692188443926220767**.
The final checkpoints are in `build/temple-269/{android,mobile}-1008-door/`.

All **nine focused Release CTests** pass. They cover the shared action
guard, live Temptation on both asset sets, BSC runtime, ARM payload and
automatic status contracts, native saves and archived replay. The route
used headless input and sampled battle rendering. Manual play and a
complete campaign run remain outstanding.
