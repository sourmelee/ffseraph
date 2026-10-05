# Story money and Map100 actor sequence - 0.1.43

The actual New Game route enters Map101 at832 and Map100 at1082 through its
original pending requests. At1083 Map100/event1/block0/payload2490 executes
`07000000012c`, adding300 gil to the scenario's selected wallet. Both wallets
were cleared by New Game; the side comes from scenario0's BeforeStory byte.
Neither map initialization resets this persistent game state.

`FieldMoney` models GameClass+21488/+2148c and side+21730. AddMoney wraps signed
32-bit addition before clamping0..99,999,999. Opcode0x07 accepts a signedBE32
operand; any nonzero indirect byte reads bank2, including its work aliases.
Completion requires the actual wallet owner. An absent owner retains a service
at the exact PC, and generic acknowledgement refuses to bypass the mutation.
This does not implement inventory, party mutations, shops or battle rewards.

Authority: frozen FFOracle0.13.0 commit35d1207, `ffd/field/party_ops.py`,
`field_op_vectors.json`, and separately frozen `ffd/shops/model.py` / `shops.md`.
The additive [economy manifest](../reports/field-money-source-manifest.json)
leaves the existing55-file event release manifest unchanged. Original source:
MoveScript0x07 at125675, InitGameData at135010 (wallet clear135104, scenario
BeforeStory side135107), GameClass::AddMoney at137795. Scenario tail+4 supplies
BeforeStory; the active party byte at+7 is a different field.

128 original ARM records execute MoveScript/GetBuffToLong/AddMoney/MATH natively,
without stubs and with clean NULL guards. They preserve the complete field,
script result and unrelated game memory. Fifteen frozen field_op AddMoney
operand/output projections pass separately; the complete200-vector family
remains pending. See [validation](../reports/story-money-0.1.43.md).

The real event then follows actor3 with the camera, fades in and waits30 frames,
before commanding NPC2 with packet `680203000411014286` atpayload2516.
Its four commands face down, walk down, pose2, and set animation lock0x200.
At1242 pose2 selects sequence15 on the existing controller. At1287 the final
flag command executes; by1289 its owner/queue are cleared and NPC2 is at
tile13,10/pixels432,336. Its sequence remains15 while idle actor work continues.
The wait resumes before the retained sound request: **1289/Map100/event1/block6/
payload2528/opcode0x36**, `36000042` (ReserveSE66, unexecuted).

Pose rows0x40..0x44 and flag rows0x80..0x8d are implemented with full scalar
SetCharaAction changes, speed restoration, packed elevation, look lock and
animation phase preservation. Action0 returns before animation mutation;
SetNextCharaCommand runs successive action0 commands in the same call. The
focused fixture includes256 direct native commands and64 native actor ticks,
all50 actor words and controller sequence/phase/rate, no stubs or NULL accesses.
This is actor-local evidence, not whole scheduler/frame verification.
