"""Original LoadChipAttribute, map-position references and packed coordinates."""
from pathlib import Path
import hashlib
import json
import random
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
helper = ROOT / 'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper) == '8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(helper.parent)]
from arm_harness import ArmHarness

binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary) == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h = ArmHarness(str(binary), native=('_ZN10FieldClass', 'GetBuffTo', 'MATH_'), null_guard=True)
find = lambda token: next(n for n in h.fstarts.values() if token in n)
game, field, layer, tiles, slots, table, records, buf, plane = [h.alloc(n) for n in (0x50000, 0x10000, 40, 50, 16, 24, 120, 128, 25)]
h.set_applet(game)
h.w32(field + 0xdc18, 5); h.w32(field + 0xdc1c, 5)
h.w32(field + 0xdc38, 1); h.w64(field + 0xdc40, layer)
h.w64(layer + 16, tiles); h.w64(layer + 32, plane)
h.w64(field + 0xdaf0, slots); h.w64(slots, table)
for i in range(3):
    h.w64(table + i * 8, records + i * 40)
h.write(tiles, struct.pack('<25H', *([0] * 12 + [1] + [0] * 12)))
rng = random.Random(20261021)
rows = []
for i in range(512):
    a0, a1, b0, b1 = rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(24), rng.getrandbits(24)
    raw = struct.pack('<III', 1, 12, 37) + struct.pack('>h', 3)
    raw += b''.join(struct.pack('>I', a) + b.to_bytes(3, 'big') for a, b in ((a0, b0), (a1, b1), (0, 0))) + b'\0\0'
    h.write(buf, raw)
    h.call(find('LoadChipAttributeEPcii'), field, buf, 0, 0)
    assert not h.calls and not h.null_hits
    enabled, has_plane, effect = i % 2, (i // 2) % 2, i % 19
    h.w8(layer, enabled); h.w8(layer + 2, has_plane); h.write(plane, bytes([effect] * 25))
    typ = (0, 2, 3, 4, 5, 6)[i % 6]
    x, y, z = (2, 2, 0) if i % 7 else (rng.randrange(256), rng.randrange(256), rng.randrange(16))
    packed = x | (y << 8) | (z << 20)
    before = h.read(game, h._brk - game)
    h.null_hits.clear()
    value = h.s32(h.call(find('GetReferenceEiiii'), field, 14, rng.getrandbits(32), typ, packed))
    assert not h.calls and not h.null_hits and before == h.read(game, h._brk - game), (i, h.calls, h.null_hits)
    p, k, j = rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(32)
    packed_value = h.s32(h.call(find('GetReferenceEiiii'), field, 16, p, k, j))
    assert not h.calls and not h.null_hits and before == h.read(game, h._brk - game)
    rows.append([a0, b0, a1, b1, enabled, has_plane, effect, typ, packed, value, p, k, j, packed_value])
fixture = ROOT / 'tests/fixtures/field_position_arm.txt'
fixture.write_bytes(('SERAPH_FIELD_POSITION_ARM_V1\n' + '\n'.join(' '.join(map(str, row)) for row in rows) + '\n').encode())
report = dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96', helper_sha256=sha(helper),
              binary_sha256=sha(binary), decompile_sha256=sha(ROOT.parent / 'Decomp/Functions/libjniproxy_c.c'),
              exporter_sha256=sha(Path(__file__)), fixture=fixture.relative_to(ROOT).as_posix(), fixture_sha256=sha(fixture),
              cases=len(rows), original_executions=len(rows) * 3, prescribed_services=[], null_hits=0, mutated_query_heap_images=0,
              scope='Original LoadChipAttribute produces the records read by target14 chip/floor leaves; target16 packing. Actual event lookup type1 is covered by its separate live event owner.')
(ROOT / 'reports/field-position-arm.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
print('512 original chip loads,512 map-position queries,512 packed-coordinate queries; zero prescribed services')
