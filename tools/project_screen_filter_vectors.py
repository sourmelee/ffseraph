"""Project the original ARM screen-filter packet writes and GL submissions."""

import argparse
import hashlib
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT.parent / 'Python/tests/fixtures'
BINARY_SHA = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'


def vectors(name, digest):
    data = (SOURCE / name).read_bytes()
    assert hashlib.sha256(data).hexdigest() == digest
    document = json.loads(data)
    assert document['so_sha256'] == BINARY_SHA
    return document['vectors']


def project():
    yield 'SERAPH_SCREEN_FILTER_ARM_V1'
    for v in vectors('field_flow_vectors.json', '72a9da05e4c34940a4abb08453e702fa5ea8ab9794b76ea58842b2698cbe03bb'):
        packet = v['state']['op']
        if not packet.startswith('96'):
            continue
        assert len(packet) == 44 and v['expect']['frame'] == [0x5a5a5a5a] * 17
        state = v['expect']['fcw']
        flags = state['0xdb94']
        words = [state[k] for k in ('0xdb88', '0xdb8c', '0xdb90')]
        words += [flags & 255, (flags >> 8) & 255, state['0xdb98'], state['0xdb9c'], state['0xdba0']]
        yield 'P ' + ' '.join([packet, *map(str, words)])

    ring = None
    for v in vectors('field_view_vectors.json', 'bafc15e020f4fbf918901da753666b109cff3a2be3f1dc3b31596b684946ccea'):
        if v['case'] != 'filter':
            continue
        state = v['state']['words']
        kind, color, strength = (state[k][1] for k in ('0xdb88', '0xdb8c', '0xdb90'))
        bits, = struct.unpack('<I', struct.pack('<f', strength))
        draws = [op for op in v['expect']['gl'] if op[0] == 'glDrawArrays']
        line = [kind, color & 0xffffffff, bits, len(draws)]
        for op in draws:
            positions = bytes.fromhex(op[-1]['v'])
            colors = bytes.fromhex(op[-1]['c'])
            if kind == 1:
                x, y, z, end, _, _ = struct.unpack_from('<6f', positions)
                assert op[1:4] == [5, 0, 4] and y == -1 and z == 0
                assert struct.unpack_from('<3f', positions, 24) == (x, 385, 0)
                assert colors[:8] == colors[8:]
                line.extend([int(x), int(end), int.from_bytes(colors[:4], 'big'), int.from_bytes(colors[4:8], 'big')])
            else:
                assert kind == 2 and op[1:4] == [6, 0, 18]
                points = list(struct.iter_unpack('<III', positions))
                assert struct.unpack_from('<3f', positions) == (320, 192, 0) and points[-1] == points[1]
                if ring is None:
                    ring = points[1:-1]
                assert ring == points[1:-1] and not any(p[2] for p in ring)
                rgba = bytes(round(c[0] * 255) for c in struct.iter_unpack('<f', colors))
                assert rgba[4:] == rgba[4:8] * 17
                line.extend([0, 0, int.from_bytes(rgba[:4], 'big'), int.from_bytes(rgba[4:8], 'big')])
        yield 'D ' + ' '.join(map(str, line))
    assert ring and len(ring) == 16
    yield 'G ' + ' '.join(str(axis) for p in ring for axis in p[:2])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    data = ('\n'.join(project()) + '\n').encode('ascii')
    args.output.write_bytes(data)
    print(hashlib.sha256(data).hexdigest())
