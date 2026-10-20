# Live field random reference (0.1.99)

GetReference target15 ignores its parameter and requests GameClass::Rand with
(maximum-minimum)*10, then divides the signed result by10 and adds minimum.
The original32-bit arithmetic and truncation are retained. The live callback
uses the existing PC field RNG owner; zero bounds consume no raw draw. Missing
owners and negative scaled bounds (including negative overflow results) remain
explicit unsupported cases.
Bank copies and resets keep the same live provider. Platform PRNG parity is not
claimed; the PC seed/input-journal policy remains unchanged.

512 original ARM leaf/wrapper pairs cover valid nonnegative scaled int32 ranges,
signed endpoints, high-bit raw RNG inputs and ten zero ranges. Native Rand runs;
only raw GetRand input is prescribed. Returns, draw counts, no NULL accesses and
no heap mutations are checked. Native replay also verifies callback arguments and
bank-copy/reset ownership. The actual common262/block34/payload3920 packet is
asserted byte-for-byte and executes under the live walking loop.

Counter's four-step prefix is unchanged.120 further Left ticks finish at8034,
Map1/gen12/cell65,84 with four random-query executions and field RNG391, without
an unsupported stop. Holding against blocked terrain still consumes the original
control Rand(1) draws. Battle RNG230 and battle/party ownership remain unchanged.
Damage-floor/poison and other unfinished field services retain their boundaries.

[ARM manifest](../reports/field-random-arm.json), [validation](../reports/item-ui-0.1.99.md).
