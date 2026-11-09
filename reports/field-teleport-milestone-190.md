# Field Teleport handoff in 0.1.190

The field Magic menu can dispatch Teleport through the original item-event
path. A valid cast plays the two selection sounds, dispatches event 3,
pays its base 15 MP, and closes the menu without a party target picker.
Common 266 suspends new event starts. The already queued common 265
runs the authored animation and uses the live DungeonReset words for its
return destination. The map load clears the start gate.

FFOracle supplies the menu, field scheduler, and attached-effect contracts
in `docs/formats/field_use.md`, `ffd/field/scheduler.py`, and the effect
keyframe model. The attached animation uses the existing affine sprite
rasterizer for scale, rotation, and additive blending. Asset admission
is limited to the verified effect 4/50.

## Verification

- The integrated fixture replayed a copy of Save 5 through frame 76033 on
  Map 902. It then used an explicit Debug White Magic loadout and a synthetic
  DungeonReset destination on Map 1. Normal desktop menu input cast Teleport
  at frame 76067 and the field reached Map 1 at frame 76155. MP fell from
  111 to 96. The event root and event-start gate cleared on the destination.
  Field controls returned at frame 76168 with state fingerprint
  `10690002421946893768`.
- The live fixture rendered the warp and reached state fingerprint
  `15522339331847926363`. The independent attached-animation check draws
  the full 66-frame playback, observes visible pixels on 63 frames, and
  verifies effect-object release.
- An absent destination leaves the spell unavailable and preserves MP.
  The original world-map destination, Map 2, reached the map loader during
  integration and hit its missing background-animation binding. The
  menu now keeps destinations with that unsupported background disabled.
  The guarded Map 2 trial left MP at 111 and started no field event.
  Old journals retain their historical Magic-menu behavior during replay.

## Debug battle recheck

The same 232 Android Debug battle trials as the 0.1.183 audit were rerun
on 0.1.189. There were 104 completed turns, one Memorandom menu handoff,
and 127 stops. Of those stops, 122 were at spell-family admission and
five reached a more specific script or palette boundary. The 4,580-case
battle census and its story metrics are unchanged by the field handoff.

This milestone covers field Teleport to a supported destination. Battle
Teleport and the Map 2 return require the escape and world-map owners.
The copied fixture does not advance the retail story or alter the live
save slots.
