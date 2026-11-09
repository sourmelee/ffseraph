"""Export original Android 0x68 diagonal actor walks for the native tests."""
from hashlib import sha256
from pathlib import Path
from struct import pack, unpack
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path[:0] = [str(ROOT.parent / 'Python/tools'), str(ROOT / 'build/arm-oracle-deps')]
from arm_harness import ArmHarness


def main(output):
    binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
    assert sha256(binary.read_bytes()).hexdigest() == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
    h = ArmHarness(binary, native=('_ZN10FieldClass', 'MtxAnmCtrl4Exec', 'MtxAnmCtrl10SetAnimeID', 'MATH_'), null_guard=True)
    field, game, packet, result, const, types, layer, tiles, sheets, sheet, chips = (
        h.alloc(n) for n in (0x10000, 0x60000, 32, 80, 256, 64, 40, 128, 8, 16, 32)
    )
    h.set_applet(game)
    h.w64(game + 0x44c90, const)
    c = bytearray(256)
    c[0x32:0x35] = bytes([0, 8, 8])
    c[0x37:0x3f] = bytes([12, 10, 8, 6, 4, 3, 2, 1])
    c[0x40] = 5
    c[0x42:0x47] = bytes([0, 3, 7, 12, 19])
    c[0x4a:0x50] = bytes([8, 16, 24, 32, 40, 48])
    t = bytes([0, 1, 0, 1, 5, 9, 13, 0, 1, 2, 3])
    h.write(const, c)
    h.write(types, t)
    h.w64(sheets, sheet)
    h.w64(sheet, chips)
    h.w64(sheet + 8, chips + 16)
    h.w32(chips + 4, 15)
    lines = ['SERAPH_DIAGONAL_ACTOR_WALK_ARM_V1', ' '.join(map(str, c)), ' '.join(map(str, t))]
    for cmd in range(4, 8):
        dx, dy = ((-1, -1), (-1, 1), (1, -1), (1, 1))[cmd - 4]
        # Open, mid-step, arrival, frozen look, clamped corner, wrapped
        # corner, terrain refusal, occupied destination with skip, and
        # passive contact with the controlled actor in its wait action.
        for case, ticks in enumerate((0, 3, 8, 3, 8, 8, 2, 0, 0)):
            h.write(field, bytes(0x10000))
            h.write(layer, bytes(40))
            h.write(tiles, bytes(128))
            h.w64(field + 0xfbc8, types)
            h.w64(field + 0xdaf0, sheets)
            h.w32(field + 0xdc18, 8)
            h.w32(field + 0xdc1c, 8)
            h.w32(field + 0xdc38, 1)
            h.w64(field + 0xdc40, layer)
            h.w8(layer, 1)
            h.w64(layer + 16, tiles)
            h.w8(layer + 3, int(case == 5))
            h.w8(layer + 4, int(case == 5))
            for slot in range(64):
                h.w32(field + 0xc68 + slot*200, -1)
            x = (0 if dx < 0 else 7) if case in (4, 5) else 4
            y = (0 if dy < 0 else 7) if case in (4, 5) else 4
            if case == 6:
                h.write(tiles + 2*(x + dx + 8*(y + dy)), pack('<H', 1))
                h.w32(chips + 20, 15 & ~(1 << (1 if dy < 0 else 0)))
            player = [0]*50
            player[0], player[3], player[4], player[18], player[29] = 125, 1, 1, 0xc40, 3
            if case in (7, 8):
                player[3], player[4] = x + dx, y + dy
            if case == 8:
                player[30] = 1
            h.write(field + 0xc68, pack('<50i', *player))
            h.w64(field + 0x9a68, field + 0xc68)
            slot = 7
            actor, ctrl = field + 0xc68 + slot*200, field + 0x3e68 + slot*0xf0
            a = [0]*50
            a[0], a[3], a[4], a[6], a[7] = 8, x, y, 3, 4
            a[11], a[12], a[16], a[18] = 1, -2, 3, 0x4c42
            if case == 3:
                a[18] |= 0x110
            if case == 7:
                a[18] |= 0x2000
            a[20:26] = [slot, x*32+16, y*32+16, 3, 3, 3]
            a[29], a[30], a[38], a[40] = 2, 1, x | y << 8, 1
            a[41], a[42], a[44], a[46] = 2, 3, 1, 2
            h.write(actor, pack('<50i', *a))
            h.w32(ctrl + 0x84, 4)
            h.write(ctrl + 0x88, pack('<f', 7.25))
            h.write(ctrl + 0x94, pack('<f', 1.5))
            h.w8(ctrl + 0x1a, 1)
            queue = [cmd, 0x40] if case == 7 else [cmd]
            h.write(packet, bytes([0x68, 8, 4, 0, len(queue)] + queue))
            h.write(result, bytes(80))
            h.w32(result + 8, 10)
            h.call('_ZN10FieldClass10MoveScriptEPcPi', field, packet, result)
            assert not h.calls and not h.null_hits, (cmd, case, h.call_names(), h.null_hits)
            for _ in range(ticks):
                h.call('_ZN10FieldClass14MoveCharaEventEPi', field, actor)
                assert not h.calls and not h.null_hits, (cmd, case, h.call_names(), h.null_hits)
            after = unpack('<50i', h.read(actor, 200))
            sequence = h.r32(ctrl + 0x84)
            phase = unpack('<f', h.read(ctrl + 0x88, 4))[0]
            rate = unpack('<f', h.read(ctrl + 0x94, 4))[0]
            trigger_count = h.r32(field + 0xf2cc)
            assert trigger_count <= 1
            lines.append(' '.join(map(str, [cmd, case, ticks, h.r32(chips + 20), *a, *player, *after,
                                             sequence, phase, rate, trigger_count,
                                             h.r32(field + 0xf2d0), h.r32(field + 0xf2d4)])))
    with Path(output).open('x', encoding='ascii', newline='\n') as stream:
        stream.write('\n'.join(lines) + '\n')
    print(f'{len(lines)-3} original diagonal actor queue cases')


if __name__ == '__main__':
    main(sys.argv[1])
