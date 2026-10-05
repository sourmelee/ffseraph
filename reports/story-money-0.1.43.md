# Live story money and actor pose - 0.1.43

2026-10-05. Starting HEAD `d4c018385635516c61d54a08c11e92d26c53e220`, clean0.1.42.
Ending HEAD is the commit containing this report (`git log -1`). No pushes or
FFOracle/FFSmith edits. The sibling remains at the pinned commit with concurrent
mobile changes; those working-tree files are excluded from all inputs.

## Live corridor and ownership

Start:1083/Map100/event1/block0/payload2490/opcode0x07, `07000000012c`.
End: **1289/Map100/event1/block6/payload2528/opcode0x36**, `36000042`, ReserveSE66.
The sound request remains unexecuted, before actor/view/frame-tail advancement.
Repeated ticks preserve the retained PC, wallets, every actor and far-work word.

The actual route still starts New Game, enters Map101 at832, completes actor8's
fourteen walks at1028, requests Map100 at1081 and enters it at1082 through the
same ReleaseProcess/InitInit/MapSelect/LoadMap lifecycle. No synthetic map start,
instruction skip or acknowledgement-only completion was used.

New Game clears two wallets and selects side0 from scenario BeforeStory; maps
do not reset money. The live opcode awards300 once: wallets[300,0]. The real
Map100 event follows actor3 with the camera, fades/waits, and runs NPC2's four
commands from `680203000411014286`. NPC2 moves13,9 to13,10/pixels432,336,
poses at1242 (sequence15), and locks animation at1287. By1289 its state is2,
event owner=-1 and command index/count=0; flags19970 retain animation lock and
the same image/controller. Player125/member0 remains at1,1/pixels48,48/direction0;
NPC3 remains13,10. Map100 still owns4 local+26 common events, three actors,
65 shadow bindings, resource111(image1)/112(image2), persistent dungeon/minimap.
No battle or event-driven party/progression implementation is claimed.

## Native implementation and evidence

Opcode0x07 decodes any-nonzero bank2 indirection and signedBE32 literals. A real
wallet owner must apply signed32 wrap then0..99,999,999 clamp. See
[money ownership/source references](../docs/FIELD_STORY_MONEY.md).
Pose commands0x40..0x44 and flag commands0x80..0x8d apply the original actor
scalars, restore temporary speeds, preserve unrelated words, and keep the
existing controller. Consecutive action0 property commands execute in the same
SetNextCharaCommand call. Original source SetCharaCommand103118,
SetNextCharaCommand103208, SetCharaAction105339; command rows ELF0x318d40.

-128 original MoveScript/AddMoney ARM records; no stubs, clean NULL guards,
complete field/script-result/unrelated-game-word preservation.
-256 original pose/flag SetCharaCommand records and64 native actor queue ticks;
all50 actor words and controller scalars, no stubs, clean NULL guards.
-15 frozen field_op AddMoney output/operand projections plus one grouped ownership
boundary check:144 money checks. These do not mark the full family passing.
-320 actor-pose checks. Existing short queue/completion evidence limits remain;
this is not whole scheduler/frame or native GPU/audio verification.

ARM binary SHA256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
Money fixture SHA256 `f942911283eb23fe598af0bd8b06b16c2fb78df0e1b3f1902b996bc1ba9e928e`.
Pose fixture SHA256 `9bdb331888fee387a4cd9466e146fb1d8c4da510b2f48c30282ab7ae0508dcd4`.
Exact native helpers/scope: [money](field-money-arm.json), [pose](actor-pose-arm.json).

## Frozen intake and validation

FFOracle0.13.0 / v0.13.0 / commit35d1207868f7ef3b072d0d529b5b08a56b4bdb96.
The unchanged55-file [release manifest](field-runtime-0.13.0-manifest.json) plus
two committed economy sources in the additive manifest pin all authority.
`field_op_vectors.json` SHA256
`e400d35a5e2a6d925bc324f8f730a5d64ebdd57a13ad9faf0d4ca8f090be8206`
joins the prior11 lossless families: **0 passing/0 failing/2,825 pending**.
No expected output changed. All150 action vectors remain pending; frozen battle
inventory2,137/0/1,900 and350 separate effect passes retain their exact hashes.

Release/26 CTest targets and retail regressions pass. Retail suites report327
reconstruction,302 field,62 walking,792 collision,553 actor checks, zero failures.
68 lifecycle cases include both real transitions, money provenance, full NPC2
sequence and exact retained service/retry preservation. No aggregate unique
test count inferred. All frozen source/fixture/import hashes and diff checks pass.

Logs: [build](story-money-build.txt), [new contracts](story-money-tests.txt),
[live state](story-money-story.txt), [preview](story-money-preview.txt),
[field inventory](story-money-inventory.txt), [battle inventory](story-money-conformance.txt),
[all fixture hashes](story-money-fixtures.json). [GitHub Desktop text](commit-0.1.43.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_money_tests.exe tests/fixtures/field_money_arm.txt build/event-oracle/field_op_vectors.fov
./build/Release/seraph_actor_pose_tests.exe tests/fixtures/field_actor_pose_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/map100-0.1.43.png --tick 1600 --confirm-tick 533 --key-tick 700 --key-tick 800
git diff --check
```

Regenerate ARM evidence with the existing runtime using
`-B tools/export_field_money_arm.py` and `-B tools/export_actor_pose_arm.py`.
Changed files: runtime/story/actor commands, CMake/version, importer/inventory,
focused tests/exporters/fixtures, live regression, current documentation and reports.
Next sound reservation and then the real message box are ordinary native
implementation from existing FFOracle flow/message/dialog contracts. No Opus blocker.
