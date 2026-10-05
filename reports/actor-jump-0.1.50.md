# Stationary jumps in the real Map300 story - 0.1.50

2026-10-05. Starting HEAD **12efa2e8d2ce951642f5d14f46bd70f0e94a0ffa**,
clean0.1.49. Ending HEAD is the commit containing this report. Initial turn HEAD
was d4c018385635516c61d54a08c11e92d26c53e220. This is a separate verified
milestone, with no push or FFOracle/FFSmith changes.

Start **3436/Map300/event5/block9/payload4834/opcode0x68**,
packet680004000430313031. Finish **3817/Map300/event5/block16/payload4902/
opcode0x6c**, packet **6c003c00140000**, before SetMenuNameInput60/20/member0/
option0, mode0x30003. Retried ticks freeze exact PC, all actor words, far work and
persistent owners. No3817 tail, menu acknowledgement or first battle.
Next is ordinary native menu/name implementation from the existing dialog/source
contract, not a new Opus research question. No ambiguous semantic was guessed.

## Native work and evidence

[Jump contract](../docs/FIELD_ACTOR_JUMP.md) records original functions/order and
supported limits. Native commands30/32 with immediate31/33 end marker establish
stationary action4; height is c5a or0, speed duration and idle-direction animation
come from existing original providers. End markers preserve scalar/controller
state while allowing same-call chaining. Previous-jump nonzero action rows are
skipped in original order. Motor increments elapsed, applies native signed32
parabola differences, updates position/layer/animation and final Z alignment.
Moving/turning jump destinations and collidable zero-delta checks remain explicit
before actor/queue commit. The real NPC0's collision check bypass is established.

Original GameClass::GetParabolaY executes natively in ARM; multiplication/addition
wrap and divisions truncate toward0, span0 returns-1. No synthetic parabola answer
or animation data is attached. Original binary SHA256
4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e.

192 direct setup/motor plus64 paired-queue ARM records compare all50 actor words,
controller sequence/float phase/rate, queue storage and completion triggers.
All native helpers, no stubs/NULL hits or prescribed services. One grouped
ownership/boundary case covers refused moving/turning/missing markers, collidable
start, map-reset ownership and zero-span behavior:257 focused cases pass.
The existing motor test now retains moving-jump rejection rather than expecting
all jumps to be unsupported. No unique total is manually combined.

ARM fixture SHA256 **a82c3beb319064dce68ba2a581249d3f24fc0d3a5f2c781b3325863db67b84db**;
[export scope](actor-jump-arm.json). Isolated actor contracts do not imply whole
scheduler/frame parity. No ReleaseProcess/InitInit phases were changed.

## Proven actual story state

NPC0/slot1/owner5 starts3436: duration14, height16, first-tail z4. First jump
ends3449, second3463; both return to13,24/pixels432,784/z0. Queue end-marker
handling retains event ownership until3465; the root actor wait resumes3466.
Explicit confirmations3600/3800 continue actual dialogue to the name prompt.
No synthetic map scene or script bypass is used.

Map300 generation9 remains loaded through its earlier pending request300,0,1,2,0,0.
Player125/member0 is layer0/tile1,2/pixels48,80/direction0, hidden and collision
-disabled (flags0x803). NPC0 is state2/sequence1 with owner-1/empty queue, NPC1
is13,1 and NPC2 is21,24. Real four actors,7 locals+26 commons,65 shadows and
resource111/112 images1/2/palette0/one reference each retain ownership.
Initial party, shared inventory/catalog, bag0/stock418=0 and wallets[300,0]
survive. No character-name mutation or encounter/battle is claimed.

## Checks, frozen inputs and files

Release/all **34 CTest targets pass**. Retail327 reconstruction,302 field,62 walk,
792 collision and553 actor checks pass. The68 lifecycle cases now prove the real
opening through3817. Field **600 passing/0 failures/3225 pending** across16
lossless transports; only complete message/screen replay promotes those families.
Battle **2137/0/1900**, all150 actions pending,350 separate effect cases unchanged.
No portable intake or expectation updates in this milestone.

FFOracle **35d1207868f7ef3b072d0d529b5b08a56b4bdb96 / v0.13.0** remains the
frozen checkpoint. All58 source files,8 battle/effect files,local ARM fixtures,
three import manifests,7 retail map chunks and boot catalog verify unchanged.
[Exact current hashes](actor-jump-fixtures.json). Actual sibling HEAD3f64692fac7703b45f4f9e121c49ae86bac1fa83/dirty mobile work is excluded and untouched.
`git diff --check` passes. No unique total is inferred from separate suites.

Changed files: src/field_motor.{h,cpp}, src/field_actor_commands.{h,cpp},
new tests/field_actor_jump_tests.cpp, tools/export_actor_jump_arm.py and its
fixture/scope, tests/field_map_lifecycle_tests.cpp, tests/field_motor_tests.cpp,
CMakeLists.txt/src/main.cpp version, current HANDOFF/PROGRESS/CHANGELOG/README,
actor/motor/lifecycle/reconciliation/conformance docs and this report/hash/log/
commit-text set. Full commit file list is available in Git.

Logs: [build](actor-jump-build.txt), [jump cases](actor-jump-tests.txt),
[live trace](actor-jump-story.txt), [preview](actor-jump-preview.txt),
[native inventory](actor-jump-inventory.txt).
[GitHub Desktop Summary/Description](commit-0.1.50.txt).

```powershell
./build.ps1 -Retail -OracleFixtures "$PWD/build/map-transition-oracle-source"
./build/Release/seraph_actor_jump_tests.exe tests/fixtures/field_actor_jump_arm.txt
./build/Release/seraph_map_lifecycle_tests.exe tests/fixtures/field_map_lifecycle_arm.txt ../Android/proper_obb
./build/Release/ffseraph_narration.exe ../Android/proper_obb --snapshot build/actor-jump-0.1.50.png --tick 5000 --confirm-tick 533 --key-tick 700 --key-tick 800 --key-tick 1360 --key-tick 2000 --key-tick 2200 --key-tick 3000 --key-tick 3200 --key-tick 3600 --key-tick 3800
git diff --check
```
