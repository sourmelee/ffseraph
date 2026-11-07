"""Project the map-overhead selector of original MoveScript onto Seraph's view owner."""

import hashlib
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ORACLE = ROOT.parent / 'Python'
ORACLE_HEAD = '940ded59d81f5d532f20811ff5513c4ede38f610'
BINARY = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
BINARY_SHA = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'


def main():
    assert hashlib.sha256(BINARY.read_bytes()).hexdigest() == BINARY_SHA
    name = 'tools/arm_harness.py'
    pinned = subprocess.check_output(['git', '-C', str(ORACLE), 'show', f'{ORACLE_HEAD}:{name}'])
    assert (ORACLE / name).read_bytes().replace(b'\r\n', b'\n') == pinned
    sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(ORACLE / 'tools')]
    from arm_harness import ArmHarness

    arm = ArmHarness(str(BINARY), native=('GetBuffToWord', 'IsMapFlags'), null_guard=True)
    field, game, packet, result = [arm.alloc(n) for n in (0x10000, 0x60000, 32, 80)]
    arm.set_applet(game)
    rows = ['SERAPH_MAP_OVERHEAD_ARM_V1']
    for index, selector in enumerate((0, 1, 0x40, 0x41, 0x100, 0x101, 0x140, 0x141, 0xfc01, 0xfd41, 0xfc00, 0xfd40)):
        for variant, value in enumerate((0, 1, 4, 0x200, 0x204, 0x1004, 0x1200, 0xffff)):
            flags = 0xdeadbeef ^ ((index + 12 * variant) * 0x21001)
            overhead = (19, 0, 1, 2)[(index + variant) % 4]
            mirror33, mirror34 = variant & 1, (variant >> 1) & 1
            arm.write(field, bytes(0x10000))
            arm.write(field + 0xc68, bytes([index]) * (64 * 200))
            arm.w32(field + 0xdc28, flags)
            arm.w32(field + 0xdc2c, overhead)
            arm.write(field + 0xdc30, bytes([1, 1, 1, mirror33, mirror34, 1, 1]))
            before = arm.read(field, 0x10000)
            arm.write(result, b'\x5a' * 80)
            arm.write(packet, struct.pack('>BHH', 0x64, selector, value))
            arm.null_hits.clear()
            arm.call('_ZN10FieldClass10MoveScriptEPcPi', field, packet, result)
            assert not arm.calls and not arm.null_hits, (arm.calls, arm.null_hits)
            assert arm.read(result, 80) == b'\x5a' * 80
            after = arm.read(field, 0x10000)
            assert after[:0xdc28] == before[:0xdc28]
            assert after[0xdc30:0xdc33] == before[0xdc30:0xdc33]
            assert after[0xdc35:] == before[0xdc35:]
            row = (selector, value, flags, mirror33, mirror34, arm.r32(field + 0xdc28),
                   arm.r8(field + 0xdc33), arm.r8(field + 0xdc34), overhead, arm.r32(field + 0xdc2c))
            rows.append(' '.join(map(str, row)))
    data = ('\n'.join(rows) + '\n').encode()
    (ROOT / 'tests/fixtures/field_map_overhead_arm_168.txt').write_bytes(data)
    print(f'{len(rows)-1} original ARM profiles, SHA-256 {hashlib.sha256(data).hexdigest()}')


if __name__ == '__main__':
    main()
