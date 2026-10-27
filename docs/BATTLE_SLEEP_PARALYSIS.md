# Sleep and Paralysis — 0.1.131

Sleep 29 and Basuna 10 now enter bounded native spell execution. Esuna 20 also
clears Sleep/Paralysis through the new status owner. Compatible enemy records
343/356 (Paralysis) and 373 (Sleep) share the family; their individual encounters
are not claimed as completed. The exact retail family is 10/20/29/343/356/373.
Esuna was already admitted in 0.1.130.

The family covers pure additions containing Sleep bit 0x800 or Paralysis bit
0x1000, plus compatible cure masks containing these bits. Existing basic
ailments may be combined. No HP damage, script, special handler, shared effect,
revival or persistent effect dependency is admitted. Other actual removed
ailments remain explicit boundaries. Basuna's 0x5e00 and Esuna's 0x5f7f masks
therefore cure the currently owned ailments, without silently clearing their
other unimplemented bits.

## Native lifecycle

Addition first preserves the existing basic status order, then clears guard
work, initializes the corresponding recovery timer to `CalcMyTimer/4`, sets
the accumulated recovery value to -25600, applies the bits and clears the
actor's command. The original guard and both ready-ring cleanup owners are
reused. Real persistent wait-effect payloads retain a pre-mutation boundary.

Cure intersects the requested mask with actual status. Paralysis clears timer
0x1c4 and accumulated work 0x22c; Sleep clears words 0x230/0x234. Each original
branch clears the command. Unknown actual bits reject before this owner mutates
anything. Existing poison cure semantics remain unchanged.

Full scheduler intervals run Paralysis, Sleep, then the existing poison work.
Dead, absent and hidden actors are skipped. Stop pauses these two recovery
checks. A due check consumes one original `Rand(10000)` draw. The accumulated
chance and signed comparisons preserve original arithmetic, including the
different hard thresholds: 80000 for Paralysis, 80008 for Sleep. Paralysis uses
boosted VIT; Sleep uses its raw MND word. Successful expiry clears the timer,
accumulated value and status, then requests the original wait-pose refresh.
The existing scheduler/menu mask blocks both ailments. No separate menu state
or invented duration is introduced.

The existing physical-hit path queues the original 0xc00 clear mask. Its owned
Sleep intersection now wakes the actor. Friendly physical target mode 0 stays
guarded; a real enemy hit verifies waking in the live route. A captured failed
friendly-target checkpoint still replays with exactly its existing boundary.

## Presentation and saves

Static enemies use original strength-64 tints, with Paralysis brown 0x804000ff
above Sleep teal 0x008080ff, then the previously owned basic tints. Stop retains
precedence and cures restore neutral. Original `sysanm.dat` entry 3 sequences
2/4 provide Sleep/Paralysis overhead markers. Existing GUI-owned decoded system
images are borrowed; no runtime texture or gameplay fingerprint state is added.

An independent old130 Sleep stop is fully verified before rebuilding its
successful prefix. Altered states reject. Family migration names only the five
newly admitted IDs. Generic old status and interval stops first reproduce the
old partial state and only migrate the first failed request when it is newly
owned. Gradual stone and other mixed/unowned requests retain their stop.

See `reports/sleep-magic-0.1.131.md`, `reports/sleep-magic-validation-131.json`
and `reports/sleep-magic-fixtures.json` for exact pins, original-engine fixtures,
complete saved-input replays and preservation evidence. Real Sleep/cure routes
and undamaged natural recovery are separate from explicitly isolated pending
Paralysis requests and retail effect probes. No player-selected Paralysis
spell, whole encounter for each enemy record or Android GPU pixel parity is
claimed. Preserve ordinary Slot 3 and the separate Slot 4 Sol/Nacht lab.
