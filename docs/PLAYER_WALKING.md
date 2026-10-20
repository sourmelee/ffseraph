# Live player walking

Current0.1.100 also follows real walking into formation4; its first enemy attack
retains the static palette service. See [random encounters](RANDOM_ENCOUNTERS.md).

Historical 0.1.99 implements the [random query](FIELD_RANDOM_REFERENCE.md) that
stopped the original walking checkpoint. Counter now continues to tick 8034
without that stop. The following preserves the historical 0.1.98 scope.

Map1 uses the existing original keyboard controller, live terrain/actor/event
collision and six-tick motor. Arrow keys move; Enter/Space interacts with the
original event selection and look path. The common270 pass-mask query executes
its own real event root immediately. Unrelated roots do not advance. A waiting
common retains its root for the normal pass; unsupported services remain pending.

Input uses the actual fbd0 age, foreground/synchronous event locks and mode gate.
Direction candidates consume the real field RNG, including Rand(1). Motor runs
once per frame; a completed step queues one0x13 and the original map-change
source. Common275 and original floor/poison predicates run at step completion.
Actual hazard damage remains an explicit unsupported service. World collision
ignores metadata unrelated to CheckMovePass, verified by512 original ARM runs;
wrapping, attribute planes and motor layer changes retain their existing limits.

The Counter and established routes retain the exact Map1 handoffs at7866/8226.
Holding Right24 ticks and releasing completes four steps at7892/8252, cell70,84.
Counter reverse walking reaches common262/block34/payload3920: target15. The
pending query and complete frozen state survive retry. The user independently
reached this packet at tick5378. There is no universal stop frame for free play.

Save journals reproduce movement and mid-step state. 0.1.97 compatibility uses
its exact old fingerprint. Only its known final failed walking input is omitted
at the verified Map1 handoff; every other checkpoint/boundary must reproduce.
Original files survive load unchanged. This is a PC compatibility path, not
Android save import or a general cross-version migration guarantee.

[Validation and source pins](../reports/player-walking-0.1.98.md).
