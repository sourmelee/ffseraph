"""Original ARM chip-zero lookup and disabled-layer motor contracts.

Reconstruct the helper from the frozen FFOracle commit into FFSeraph/build.
No current sibling-tree implementation or fixture expectation is consumed.
Run with Python -B; all exported states are synthetic.
"""
import argparse
from pathlib import Path
import hashlib
import json
import random
import struct
import subprocess
import sys

project = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--transition-output', type=Path)
transition_output = parser.parse_args().transition_output
checkpoint = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
helper_sha = '8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
binary_sha = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
source_sha = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
old_motor_sha = '7359a4fe3af5b48369daacbdca55674c0e9455d14fac9b4a94d5ffb98ef7e863'


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


library = project.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
source = project.parent / 'Decomp/Functions/libjniproxy_c.c'
old_motor = project / 'tests/fixtures/field_motor_arm.txt'
assert digest(library) == binary_sha
assert digest(source) == source_sha
assert digest(old_motor) == old_motor_sha
helper = subprocess.check_output(['git', 'show', checkpoint + ':tools/arm_harness.py'],
                                 cwd=project.parent / 'Python')
assert hashlib.sha256(helper).hexdigest() == helper_sha
snapshot = project / 'build/disabled-layer-arm-source'
snapshot.mkdir(parents=True, exist_ok=True)
(snapshot / 'arm_harness.py').write_bytes(helper)
sys.dont_write_bytecode = True
sys.path[:0] = [str(project / 'build/arm-oracle-deps'), str(snapshot)]
from arm_harness import ArmHarness

native = ('MoveCharaActionOfWalk', 'GetLayerOfPosition', 'UpdateCharaAnimeDir',
          'MtxAnmCtrl4Exec', 'MtxAnmCtrl10SetAnimeID', 'GetAfterPositionOfWalk',
          'CompressPosition', 'CompressToCell', 'CommandTo', 'SetCharaAction',
          'CalcCharaAnimeSpeed', 'MATH_')
h = ArmHarness(str(library), native=native, null_guard=True)


def symbol(suffix):
    names = [s for s in h.syms if s.startswith('_ZN10FieldClass') and s.endswith(suffix)]
    assert len(names) == 1, names
    return names[0]


motor = symbol('15MoveCharaActionEPi')
after = symbol('16GetAfterPositionEPi')
command = symbol('15SetCharaCommandEPiib')
get_chip = symbol('19GetChipIDOfPositionEiii')
get_attribute = symbol('30GetChipAttributeInfoOfPositionEiii')
get_effects = symbol('27GetFloorAttributeOfPositionEiii')
get_layer = symbol('18GetLayerOfPositionEiii')
field = h.alloc(0x10000)
game = h.alloc(0x60000)
constants = h.alloc(256)
types = h.alloc(64)
layers = h.alloc(3 * 40)
tiles = h.alloc(128)
effects = h.alloc(64)
sheets = h.alloc(8)
sheet = h.alloc(16)
chips = [h.alloc(16), h.alloc(16)]
h.set_applet(game)
h.w64(game + 0x44c90, constants)
h.w64(field + 0xfbc8, types)
h.w32(field + 0xdc38, 3)
h.w64(field + 0xdc40, layers)
h.w64(field + 0xdaf0, sheets)
h.w64(sheets, sheet)
for i, address in enumerate(chips):
    h.w64(sheet + i * 8, address)
c = bytearray(256)
c[0x32:0x35] = bytes([0, 8, 8])
c[0x37:0x3f] = bytes([12, 10, 8, 6, 4, 3, 2, 1])
c[0x42:0x49] = bytes([0, 3, 7, 12, 19, 31, 45])
c[0x4a:0x50] = bytes([8, 16, 24, 32, 40, 48])
t = bytes([0, 1, 0, 1, 5, 9, 13, 0, 1, 2, 3])
h.write(constants, c)
h.write(types, t)
actor = field + 0xc68
controller = field + 0x3e68
rows = []
direct_calls = {}
seed = 20261016
rng = random.Random(seed)


def configure(width, height, layer, tile_pointer, effect_enabled, effect_id, a0, b0, a1=0, b1=0x80c):
    assert 0 < width * height <= 64 and 0 <= layer < 3
    h.w32(field + 0xdc18, width)
    h.w32(field + 0xdc1c, height)
    h.write(layers, bytes(3 * 40))
    address = layers + layer * 40
    # Tile enable remains zero: neither a NULL nor deliberately different tile
    # storage may be read. The independently enabled effect plane is real.
    h.w64(address + 0x10, tiles if tile_pointer else 0)
    h.write(tiles, struct.pack('<64H', *([1] * 64)))
    h.w8(address + 2, effect_enabled)
    h.w64(address + 0x20, effects if effect_enabled else 0)
    h.write(effects, bytes([effect_id] * 64))
    h.w32(chips[0] + 4, a0)
    h.w32(chips[0] + 8, b0)
    h.w32(chips[1] + 4, a1)
    h.w32(chips[1] + 8, b1)


def run(name, *args):
    h.null_hits.clear()
    result = h.call(name, field, *args)
    assert not h.calls, (name, h.call_names())
    assert not h.null_hits, (name, h.null_hits)
    direct_calls[name] = direct_calls.get(name, 0) + 1
    return result


if transition_output:
    for layer, x, y, direction, wrap_x, tx, ty, effect_id in (
        (1, 1, 2, 0, 0, 1, 1, 4),
        (0, 1, 1, 1, 0, 1, 2, 3),
        (0, 1, 1, 3, 0, 2, 1, 16),
        (2, 0, 1, 2, 1, 2, 1, 4),
    ):
        configure(3, 3, layer, 1, 1, 0, 15, 0)
        h.write(tiles, bytes(18))
        h.w8(layers + layer * 40 + 3, wrap_x)
        h.w8(effects + 3 * ty + tx, effect_id)
        for index in range(3):
            h.w8(layers + index * 40, 1)
            h.w64(layers + index * 40 + 0x10, tiles)
        a = [0] * 50
        a[0], a[2], a[3], a[4], a[7] = 125, layer, x, y, 2
        a[11], a[12], a[18], a[26], a[29], a[30] = 1, 3, 0xc43, 6, 3, 1
        a[21], a[22] = x * 32 + 16, y * 32 + 16
        a[38], a[40], a[41], a[42], a[44], a[46] = x | y << 8 | layer << 20, 5, 4, 3, 1, 3
        h.write(actor, struct.pack('<50i', *a))
        h.write(controller, bytes(0xf0))
        h.w32(controller + 0x84, 2)
        h.write(controller + 0x94, struct.pack('<f', 0.5))
        h.w8(controller + 0x1a, 1)
        run(command, actor, direction, 0)
        for _ in range(6):
            initial = struct.unpack('<50i', h.read(actor, 200))
            seq = h.r32(controller + 0x84, True)
            phase, = struct.unpack('<f', h.read(controller + 0x88, 4))
            rate, = struct.unpack('<f', h.read(controller + 0x94, 4))
            destination = run(after, actor) & 0xffffffff
            active = run(motor, actor) & 1
            final = struct.unpack('<50i', h.read(actor, 200))
            seq_out = h.r32(controller + 0x84, True)
            phase_out, = struct.unpack('<f', h.read(controller + 0x88, 4))
            rate_out, = struct.unpack('<f', h.read(controller + 0x94, 4))
            rows.append([layer, wrap_x, tx, ty, effect_id, seq, phase, rate, *initial,
                         destination, active, *final, seq_out, phase_out, rate_out])
        assert final[2] != layer and final[3:5] == (tx, ty)
    payload = ('SERAPH_LAYER_TRANSITION_ARM_V1\n' + ' '.join(map(str, t)) + '\n' +
               '\n'.join(' '.join(map(str, row)) for row in rows) + '\n').encode('ascii')
    transition_output.write_bytes(payload)
    print('Exported', len(rows), 'layer-transition ARM motor ticks', hashlib.sha256(payload).hexdigest())
    sys.exit(0)


# C: width height layer x y tilePointerMode effectEnabled storedTile chip0A
# chip0B chip1A chip1B effectId expectedChip expectedDirections expectedEffects
# expectedLayer. Every selected layer has tileEnabled=0 and no wrap/attributes.
effect_cases = [(0, 0), (1, 0), (1, 1), (1, 3), (1, 4), (1, 12), (1, 16), (1, 18)]
cell_cases = 0
for layer in range(3):
    for b0 in (0, 4, 8, 0x800, 0x80c):
        for effect_enabled, effect_id in effect_cases:
            width, height = (2, 2) if cell_cases % 2 == 0 else (8, 8)
            x, y = cell_cases % width, (cell_cases // width) % height
            tile_pointer = cell_cases % 2
            a0 = (0, 1, 5, 10, 15)[cell_cases % 5]
            a1, b1 = 15 ^ a0, b0 ^ 0x80c
            configure(width, height, layer, tile_pointer, effect_enabled, effect_id, a0, b0, a1, b1)
            chip_id = run(get_chip, layer, x, y) & 0xffff
            attribute = run(get_attribute, layer, x, y)
            assert attribute == chips[0], hex(attribute)
            directions = h.r32(attribute + 4)
            floor = run(get_effects, layer, x, y) & 0xffffffff
            destination_layer = h.s32(run(get_layer, layer, x, y))
            assert chip_id == 0
            rows.append(['C', width, height, layer, x, y, tile_pointer, effect_enabled, 1,
                         a0, b0, a1, b1, effect_id, chip_id, directions, floor, destination_layer])
            cell_cases += 1

# M: width height layer effectEnabled effectId chip0A chip0B command
# controllerEnabled phase rate actor[50] destinationPacked active actorAfter[50]
# sequenceAfter phaseAfter rateAfter. These cases retain their original layer.
motor_cases = 96
for case in range(motor_cases):
    width, height = (2, 2) if case < 48 else (8, 8)
    layer, effect_enabled = case % 3, case % 2
    effect_id = (0, 1, 2, 8, 11)[case % 5]
    a0, b0 = 15, (0, 32, 512)[case % 3]
    configure(width, height, layer, 0, effect_enabled, effect_id, a0, b0)
    a = [0] * 50
    a[0], a[1], a[2] = 125, 0, layer
    a[3], a[4], a[6], a[7] = case % width, (case // width) % height, case % 4, 2
    a[11], a[12], a[15], a[16], a[17] = 1, rng.choice([-2, -1, 0, 3, 6]), 0, 2, case % 13
    a[18] = rng.choice([0xc43, 0xc41, 0xd43, 0xe43, 0xc53])
    a[21], a[22] = a[3] * 32 + 16, a[4] * 32 + 16
    a[23], a[24], a[25] = case % 4, case % 4, (case // 4) % 4
    a[26], a[29], a[30] = rng.choice([0, 1, 2, 3, 6, 9]), 3, (1, 2, 2, 3, 6, 9)[case % 6]
    a[38], a[40], a[41], a[42], a[44], a[46] = a[3] | a[4] << 8 | layer << 20, 5, 4, 3, 1, 3
    phase, rate = rng.choice([0.0, 0.5, 7.25, 100.0]), rng.choice([0.5, 1.0, 1.5])
    enabled = case % 3 != 0
    h.write(actor, struct.pack('<50i', *a))
    h.write(controller, bytes(0xf0))
    h.w32(controller + 0x84, 2)
    h.write(controller + 0x88, struct.pack('<f', phase))
    h.write(controller + 0x94, struct.pack('<f', rate))
    h.w8(controller + 0x1a, enabled)
    cmd = -1 if case < 64 else (0, 1, 2, 3, 16, 17, 18, 19, 144)[case % 9]
    if cmd >= 0:
        run(command, actor, cmd, 0)
    destination = run(after, actor) & 0xffffffff
    active = run(motor, actor) & 1
    out = struct.unpack('<50i', h.read(actor, 200))
    sequence = h.r32(controller + 0x84, True)
    phase_out, = struct.unpack('<f', h.read(controller + 0x88, 4))
    rate_out, = struct.unpack('<f', h.read(controller + 0x94, 4))
    assert out[2] == layer and (destination >> 20) == layer
    rows.append(['M', width, height, layer, effect_enabled, effect_id, a0, b0, cmd,
                 int(enabled), phase, rate, *a, destination, active, *out, sequence, phase_out, rate_out])

assert cell_cases == 120 and len(rows) == 216
payload = ('SERAPH_DISABLED_LAYER_ARM_V1\n' + ' '.join(map(str, c)) + '\n' +
           ' '.join(map(str, t)) + '\n' + '\n'.join(' '.join(map(str, row)) for row in rows) + '\n').encode()
(project / 'tests/fixtures/field_disabled_layer_arm.txt').write_bytes(payload)
assert digest(old_motor) == old_motor_sha
report = {
    'fforacle_helper_commit': checkpoint,
    'helper_source': 'Python/tools/arm_harness.py (git show of frozen commit; never current working tree)',
    'helper_sha256': helper_sha,
    'helper_snapshot': 'build/disabled-layer-arm-source/arm_harness.py',
    'binary': '../Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so',
    'binary_sha256': binary_sha,
    'decompile': '../Decomp/Functions/libjniproxy_c.c',
    'decompile_sha256': source_sha,
    'exporter_sha256': digest(Path(__file__)),
    'fixture_sha256': hashlib.sha256(payload).hexdigest(),
    'existing_motor_fixture_sha256_unchanged': old_motor_sha,
    'seed': seed,
    'cases': len(rows),
    'cell_cases': cell_cases,
    'motor_cases': motor_cases,
    'direct_calls': direct_calls,
    'native_helpers': list(native),
    'prescribed_services': [],
    'unexpected_stub_calls': 0,
    'null_hits': 0,
    'scope': '120 in-bounds disabled tile-plane chip/attribute/effect/layer lookups over three layer indices, '
             'with NULL or deliberately different tile data and independently enabled effect planes. '
             'Zero-mapped effect IDs retain chip-zero effects; nonzero effects override them. '
             '96 complete GetAfterPosition/MoveCharaAction actor and animation outputs, including '
             '32 original keyboard command setups, on disabled 2x2 and 8x8 flat maps. '
             'Every native call requires no helper stubs and a clean NULL guard. '
             'Layer-changing effects are measured only in direct lookups; their motor remains unsupported. '
             'Wrap, attribute planes, jumps and resource allocation remain outside this fixture.',
    'source_functions': {'GetFloorAttributeOfPosition': 104134, 'GetLayerOfPosition': 104743,
                         'GetChipAttributeInfoOfPosition': 106249, 'GetChipIDOfPosition': 107032},
}
(project / 'reports/field-disabled-layer-arm.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf8')
print('Exported 120 disabled-layer lookup and 96 complete motor cases; no stubs/NULL hits; old576 fixture unchanged.')
