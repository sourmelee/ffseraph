# From the gryphon landing to Kokkol

The campaign continued on FFSeraph **0.1.279** at engine commit
`36db30755b7e7ba91104d6ff0f9f95cfe48f662a`. It started from the
[ordinary gryphon-landing checkpoint](temple-return-279.md) on world
Map 1, story bank 5. Both asset sets used real walking, interaction,
dialogue and battle inputs, with ordinary saves between route sections.
Both copies retain the earlier campaign’s 20× reward rates.

| Stage | Result on both asset sets |
| --- | --- |
| Kurgis | World-map event 6 led to Map 100 after Formation 156. Controllable at frame 950240. |
| Southern Umberwood | Returned to the world map, entered Map 200 via event 19, and completed the first Dark Knight scene. Controllable at frame 952318. |
| Inner Umberwood | Reached Maps 201 and 202 through the forest exits, then reached Map 203 at frame 959706. Cleared Formations 21, 18, 21 and 11. |
| Northern gate | Cleared Formation 22, then spoke to the Dark Knight at Map 203 event 2. Returned to the world map at (56,70), frame 962628. |
| Aulë | Reached Map 300 at frame 962876 and entered Kokkol’s house, Map 301. Event 2 accepted the missive and returned control at **(10,6), layer 0, frame 965180**. |

Kokkol’s audience sets flag bank 1, page 2, index 224. FFOracle’s
independent save decoder confirmed the transition from clear to set and
confirmed the bit survived both cross-asset reloads. Party, member,
inventory and wallet records matched before and after the audience and
after cold load. The two ordinary post-audience saves share persistent
fingerprint `12756791404076123193`.

Each exact session independently restored with runtime fingerprint
`8140316216710638125` and 223570 RNG draws at frame 965180. Ordinary
cross-loads in both directions settled at frame 965222 with persistent
fingerprint `6652170163477613547`. All four reloads rendered 640×384
field frames. The route also sampled battle rendering for each natural
encounter. No unsupported operation stopped either route. No engine code
changed. The automated route and reloads were the verification for this
milestone. Manual play and a full CTest run were outside this pass.

## Local evidence and reproduction

Ordinary desktop checkpoints are
`build/dwarf-route-279/{android,mobile}-chief/map-301-talk.ffsave`.
The `.session.ffsave` siblings retain the exact audience sequence with
headless text layout 10. Route logs and reload renders are under the same
build directory. The ordinary saves have these SHA-256 values.

- Android `6e6eb2d70adbc1fbd3243f4ffc238bce3415945306eaa5a9233a2d43ddc4123f`
- Mobile `a5cc5fd6c5041aa57b8edebfd271708a8a878297fe5b15a6323480a6dc384d04`

The local `walk.exe` uses `build/temple-return-278/continue.cpp`.
`walk-and-talk.cpp` keeps walking after ordinary encounters before
confirming the story interaction. Each run starts from the matching
ordinary output of the previous step. Directions are 0 up, 1 down,
2 left and 3 right.

| Starting point | Input | Endpoint |
| --- | --- | --- |
| Gryphon landing | `0033300000000033` | Kurgis |
| Kurgis entrance | `1` | World map (54,91) |
| World map (54,91) | `220000000` | Map 200 |
| Map 200 entrance | `00033333333303030300000000000222222` | First Dark Knight scene |
| Map 200 after the scene | `222222222` | Map 201 |
| Map 201 entrance | `2121122112112222222121121112222222000202000200000030333333333333333` | Near the north exit |
| Map 201 north exit | `000` | Map 202 |
| Map 202 entrance | `0000000002222200000000003333333000` | Map 203 |
| Map 203 entrance | `000333333333333033030000033300000000000`, interact | Dark Knight dialogue |
| Map 203 after the dialogue | `000` | World map (56,70) |
| World map (56,70) | `0000000000` | Aulë |
| Aulë entrance | `000000000000003333330000` | Kokkol’s house |
| House entrance | `00000000`, interact | Kokkol’s audience completed |

A separate Kurgis branch opened the optional rift to Map 1100, story
bank 3. It was recorded independently. The bank 5 route resumed from
the Kurgis entrance checkpoint.

Kokkol directs the party to Castle Falgabard through the eastern cove.
That is the next story segment to verify.
