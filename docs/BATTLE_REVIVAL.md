# Battle revival and KO recovery (0.1.132)

Raise 9 and Arise 24 use original White Magic lists, targeting, costs and
cast/use/effect actions2/11/12. Only pure KO-removal records in the bounded
White family are admitted. Arise's special1 queues 9999 HP; no other special
formula is enabled. Raise has no separate pending HP delta.

Native ClsStatus restores HP before clearing the KO bit. Normal party recovery
adds max(1, maxHP/16 + Rand(max(0,maxHP/16))) and caps at maxHP. Signed word
wrap/truncation, a zero RNG bound, and the signed result-flag full-heal branch
match original execution. Arise first applies its full-heal queue and still
uses that native KO-clear draw. ReturnBtlCharacter clears KO, starts action 16,
clears guard/dead status work, updates critical HP, restores the job model,
removes both queued commands and initializes normal ATB wait. Auto-status,
model and ATB callbacks use existing owners. The character receives no
invented instant turn or new serialized state.

The independent pre-change Raise stop was captured using the old131 core and
matching header. Loading first reproduces the complete failed image and exact
boundary, then rebuilds the verified prefix before the newly owned request.
Only Raise/Arise family stops migrate. Unrelated old stops remain unchanged;
modified checkpoints reject. The source KO was caused by a real Comet cast in
the existing Sol/Nacht lab route. No live state is injected.

Four real casts cover Raise, Arise and Raise against an already revived target.
Nacht's restored model is checked against his original member/job data. He
executes a real attack and the party completes victory/results and field
return. The repeat Raise pays its cost and queues no HP delta; actual enemy
attacks continue during the route. Arise exercises its original black prelude,
white target rotation and restoration. Every new checkpoint is fully replayed.

Two independent fixture families compare 1,024 spell phases and 1,024 KO-clear/
return calls against the original ARM binary. Complete battle images, RNG,
callback order and both ready rings are compared. Action/model/ATB/auto-status
callbacks are recorded in the isolated restoration fixture; their existing
native fixtures and actual live adapters supply separate evidence. Retail
EFD 43/EFD 14 effects and nested EFD279 have asset hashes, isolated execution,
visible raster samples and owner cleanup checks. No Android GPU pixel parity
is claimed.

Enemy-side native restoration is compared in fixtures; live enemy appearance
action 22 remains a boundary. Phoenix Down and other battle consumables retain
their consumption owner. Item magic, mixed KO cures, resurrection scripts,
Reflect/Runic, persistent effect release and unowned actual status bits remain
explicit. Existing field revival is a separate implementation and is unchanged.

Exact source/fixture hashes, replay counts, all 183 regression targets and
preservation evidence are recorded in reports/revival-magic-0.1.132.md and its
fixture manifest. All four real save slots and earlier frozen proofs stay
unchanged. FFOracle/FFSmith are read-only; no moving tree was consumed.
