# FFSeraph0.1.78: complete the real first enemy action

Implemented 2026-10-09; finalized 2026-10-10.
Starting HEAD28e50b3274857d269054451789169ca7a8974bd4.
Ending HEAD is the commit containing this report:
`git log -1 --format=%H -- reports/battle-damage-0.1.78.md`.

The live New Game encounter advances4369→4393/Map300/formation150. Damage
presentation commits the queued8 HP hit, ReflectionDamage changes Sol71→63,
return action16 and parent17 finish, and the actual enemy script/formation
monitor run. Pending actions0; both combatants remain alive. Retain precisely
before CheckCounter active selection. Enemy HP43; combat RNG5. The first action
is complete; player controls, encounter outcome and field return remain ahead.

[Precise native scope/state/ownership](../docs/BATTLE_DAMAGE.md).
Changed systems: damage commit/application, number/hurt presentation, original
sine constants, persistent number image, action return/movement, END_ACTION
turn-timer integration and post-scheduler wait-pose query. Two new test targets
cover focused scalar/movement contracts and actual story progression. Existing
effect tests cover full retail number lifetime. Historical regression prefixes
remain on their earlier real-story frames.

## Frozen authority

FFOracle0.13.0/35d1207868f7ef3b072d0d529b5b08a56b4bdb96 remains the gameplay pin.
Eight fixture hashes and three lossless import manifests are unchanged. The only
additional model is death.py retrieved with read-only git-show from that same
commit, SHA2563f8ee0ecdffd24ceb416d6481bd4c45df5d775f1b31113c0f20ed5cc5068c5ae.
[All current fixture/source/resource hashes](battle-damage-fixtures.json).
No fixture import, expected-output change or vector-family promotion. Existing
12 dmgexec/16 reflect/150 whole-action records remain pending; source-derived
tests and real presentation integration are not whole-family ARM conformance.
FFOracle/FFSmith were read only, with no push.

## Validation

Release build and all72 CTest targets passed: zero failures,232.12 seconds.
Retail checks:327 core,302 field,62 walking,792 collision and553 actor; zero
failures. Native ARM inventory remains2635 passing/0 failing/1402 pending;
field920/0/3085 across17 lossless transports, with350 effect vectors separate.
No manually combined unique test count is claimed.

Independent read-only reviews checked reached damage/application/home movement
and number/hurt ownership against the pinned models and original source; no
reached-path defect found. All721 native sine float words match the original
library byte-for-byte. Fixture/source pin export and git diff check pass.
FFOracle and FFSmith remain clean at their recorded sibling heads.

The current executable and both captures were generated and the captures
visually inspected. Tick4372 shows the actual white8 and hurt reaction;
requesting tick5000 retains the real4393 boundary with Sol home and the number
still alive. The separate retail effect test proves its complete30-tick lifetime.

| Artifact | SHA-256 |
| --- | --- |
| build/Release/ffseraph_narration.exe | 1f49b90348166025daf716e34283f6fbaaa7d83a2a6c61b16521a3063d05da36 |
| build/battle-damage-build.log | 6adc424481ebe660c03e2e9c570f0e128c4bb2a5d0dab6466bdcba48fdf9dd01 |
| build/battle-damage-4372.png | a610a571a86ba2195a2825c0846ce9269b74995d09de00f83fb0d63dd4eceff3 |
| build/battle-damage-5000.png | d9cd1e54f16f043d0847425188fd3e47a6f57d2abe1aaa1c79ed08a783a49ea7 |

## Reproduction

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source" *> build/battle-damage-build.log
& 'C:/Users/sourm/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe' -B -X utf8 tools/export_battle_damage_proof.py
git -c core.safecrlf=false diff --check
```

Live inputs remain confirm533; keys700,800,1360,2000,2200,3000,3200,3600,3800,
4000,4200. Narration captures at4372 show the number/hurt phase; tick5000 retains4393.
Next boundary is ordinary implementation: CheckCounter, then player readiness/
menu selection. No unresolved original semantic has been identified.
