# Underwater Temple statue puzzle and Styx approach

The route was verified on Android and Mobile assets with FFSeraph 0.1.271
at `d83f6fd0c25a05e30230266aeb42cd469ddc4369`. It started from copies of
the ordinary Map 1009 saves in `build/temple-269` and used headless
field, menu and battle inputs. The party and progression rates came
from the existing Chapter 4 route. Each stage has its own checkpoint and
log under `build/temple-descent-271`. The route never wrote to the
launcher save directories.

| Stage | Verified progress on both asset sets |
| --- | --- |
| Map 1009 to 1010 | Walk around the blocked tiles to the exit at (5,8). Arrive at (11,34), frame 916831, RNG 211245. |
| Map 1010 puzzle | Bring the east statue to the right slot, south to center, and west to the left slot. The original event opens the passage. Both routes reach frame 921324 with runtime fingerprint 16596890381681179260. |
| Map 1010 guard | Defeat Formation 147 through battle commands and return to the field. Battle ends at frame 923443 with persistent fingerprint 5437750363999272928. |
| Maps 1011–1012 | Speak with the mermaid on 1011 and take the upper exit. Win roaming Formation 143 on Map 1012 before reaching Map 1013. |
| Maps 1013–1015 | Pass through the Map 1014 save-point introduction and reach Underwater Temple 1F, Map 1015 at (10,21), frame 927722. The exact runtime fingerprint is 6847825848151077157 with 213591 RNG draws. |
| Styx approach | Heal through the party menu and walk to (9,7), beside the encounter trigger. Both copies reach frame 928477 with exact runtime fingerprint 39700812072476380 and 213718 RNG draws. |

The puzzle staging used the normal Select input on the active switches.
The copy of the route driver logs which puzzle flags were set by the
game. Two original encounter paths passed with rendered battle samples.
The first Android Styx probe reached Formation 148 and ended in defeat.
An attack-only retry after 26 group Cure casts reached the same defeat
on both asset sets at frame 936927, persistent fingerprint
4727143972882897417. Battle startup and defeat completed through the
normal engine. The victory path remains unverified.

The Map 1015 entry and Styx approach both have ordinary native saves
and separate exact bounded sessions. The native probe restored the
exact sessions and rendered each without a gameplay state change.
The first Map 1015 ordinary saves cross-loaded both ways and settled
at frame 927764 with persistent fingerprint 10167043049530084844.
The ordinary saves beside Styx also cross-loaded. From those saves the
same confirm inputs entered the reunion scene, reaching frame 928657
and runtime fingerprint 13179968948759400173 on both asset sets.

- Near Styx, ordinary: `build/temple-descent-271/{android,mobile}-styx-door/map-1015-walk.ffsave`
- Near Styx, exact: `build/temple-descent-271/{android,mobile}-styx-door/map-1015-walk.session.ffsave`
- At Map 1015 entry, before spending MP on recovery: `build/temple-descent-271/{android,mobile}-1014-exit/map-1015-route.ffsave`

The exact sessions use headless text layout 10. The ordinary files
are the checkpoints for desktop play.
