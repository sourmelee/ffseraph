"""Project synthetic FillMapRect commands through the original ARM field VM."""
import hashlib
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ORACLE = '10d02645de06db1880a7a95488c8aeeff42ece88'
BINARY = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'


def main():
    oracle = ROOT.parent / 'Python'
    source = subprocess.check_output(['git', '-C', str(oracle), 'show', ORACLE + ':tools/arm_harness.py'])
    assert (oracle / 'tools/arm_harness.py').read_bytes().replace(b'\r\n', b'\n') == source
    binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
    assert hashlib.sha256(binary.read_bytes()).hexdigest() == BINARY
    sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(oracle / 'tools')]
    from arm_harness import ArmHarness

    h = ArmHarness(str(binary), native=('_ZN10FieldClass', 'GetBuffToWordPci'), null_guard=True)
    field, command, frame, layers = [h.alloc(n) for n in (0x10000, 16, 80, 120)]
    width, height = 6, 4
    cells = width * height
    tile, extra, effect = ([h.alloc(size) for _ in range(3)] for size in (cells * 2, cells, cells))
    # Selector, position, value, rectangle, enabled tile/effect masks.
    cases = [(selector, 1, 1, -257, 3, 2, 7, 7) for selector in (-2, 0, 1, 2, 3, 4, 5, 6, 32767)]
    cases.extend([
        (1, 2, 2, 21, 2, 2, 5, 5),  # Disabled tile layer.
        (4, 2, 2, 2, 2, 2, 7, 5),  # Absent effect plane.
        (0, 0, 0, 1, 6, 4, 7, 7),  # Entire plane.
        (0, 5, 0, 64, 2, 2, 7, 7),  # Native linear row crossing.
        (2, -1, 1, -32768, 2, 2, 7, 7),
        (5, 5, 3, -255, 1, 1, 7, 7),  # Last cell and byte truncation.
        (1, -100, 0, 12, 0, 255, 7, 7),
        (4, 99, 99, 0, 255, 0, 7, 7),
        (0, 1, 2, 1, 1, 1, 7, 7),
    ])
    rows = []
    for selector, x, y, value, w, z, enabled, effects in cases:
        for mask in (0, 5, 10, 15):
            h.write(field, bytes(0x10000))
            h.write(frame, bytes(80))
            h.write(field + 0xf46c, bytes([0xb5]) * 40)
            h.w32(field + 0xdc18, width)
            h.w32(field + 0xdc1c, height)
            h.w32(field + 0xdc38, 3)
            h.w64(field + 0xdc40, layers)
            for i in range(3):
                layer = layers + i * 40
                h.w8(layer, (enabled >> i) & 1)
                h.w8(layer + 1, 1)
                h.w8(layer + 2, (effects >> i) & 1)
                for offset, plane in [(0x10, tile), (0x18, extra), (0x20, effect)]:
                    h.w64(layer + offset, plane[i])
                h.write(tile[i], struct.pack(f'<{cells}H', *(1 + 64*i+j for j in range(cells))))
                h.write(extra[i], bytes([128+i]) * cells)
                h.write(effect[i], bytes([7+i]) * cells)
            values = [selector, x, y, value]
            if mask & 8:
                values[3] += 0x10000  # Preserve signed 32-bit temporary values through the VM.
            operands = []
            for i, val in enumerate(values):
                h.w32(field + 0xe9ac + 4*i, val)
                operands.append(i if mask & (1 << i) else val)
            packet = struct.pack('>5B4h', 0x2f, w, z, 0x78, mask, *operands)
            h.write(command, packet)
            h.null_hits.clear()
            h.call('_ZN10FieldClass10MoveScriptEPcPi', field, command, frame)
            assert not h.calls and not h.null_hits, (h.call_names(), h.null_hits)
            assert h.read(frame, 80) == bytes(80)
            assert all(h.read(extra[i], cells) == bytes([128+i]) * cells for i in range(3))
            scratch = struct.unpack('<10i', h.read(field + 0xf46c, 40))
            after = [n for i in range(3) for n in (*struct.unpack(f'<{cells}H', h.read(tile[i], cells*2)),
                                                 *h.read(effect[i], cells))]
            rows.append([enabled, effects, *packet, *values, *scratch, *after])

    data = 'SERAPH_FIELD_FILL_RECT_ARM_V1\n' + ''.join(' '.join(map(str, row)) + '\n' for row in rows)
    payload = data.encode()
    (ROOT / 'tests/fixtures/field_fill_rect_arm_165.txt').write_bytes(payload)
    print(len(rows), 'original map rectangle projections; SHA-256', hashlib.sha256(payload).hexdigest())


if __name__ == '__main__':
    main()
