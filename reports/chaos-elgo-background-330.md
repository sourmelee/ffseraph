# Chaos Elgo background drawing

The Android 1.2.0 portable route started from a copy of File 24 at
Map 1699, frame 2704944. It brought Diana into the active party via
Row, won Elgo's battle (formation 11), won the immediately following
scripted battle (12), and healed at the orb. The original File 24 was
preserved.

Formation 13 reached its original `BG_EFFECT` call (bank 4, entry 232).
The battle simulation already ran the controller, but the 0.1.329
renderer refused the live handle. The first render sample after the
effect bound exposed the stop. The pre-formation session is preserved at
`build/final-24/nil/battle-start.session.ffsave`, frame 2736908.

Android `BattleClass::DrawBtlBg` draws texture 12, then the controllers
at +0x28 and +0x30, then the background tint. `BattleDraw` applies its
back-attack matrix later, and its sorted effect pass excludes controllers
whose manager byte is clear. Both draw passes now follow that ownership.
This extends the existing scheduler and release support described in
[the 0.1.310 report](battle-teardown-background-310.md).

The five focused Release tests passed: battle rendering, effects, weapon
atlas, main tail, and script runtime. The new draw test checks both slots
in reverse allocation order, back-attack exclusion, read-only rendering,
and rejection of an invalid handle. The draw order comes from the original
Android function. This patch adds no new ARM execution vectors.

The same native path passed the failed raster and won formation 13,
returning to Map 1699 at frame 2754657 (persistent fingerprint
`15165762933310230262`). Local route evidence is under
`build/final-24/nil-330`.
