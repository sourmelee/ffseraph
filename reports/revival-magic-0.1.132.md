# Raise, Arise and party KO recovery — 0.1.132

Started clean at `4a0293530f845dd1324123e6b91326ae5e626c65` (0.1.131).
Raise 9 and Arise 24 now complete original cast/use/effect actions and party
restoration. Other execution families keep their boundaries.

## Behavior and actual routes

Raise restores max(1,maxHP/16+Rand(max(0,maxHP/16))) with original signed word
arithmetic and a maxHP cap. Arise queues 9999 HP and caps it before native KO
clearing. It still consumes the native KO-clear random draw. Return clears
KO, starts action 16, clears dead/guard/status work, updates critical HP,
restores the original job model, removes both queued commands and initializes
ATB wait in original order. No new persisted state or instant turn is invented.

The actual source is the frozen Comet route at 7810: Sol's real cast knocked
Nacht out. No status/HP/MP/RNG/action injection is used. Four real menu casts
cover Raise, Arise and a repeat Raise on the revived living target. Raise
returns at 8124 with 64 HP and pays 22 MP once. Arise returns at 8212 with 1,010 HP,
pays 54 MP once and completes original EFD 14, target palette and black prelude.
The living-target repeat returns at 8452, queues no HP and pays its 22 MP;
a real enemy hit reduces HP during that interval. Nacht resumes attacking and
the route completes victory/results/field return at 8419. Actual recovery,
effect and final idle renders were inspected.

The independent old131 Raise failed image385802067792724778 reproduces before
rebuilding prefix2136887824972679237 at 7995, Map 1/generation14, MP 71. Capture
library/header/driver/command and input hashes are recorded separately. Altered
captures reject. Migration names only newly owned spell IDs 9/24; unrelated
boundaries and previous frozen outputs remain unchanged.

## Verification

All 183 Release CTest targets pass, zero failures, 1360.53s with four workers.
The new live target completes 19 full saved-input checkpoint replays
(12 unique states). The 211-spell survey admits 33 player IDs and retains 178
explicit family boundaries. Actual default lists still expose 111 entries.

Two independent fixtures execute 2,048 original ARM calls with zero NULL hits:
1024 spell phases and 1,024 KO-clear/ReturnBtlCharacter calls. They compare
complete normalized battle images, random draws, ordered callbacks, critical
flags, signed edge cases and both command ready rings. Expected images are
produced only by the original binary. Restoration fixture callbacks for
models/actions/ATB/auto-status/effect release are recorded; their separate
existing fixtures and real runtime adapters provide distinct coverage.
Both fixtures regenerate byte-identically. Retail EFD 43/EFD 14 and nested 279
have exact asset hashes; isolated execution samples visible pixels and
restores all effect owners. This does not claim Android GPU pixel parity.

## Source and preservation

Exact gameplay pin35d1207868f7ef3b072d0d529b5b08a56b4bdb96, presentation
c0cc6681b255aace4c8695688b418df374d21897 and menu
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain unchanged. Oracle committed
HEAD3b798b8beb6b3d5b587182600a2aa6cb926a14e8 has identical relevant Android
battle code; battle-script documentation adds Mobile distinctions only.
No newer update adopted. Oracle acquired external uncommitted changes after
the initial clean audit. Only immutable committed blobs were inspected; no
dirty source was read or imported. Smith02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc
remains clean. Neither sibling repository was modified by this milestone.
Native binary/decompile/harness/exporter/fixture hashes are in the new reports.

All 929 prior frozen artifacts and23 exact manifests are preserved, including
complete raw Git object checks. All four actual player save slots are unchanged.
Normal Slot 3 remains runtime 0.1.128, frame 13360, Map 1/generation 19,
state 3246270881843632667. Slot 4 is the separate Sol/Nacht level 30 lab.

Live enemy resurrection action 22, battle item consumption/Phoenix Down, mixed
KO cures, scripted resurrection, interception/refund and persistent effect
release remain explicit boundaries. Native enemy-side restoration fixtures
are not a completed live enemy-revival claim. Friendly physical target mode 0
and known field/story stops remain separate targets. Next choices are battle
consumables or Confuse/Berserk and command overrides. Local commit only; no push.
