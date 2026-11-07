"""Export synthetic actor attachment projections from the original field VM."""
import hashlib
import itertools
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
PIN = '10d02645de06db1880a7a95488c8aeeff42ece88'
BINARY = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'


def main():
    oracle = ROOT.parent / 'Python'
    for name in ('arm_harness.py', 'effect_oracle.py'):
        pinned = subprocess.check_output(['git', '-C', str(oracle), 'show', f'{PIN}:tools/{name}'])
        assert (oracle / 'tools' / name).read_bytes().replace(b'\r\n', b'\n') == pinned
    binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
    assert hashlib.sha256(binary.read_bytes()).hexdigest() == BINARY
    sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(oracle / 'tools'), str(oracle)]
    from effect_oracle import EffectOracle, Scene, archive_bytes, L

    h = EffectOracle(str(binary))
    archive = archive_bytes({0: {0: L.EffectDef(30)}})
    rows = []
    for (source, target), low, geometry in itertools.product(
            [(0, 0), (0, 1), (0, 2), (1, 0), (2, 0)], (0, 4, 8, 12, 13, 14), (0, 1, 2)):
        wrap = ((0, 0), (1, 0), (1, 1))[geometry]
        zoom = ((1., 1.), (.75, 1.25), (1.5, .5))[geometry]
        screen = ((640., 384.), (672., 352.), (624., 416.))[geometry]
        scene = Scene(h, [b'\x57'], archive, screen=screen,
                      view=dict(origin=(81, 51), layers=2, wrap=wrap, map=(12, 10), cam=(320., 192.), zoom=zoom))
        field = scene.F
        layer = h.r64(field + 0xdc40) + 0x28
        h.w8(layer + 3, wrap[1])
        h.w8(layer + 4, wrap[0])
        scroll = h.r64(field + 0xdba8)
        h.w32(scroll + 0x30, -43)
        h.w32(scroll + 0x34, 67)
        for i in range(64):
            h.w32(field + 0xc68 + i*200, -1)
        a = field + 0xc68 + 7*200
        b = field + 0xc68 + 11*200
        for ptr, words in [(a, (16, 1, 22, 4, -3, 7, 429, 200)), (b, (27, 0, 0, 0, 5, 11, 202, 170))]:
            for i, value in zip((0, 2, 5, 13, 14, 20, 21, 22), words):
                h.w32(ptr+4*i, value)
        packet = struct.pack('>7BhhBhhB', 0x25, 0, 0, 4, 7, 0, source, 16, -2, target, 27, 6, low)
        command = h.alloc(32)
        h.write(command, packet)
        h.call('_ZN10FieldClass10MoveScriptEPcPi', field, command, scene.recs[0])
        assert not h.null_faults()
        initial = scene.snapshot()['records'][0][1:13]
        assert initial[0] == 1 and initial[5:7] == [0, 1]
        tails = []
        for tick in (0, 1):
            h.w32(a + 21*4, 429 + 17*tick)
            h.w32(b + 22*4, 170 - 24*tick)
            h.w32(scroll + 0x30, -43 + 21*tick)
            h.w32(field + 0xda88, -7)
            h.w32(field + 0xda8c, 9)
            h.w32(field + 0xdaa4, (1 << 7) if tick else 0)
            h.w32(field + 0xf2cc, 0)
            h.call('_ZN10FieldClass10MoveEffectEv', field)
            assert not h.null_faults() and not h.calls
            state = scene.snapshot()
            tails.extend([state['records'][0][1], len(state['triggers']), state['ctrls'][0][4],
                          *state['obj_pos'][0][1:], *state['obj_pos'][1][1:]])
        rows.append([geometry, *packet, *initial, *tails])

    data = 'SERAPH_EFFECT_ATTACHMENT_ARM_V1\n' + ''.join(' '.join(map(str, row)) + '\n' for row in rows)
    payload = data.encode()
    (ROOT / 'tests/fixtures/field_effect_attachment_arm_166.txt').write_bytes(payload)
    print(len(rows), 'original attachment projections; SHA-256', hashlib.sha256(payload).hexdigest())


if __name__ == '__main__':
    main()
