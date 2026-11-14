# Map 2503 pot dialogue in 0.1.232

Stop 519 reached event 14, block 10, at frame 318626. Message 779 uses a
temporary work variable inside a character-name token. FFOracle
`94b763edcf02af689f900c1cd165d3afc747d149` models the inner token through
`GetReferenceVariable(0, 2, index)` and resolves it before wrapping the
story text. The runtime now uses that same field bank for story messages,
sentences, names, and choice titles.

The copied recovery 518 has SHA-256
`8a0c6aea3bdd5d459f291e58d6c1818611581fc3d57e7b7804155b448b71f3d6`.
The reproduction entered the room at (3,10) facing the pot and interacted
through ordinary confirmation input. With RNG seed 3 in the copied state,
both launchers reached the exact poison message with the correct member
substitution and returned field control at frame 317607. Native fingerprint
`3078915081766310085` matched on both. The unchanged recovery RNG exercised
the cure message instead and also returned field control on both launchers,
with fingerprint `10422812756572344857`. No player input journal was
available for the original stop.

Three focused FFSeraph tests and ten FFOracle menu-text tests passed.
The stop bundle and unpruned history are archived locally in
`build/stops-232`. No corpus admissions or campaign saves changed.
