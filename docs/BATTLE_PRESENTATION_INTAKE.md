# FFOracle presentation intake — 0.1.83

## Scope and authority

The user requested a review beyond FFOracle0.13.0, prioritizing the first
field → battle → field cycle. The clean committed FFOracle0.19.0 checkpoint
`c0cc6681b255aace4c8695688b418df374d21897` includes substantial new Android
battle presentation evidence introduced in0.17.0. Its600 ARM vectors cover
movement, resting poses and effect-bound actor poses,200 each.

Equipment rules added in0.19.0 (248 vectors), Mobile asset-port tooling and
workbench changes are deferred. No FFSmith implementation was imported.
The event-VM/battle-core contracts, `ffd/field/` and all `field_*` fixtures
are unchanged from0.13.0. The pending field-return lifecycle therefore still
uses the same authoritative semantics; no new research blocker was found.

`tools/freeze_battle_presentation.py` reads exact committed Git objects, never
the sibling working files. It pins six source/contract/fixture files, verifies
four important unchanged field-return inputs and creates a lossless FOV1
transport using the existing importer. A mismatching cached input or manifest
fails explicitly. [Hashes and inventory](../reports/battle-presentation-intake.json).
The prior gameplay fixtures remain frozen and unchanged. This is a scoped
extension of authority, not a silent replacement of existing expectations.

## Native behavior

The real forward/home callers now share `moveBattleActorTo`, the original
MovePos scalar operation: signed saturating float-to-int conversion, fractional
coordinate equality, movement lock, automatic `abs(dx)/12` duration, the
INT_MIN negative-duration quirk, explicit durations, instantaneous jumps,
party/animated-enemy facing and walk animation13. Home/reference coordinates
remain the caller's responsibility. A jump preserves existing movement work,
as the original does. Forward movement keeps its end-animation -1.

The live object manager calls the same `execBattleModel` tested by the vectors.
It captures the drawing transform before movement, interpolates with fused
float32 multiply-add, changes the end pose one call after arrival, advances
only an enabled embedded animation and increments the execution counter even
when object execution is disabled. Pool traversal, ownership validation and
unsupported-state preflight remain in the existing manager.

The new replay checks all200 movement records, each return value and complete
0x1b8-byte object image at every recorded frame. The adapter projects initial
source colour into the native owner's existing packed colour; MovePos/Exec do
not modify those source floats. Unrepresented, untouched bytes retain their
initial fixture contents. Expected bytes and delta runs are never rewritten.
The other200 resting-pose and200 bound-object records remain explicitly pending.
This is not whole-presentation or whole-action conformance.

Two further source/contract corrections apply to the actual battle drawing:

- Bound actor animation time uses fused multiply-add. A focused cancellation
  case distinguishes the original small nonzero result from separate rounding.
- Preserve the raw object-facing value until drawing. Values8/9 and all values
  outside1..7 are identity; axes1..3 retain their original mirrors. Actor
  quarter-turns4..7 remain explicit unsupported rendering boundaries.

Existing rotation/scale/part-transform limitations remain explicit. These
focused presentation checks do not promote the200 bound-object vector family.

## Live boundary and next step

The opening regression retains the same real scene and encounter at5302/Map300,
after EndBattle/PaletteSync and before same-frame ChangeMainFunc. Sol's persistent
HP10/MP21, enemyHP23, result0x200 and RNG144 are preserved. This intake does not
claim field re-entry or advance a stopped program counter.

Next: BattleSceneEnd/FieldSceneInit in the retained frame, then original
0x10003 reload. Rebuild event roots from persistent state; no old event script
survives battle return. This remains ordinary native implementation.

See [validation](../reports/battle-presentation-0.1.83.md).
