# Optimize and Remove All, 0.1.122

In the Equipment slot screen, O runs Optimize and R runs Remove All. Both actions
return to slot navigation with a notice. The buttons are available only on slots,
not while comparing candidates. Existing manual equip, sorting, member selection
and cancel paths remain intact. New openings record journal kind9; historical
kind7 retains the manual-only121 capability and exact checkpoint behavior.

Optimize uses the original strongest-first lists, dominant-hand order, equipment
locks, dual-wield comparison and real shared-bag exchanges. Capacity preflight
checks every equipped stack, including locked slots. A full stack refuses the
operation. Its two refreshes can temporarily lower maxima, but original current
HP/MP are restored capped by the final maxima. The special dual-wield fallback
compares a single weapon with the two one-handed candidates using original
integer arithmetic. Dominant-hand pass locks and member aliases retain native
behavior.

Remove All uses the original capacity test, including the extra space required
for two identical hand items. Locked slots participate in preflight but are not
removed. Successful removal refreshes the original member alias; refusal stays
navigable with the original error sound. An empty or entirely locked loadout can
still return native success. The C++ boolean success is the inverse of the
original EquipTakeOffAll scalar result.

The independent fixture executes1536 original ARM calls:512 removal predicates,
512 Remove All operations and512 Optimize calls. Complete two-member and
all-three-bag images, result values and ordered refresh/sound inputs match.
There are394/118 Remove All successes/refusals and433/79 Optimize results,
including58 alias refresh cases. Explicit examples cover weaker dual-wield
fallback, stronger-pair acceptance, dominant-hand lock quirks and preservation of
HP70/MP40 through an interim HP20/MP10 refresh.

Fixture SHA256:
`ac88088a8c283f6109a2c0901a1fd78cde0fc21d6f09c4f55fcd189a412d3b8a`.
The original binary, harness and existing menu pin remain unchanged. Full stat
refresh is an explicit isolated service seam in the new native fixture;
production uses the established real equipment/passive/magic refresh chain.
The new desktop keyboard controls are presentation/input adapters. No whole
EquipFunc/widget/GPU image parity is claimed.

The Sol/Nacht debug flow exercises both actions on each real member and confirms
conservation of bag-plus-equipped counts. Active equipment saves, field return
and resumed walking replay completely. Separate original fixtures verify full
stack refusals and native corner cases. Existing menu, Magic, ordinary saves,
integer nearest-neighbor rendering and unsupported story boundaries are retained.
