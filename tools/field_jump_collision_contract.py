"""Export synthetic same-layer jump collision and actor-queue projections."""
from pathlib import Path
import hashlib
import itertools
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ORACLE = '10d02645de06db1880a7a95488c8aeeff42ece88'
BINARY = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sha = lambda raw: hashlib.sha256(raw).hexdigest()


def main():
    oracle = ROOT.parent / 'Python'
    harness = subprocess.check_output(
        ['git', '-C', str(oracle), 'show', ORACLE + ':tools/arm_harness.py'])
    assert (oracle / 'tools/arm_harness.py').read_bytes().replace(b'\r\n', b'\n') == harness
    binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
    assert sha(binary.read_bytes()) == BINARY
    sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(oracle / 'tools')]
    from arm_harness import ArmHarness

    h = ArmHarness(str(binary), native=('_ZN10FieldClass', 'GetBuffToWordPci', 'MtxAnmCtrl4Exec',
                                       'MtxAnmCtrl10SetAnimeID', 'MATH_', 'GetParabolaY'), null_guard=True)
    field, game, constants, types, layers, tiles, sheets, sheet, chip, events, event = [
        h.alloc(n) for n in (0x10000, 0x60000, 256, 64, 40, 128, 8, 8, 16, 8, 64)]
    h.set_applet(game)
    h.w64(game + 0x44c90, constants)
    c = bytearray(256)
    c[0x32:0x35] = bytes([0, 8, 8])
    c[0x37:0x3f] = bytes([12, 10, 8, 6, 4, 3, 2, 1])
    c[0x40] = 5
    c[0x42:0x49] = bytes([0, 3, 7, 12, 19, 31, 45])
    c[0x4a:0x50] = bytes([8, 16, 24, 32, 40, 48])
    c[0x5a] = 16
    t = bytes([0, 1, 0, 1, 5, 9, 13, 0, 1, 2, 3])
    h.write(constants, c)
    h.write(types, t)
    h.w8(layers, 1)
    h.w64(layers + 0x10, tiles)
    h.w64(sheets, sheet)
    h.w64(sheet, chip)
    h.w64(events, event)
    base = field + 0xc68
    actor = base + 7 * 200
    control = field + 0x3e68 + 7 * 0xf0
    queue_address = field + 0x7a68 + 7 * 128
    cases = [
        # chip effect, event (0 absent, 1 other, 2 self), occupant (0 absent, 1 current, 2 reserved, 3 noncollidable)
        (0, 0, 0), (1, 0, 0), (3, 0, 0), (514, 0, 0), (0, 1, 0),
        (0, 2, 0), (2, 1, 0), (0, 0, 1), (0, 0, 2), (0, 0, 3), (2, 1, 1)
    ]
    stationary = itertools.product([()], [0], cases, (0, 7), (0, 1), (0x30, 0x32), (0, 5))
    moving = itertools.product([(0,), (1,), (2,), (3,), (0, 3), (2, 2), (0, 1)], [0, 15],
                               [(0, 0, 0), (2, 1, 0), (0, 1, 0), (0, 0, 2)], [7], [0],
                               (0x30, 0x32), (0, 5, 8, 9))
    steps = [(0, -1), (0, 1), (-1, 0), (1, 0)]
    rows, results = [], [0, 0, 0]
    for moves, directions, (effect, event_kind, occupant), player, skip, cmd, ticks in itertools.chain(stationary, moving):
        x = 4 + sum(steps[move][0] for move in moves)
        y = 4 + sum(steps[move][1] for move in moves)
        h.write(field, bytes(0x10000))
        for i in range(64):
            h.w32(base + i * 200, -1)
        h.w64(field + 0xfbc8, types)
        h.w32(field + 0xdc18, 8)
        h.w32(field + 0xdc1c, 8)
        h.w32(field + 0xdc38, 1)
        h.w64(field + 0xdc40, layers)
        h.w64(field + 0xdaf0, sheets)
        h.w32(chip + 4, directions)
        h.w32(chip + 8, effect)
        h.w64(field + 0x9a68, base + player * 200)
        h.w64(field + 0xf3e0, events)
        h.w32(field + 0xf3d8, bool(event_kind))
        header = bytearray(64)
        header[:8] = bytes([0, 8 if event_kind == 2 else 9, x, y, 1, 1, 1, 1])
        h.write(event, header)
        a, other = [0] * 50, [0] * 50
        a[0], a[3], a[4], a[7] = 8, 4, 4, 2
        a[12], a[16], a[18], a[20] = 2, 4, 0xc43 | (skip << 13), 7
        a[21], a[22], a[28], a[29], a[30], a[38] = 144, 144, -1, 2, 1, 0x404
        a[40], a[41], a[42], a[44], a[46] = 5, 2, 4, 1, 2
        other[0], other[3], other[4] = (9 if occupant else -1), x, (y - 1 if occupant == 2 else y)
        other[18] = 0 if occupant in (0, 3) else 0xc40
        other[23] = 1
        other[30] = 2 if occupant == 2 else 1
        other[38] = x | (other[4] << 8)
        h.write(actor, struct.pack('<50i', *a))
        h.write(base, struct.pack('<50i', *other))
        h.w32(control + 0x84, 2)
        h.write(control + 0x88, struct.pack('<f', 7.25))
        h.write(control + 0x94, struct.pack('<f', 1.5))
        h.w8(control + 0x1a, 1)
        queue = [cmd, *moves, 0x31, 0x40]
        h.write(queue_address, struct.pack('<32i', *queue, *([0] * (32 - len(queue)))))
        h.null_hits.clear()
        result = h.call('_ZN10FieldClass13CheckMovePassEPiiiiii', field, actor, 0, 4, 4, x - 4, y - 4)
        results[result] += 1
        assert not h.calls and not h.null_hits, (h.call_names(), h.null_hits)
        h.call('_ZN10FieldClass24SetCharaEventActionStartEPiiiii', field, actor, 10, 4, 0, len(queue))
        assert not h.calls and not h.null_hits, (h.call_names(), h.null_hits)
        for _ in range(ticks):
            h.call('_ZN10FieldClass14MoveCharaEventEPi', field, actor)
            assert not h.calls and not h.null_hits, (h.call_names(), h.null_hits)
        out = struct.unpack('<50i', h.read(actor, 200))
        assert h.read(base, 200) == struct.pack('<50i', *other)
        seq = h.r32(control + 0x84, True)
        phase, = struct.unpack('<f', h.read(control + 0x88, 4))
        rate, = struct.unpack('<f', h.read(control + 0x94, 4))
        rows.append([directions, effect, event_kind, player, cmd, ticks, result, x, y, len(moves), *moves,
                     *a, *other, *out, seq, phase, rate])
    payload = ('SERAPH_FIELD_JUMP_COLLISION_ARM_V1\n' + ' '.join(map(str, c)) + '\n' +
               ' '.join(map(str, t)) + '\n' + '\n'.join(' '.join(map(str, row)) for row in rows) + '\n').encode()
    (ROOT / 'tests/fixtures/field_jump_collision_arm_164.txt').write_bytes(payload)
    print(len(rows), 'original jump queue cases; pass / terrain / actor counts', results, 'fixture SHA-256', sha(payload))


if __name__ == '__main__':
    main()
