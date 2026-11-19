# Thunder Slash and Gale Crescent — 0.1.145

## Eye Gouge scripted action — 0.1.250

HIGH: retail bank-1 script 409 casts formula-8 physical damage on its preset
target. On a hit, an inclusive 0..70 roll out of 0..100 triggers a sure-hit
Flash (magic 72), which applies Blind unless locked or immune. An independent
ARM/FFOracle script replay and payload differentials matched for synthetic
actors, including hit, miss, threshold, lock and immunity; encounter-specific
damage and retail presentation remain unverified. FFSeraph's retail-script
regression exercises those paths with presentation waits advanced at test seams.

## Caustic Spittle scripted action

Retail bank-1 script 413 casts its own damage payload, then visits the preset
targets. Survivors receive Semislow (magic 425) and an independently
random-gated Poison (magic 28), including the hit-only effect when applicable.
The retail-backed runtime regression exercises lethal and surviving targets
and both sides of the inclusive Poison threshold, with visual waits advanced
at test seams. All 126 existing original ARM survey profiles for the three
payloads match battle state and RNG counts; the survey manifest pins ARM
binary SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
and harness SHA-256 `8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104`.
Independent original ARM whole-script scenarios also matched FFOracle on
lethal and surviving targets and the Poison threshold.

The copied map-entry continuation executes script 413 twice at frames
759099-759188 and 759567-759656, exits formation 114 to the field at 762021,
with enemy slot 5 at 0 HP and field result 3, and reaches story bank 4, map
300 after acknowledging the save host. A separate diagnostic save was then
captured at a stable field point. This is not an exact replay of the original
stopped battle or a completed campaign.

## Missing scripted action

Retail bank-1 script 414 queues MP damage equal to 12% of each preset target's
maximum MP, then independently rolls each target for a Confuse cast. A
successful cast can request effect 21 and clear the target's result bit when
MP damage is pending. The retail-backed regression checks both sides of the
inclusive random threshold, per-target MP values, status and result handling;
visual waits advance at test seams.
Independent original ARM whole-script scenarios matched FFOracle on per-target
MP damage and the Confuse threshold.

On the copied map-entry continuation, the MP formula executes at frame 757788
and script 414 ends at 757870. The next retained boundary is Caustic Spittle
(magic 413) in formation 114 at frame 759089. This is not an exact replay of
the original stopped battle.

## Decisive Shot scripted action

Retail bank-1 script 415 requests effect 72 and a fixed 9999 HP damage
formula against the preset target, clears modifier 7, then requests the same
formula against the caster before applying damage. The runtime regression
checks both pending HP deltas, result flags, phase count and zero RNG draws
while advancing visual waits at test seams.
An independent original ARM retail-script scenario matched FFOracle's target,
self-target, HP and RNG results; presentation was not a full gameplay replay.

On the copied map-entry continuation, the two formula packets execute at
frames 756814 and 756831, and script 415 ends at 756844. Formation 115 exits
to the field at 757201; the next retained boundary is magic 414 in formation
114 at frame 757778. This is not an exact replay of the original stopped battle.

## Doubleshot scripted action

Retail bank-1 script 416 requests effect 73, then executes six preset-target
physical attacks, each with attack modifier 5, a damage phase and a seven-frame
wait, before clearing the modifiers. The retail-backed runtime regression
checks the six packets, target, phase and wait counts at scheduler test seams.
An independent original ARM retail-script scenario matched FFOracle's six
physical packets and RNG count; its detached script has no APPLY, so it does
not by itself verify parent-command damage application.

On the copied map-entry continuation, the six packets execute at frames
756099-756144 and the script ends at frame 756153. The first subsequent
retained boundary is Decisive Shot (magic 415) at frame 756631. This is not an
exact replay of the original stopped battle or a completed encounter.

## Standalone scripted party actions

With an explicit target, party Attack, magic and item requests now use the
existing `SetPlayAction` owner even when the actor has no pending action. The
fresh path starts an action and hides the actor's status display; a pending
actor retains the nested-action path. This follows `BSC_SetAction` and
`SetPlayAction` in `libjniproxy.so_new.c` and `ffd/battle/action.py`. Default
target selection and missing live owners remain explicit boundaries.
An independent original ARM probe of the retail Attack instruction with an
idle party actor confirmed the target, pending slot, action stack and sequence;
presentation calls were stubbed.

The copied map-entry continuation executes a standalone party Attack at
frame 755511 and resumes its script at frame 755525. It next retains
Doubleshot (magic 416) at frame 756091 in formation 115. This continuation is
not an exact replay of the original stopped battle or a completed encounter.

## Blindga scripted action

The related retail action scripts 417 and 419 use the same target loop and
shared owners. Script 417 (Cursed Miasma) casts Stunner (magic 229) and plays
effect 1/75; script 419 casts Silence
(magic 5). Formation 113 uses the sure-hit modifier, formation 115 marks each
target, and the remaining branch uses each script's own random threshold and
result handling. Script 419 also requests a hit-only effect on successful
targets. Their payloads are covered by the original ARM script-payload
fixtures. The retail-backed runtime regression includes the branch thresholds
and their immediately adjacent values.

Retail bank-1 script 418 is admitted to the existing shared action-script
owner. In formation 113 it visits each preset target, uses the caster's
sure-hit attack modifier, and casts Flash (magic 72), which queues Blind only
when the target is eligible and not immune. The other formation branches
remain in the retail script. Native `BSC_SetAttackStatus` and `IsMagicHit`
show that this modifier avoids the hit RNG draw; the status is not a direct
payload of magic 418 (`libjniproxy.so_new.c`, BSC_SetAttackStatus and
IsMagicHit; `ffd/battle/script_attack.py` and `magic.py`).

The retail-backed runtime regression exercises four targets, immunity,
formation 113, formation 115 and the random-gated branch, script-frame and
parent-action retirement. It advances visual waits at explicit test seams;
it is not a full scheduler, effect-rendering or gameplay replay. Flash payload
handling is separately covered by the original ARM script-payload fixtures.

A copied map-entry recovery was driven through the actual field and battle
runtime: the baseline retained Spell 418 at frame 751801. With this change,
four Flash calls completed at frames 751825–751834 and the action script
ended at 751881. The same continuation retained Spell 419 at frame 752354.
This is a new route from the recovery, not an exact replay of the earlier
battle snapshot or a completed battle.

On the same copied-save route, script 419 cast its four payloads at frames
752373–752382 and ended at 752454; script 417 cast at 752735–752744 and ended
at 752816.

The desktop battle renderer previously stopped on the copied route at frame
752749 when effect 1/75 used animation orientation 4. Battle effect animations
now use the shared eight-way `MtxGraphics3D::Flip` basis (HIGH: original ARM
orientation fixture); original ARM uses identity for values outside 0–7. A
fresh copied-save continuation rendered every active battle effect, including
136 full battle render frames while effect 1/75 was active, and reached map 300
at frame 769222. This is not a replay of the screenshot's exact battle or a
claim of original GPU pixel equivalence.

## Upheaval scripted action

Retail bank-1 script 412 uses the shared action owners. Formation 113 selects
the first target, marks it, and requests a zero-valued formula attack; other
formations cast magic 412 on the preset targets. Both branches request effect
77 and retain the scripted shake, waits, damage phase and completion sequence.
The retail-backed runtime regression exercises both branches with visual
waits advanced at test seams, not full effect-rendering conformance. The
default branch's payload matches 42 original ARM survey profiles, including
state and RNG, from `build/script-payload-all-arm.txt`; the survey manifest
pins ARM binary SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
and harness SHA-256 `8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104`.
An original ARM `bscatk` check of the zero formula preserves pending HP,
sets result bits `0x19` and consumes no random draw; APPLY remains a
separate scheduler request.

The copied map-entry continuation executes the formation-113 formula packet
at frame 752981 and ends script 412 at 753064. It next retains bank-0 script
132 at opcode 0x38, frame 753070. This is not an exact replay of the original
stopped battle or a completed encounter.

Thunder Slash (magic 158, F-Ability category 16, base 9 MP) executes bank 1,
script 158, record [121688,121738), entry 121696. It resolves the original
chosen target, installs impact override EFD 4:51, invokes direct Thundara 27
at power 80, sets physical power 100 and its element override, rotates the
target palette yellow, then requests the original command 1 weapon action.
The parent action survives while the physical child runs. After the actual
effect wait it restores the palette, clears the impact-active byte, resets
power and modifiers, yields through F5/F6 and ends. Stale impact parameter
words remain as in the original. The sole 9 MP payment belongs to the parent.

Gale Crescent (magic 159, category 16, base 7 MP) executes bank 1/script 159,
record [121738,121859), entry 121746. Its original resolved target count feeds
integer 145/count and a maximum power of 72 (not a minimum). Division by zero
follows the original zero result. The script applies wind element 32 and the
ignore-row flag, invokes physical ATTACK sub-operation 0, plays actor motion
EFD 1:24, waits 45 frames, plays hit-only wind impact 4:130, waits 12 frames,
sets a green target fade, waits 14 frames, restores the palette and finishes
through the original effect wait/F5/F6/END. Its global modifier remains until
the next script start, as the record contains no clear-modifier packet.
There is no fabricated weapon child or second MP payment for Gale Crescent.

Only these exact retail family shapes and live bank 1/mode 4 record ranges
receive new physical, impact, power, target-palette and party-Attack services.
The direct magic service admits exact Thundara 27 here; the earlier Mega Raise
path stays separate. Direct physical damage uses original weapon parameters,
resolved/reflected targets, source attribution, hit/damage/status owners and
native override cleanup. Party BSC Attack requires an actual pending parent,
valid action depth/pass and explicit original target. Other commands, default
target selection, ATTACK steal/sub-operations and unrelated scripts stay guarded.

Gale's borrowed actor motion leaves Sol at native rotation 360°. The actor
raster now supports unit-scale model rotation using original Translate/Flip/
RotateRad order and the pinned 721-word sine table. Native Android geometry
checks 336 profiles across the real spin/falloff, mirror facings and angle
edge cases. Matrix basis/anchors compare exactly; translated sprite corners
allow at most 0.000062 canvas pixels of float accumulation difference.
Nearest texel sampling, clipping, alpha and palette math share the existing
desktop raster. Whole turns use the old flat path without resetting native
state. Per-part rotation, non-unit scale and quarter-turn facings remain
boundaries. This does not assert original GPU or texture-filtering parity.

Four independently regenerated original ARM fixture sets exercise 5,856
top-level calls with zero NULL hits: 1,024 direct physical/Thundara/override/
power/party-child/count-prefix profiles; 704 cost/casting profiles; 96 palette
profiles with 4,800 complete controller/texture frames; and 336 actor geometry
profiles. Whole normalized battle images, RNG use and ordered services compare
where applicable. Casting fixtures record the external StartBattleScript
request, and palette fixtures use allocated original-layout image lists with
GetTexture as the resolver. Geometry records glLoadMatrixf while all matrix
arithmetic executes natively. Debug _sprintf is a recorded seam. Real input
separately proves script-stack entry, parent/child scheduling and continuation.
Synthetic fixture calls are not claimed as full live or GPU execution.

Before implementation, the unchanged 144 library, 112 headers and unchanged
frozen helper captured both original failures at frame 7638, before payment
with 111 MP. Complete failed-state fingerprints verify before rebuilding a
successful prefix; tampered states reject. Real menu continuation spends
111→102 MP on Thunder Slash, then 102→95 on single-target Gale; the separate
two-target Gale route spends 111→104 MP. Thunder executes 15 script packets,
single-target Gale 19, and two-target Gale 18. Damage is applied to real HP,
parents and script frames retire, results complete and the field becomes
controllable at frames 8066 and 7852. All battle frames of these continuations,
including the visible spin and results, must render without field fallback.
Every saved checkpoint file is read/checksummed; only identical entire files
are deduplicated before complete journal replay. No HP, RNG, inventory or
party injection supplies these live outcomes. Three retail effect probes run
every active frame and return object, animation and controller counts to their
baseline. Six inspected snapshots show weapon child, lightning, wind, palette,
results and field return.

The initial visual inspection caught the unsupported actor-rotation fallback
after a successful Gale cast. The incomplete regression run was stopped;
the corrected build is validated by a fresh complete run. Early palette
fixture setup used the wrong local object-pool start, and an effect probe
sampled too sparsely; the tests were corrected to use the original object
handle and every active effect frame. No original expected output was edited.

All 2,346 earlier artifacts and 36 manifests preserve working and raw Git
bytes. The four actual save files stay unchanged, including normal Slot 3
(frame 13360, Map 1/generation 19) and the level-30 Sol/Nacht lab in Slot 4
with World Map catalog-only. FFOracle commit f2b061fcabb7b15fe212040406983e415ed1e5f7
and Smith commit 02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc stay read-only.
Gameplay/presentation/menu pins remain exact. The newer committed field
camera/backdrop/screen work and Memorandom correction remain opportunities
for separately verified milestones. No moving worktree supplies code or
expected data. Other F-Abilities, field use, Runic/refunds and Auto-battle
remain bounded. Final counts and hashes are in the report and manifest.
