# Reconstruction roadmap

Goal: a native PC version driven by recovered Dimensions engine logic.

Current status and provisional prototype estimates: [PROGRESS.md](PROGRESS.md).
Immediate priority: native opening field state, then complete player actors and
the FFOracle-defined battle kernel. The visual preview already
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
   All2,137 FFOracle BSC fixture cases now pass natively; this does not cover the
   complete VM or its battle services. Establish the real party and implement
   additional actor state, targets and actions from the recovered FFOracle models.
   Port the verified frame stack and scheduler before claiming real battle waits. Execute
   script 1000 with the actual party and encounter state, with documented
   conditions and state transitions. Compare against original execution where
   possible. A script that merely terminates under a made-up fixture is not the
   acceptance criterion.
   Native scenario banks, image bootstrap, palette/fade waits and field dispatch
   reach map0/event1/block3's narration53; common0x105/110/118 run during the waits.
   See [FIELD_RUNTIME.md](FIELD_RUNTIME.md) and [FIELD_RESOURCES.md](FIELD_RESOURCES.md).
   Native English narration/font presentation now works in a separate window;
   confirmation continues to image-effect0x25 at event3/block3. Next implement
   its original playback/live resource lifecycle (asset preparation now works;
   see [FIELD_EFFECTS.md](FIELD_EFFECTS.md)), field rendering and subsequent common
   events0x104/107/101 with map transitions to prove the live party.
3. **One original battle with PC presentation.** Native input, rendering and
   audio; recovered ATB/action resolution, formulas, damage/status rules, results.
4. **Field-to-battle integration.** Reconstruct field events, movement and state
   transitions; boot through the opening chain and resume correctly after battle.
5. **Story progression.** Jobs/AP/abilities, menus, shops, saves, world map,
   chapter transitions and regression routes. Expand tested story coverage.

Before expanding a subsystem, consume FFOracle's existing recovered specification
and vectors. The test transport already imports all3,727 records;1,590 remain
unimplemented. Do new source/binary research only for actual gaps. Keep
source citations and confidence labels. Use fixed-width integers and explicit
arithmetic semantics instead of relying on Windows `long` matching Android.
Do not copy offset layouts between different binary builds without verification.

Keep the Toolkit for asset research, inspection and independent checks. Reuse
FFSmith components when their behavior is appropriate, but do not substitute its
approximate gameplay for unrecovered original logic. Native original-format
loaders are allowed in FFSeraph.

No whole-game completion date or percentage is established. Reassess feasibility
after the first real battle execution proof.
