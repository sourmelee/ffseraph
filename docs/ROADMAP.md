# Reconstruction roadmap

Goal: a native PC version driven by recovered Dimensions engine logic.

Current status and provisional prototype estimates: [PROGRESS.md](PROGRESS.md).
Immediate priority: actual player state and one complete original action round
trip, connected to PC command input and presentation. The visual preview already
loads original sprites/animation and formation coordinates; it is not a battle
loop.

1. **Initial harness — completed, bounded scope.** Native build, original
   formation/BSC loading, mode-100 entry and instruction subset, explicit stops,
   synthetic and retail checks. This is the foundation for the proof, not the
   completed battle-execution proof.
2. **Original battle execution proof — in progress.** Parameter IDs 2..10 and
   enemy life-stat initialization from original tables now work. Mode-100 script
   1000 completes in the enemy-only fixture; a damaged-state fixture executes its
   phase-6 request and isolated end-fade path to the cleanup boundary. Party
   persistence/recovery is reconstructed in an independently tested snapshot API.
   Still recover
   the real party, additional actor state, flags,
   targets and action commands along the selected battle's path. Recover the
   frame stack and full scheduler before claiming waits work in real time. Execute
   script 1000 with the actual party and encounter state, with documented
   conditions and state transitions. Compare against original execution where
   possible. A script that merely terminates under a made-up fixture is not the
   acceptance criterion.
   Native scenario seeds and field-asset readers now expose a static candidate
   route to formation150; see [FIELD_EVENTS.md](FIELD_EVENTS.md). Execute its
   conditions/common calls and waits before treating the roster as established.
3. **One original battle with PC presentation.** Native input, rendering and
   audio; recovered ATB/action resolution, formulas, damage/status rules, results.
4. **Field-to-battle integration.** Reconstruct field events, movement and state
   transitions; boot through the opening chain and resume correctly after battle.
5. **Story progression.** Jobs/AP/abilities, menus, shops, saves, world map,
   chapter transitions and regression routes. Expand tested story coverage.

Before expanding a subsystem, recover its state layout and dependencies. Keep
source citations and confidence labels. Use fixed-width integers and explicit
arithmetic semantics instead of relying on Windows `long` matching Android.
Do not copy offset layouts between different binary builds without verification.

Keep the Toolkit for asset research, inspection and independent checks. Reuse
FFSmith components when their behavior is appropriate, but do not substitute its
approximate gameplay for unrecovered original logic. Native original-format
loaders are allowed in FFSeraph.

No whole-game completion date or percentage is established. Reassess feasibility
after the first real battle execution proof.
