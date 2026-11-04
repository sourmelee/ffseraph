"""Export NPC integration seams and coupled original action chains.

Only synthetic inputs and observed scalar outputs are written. Existing review
evidence is consumed unchanged. Geometry prescribes collision responses; the
coupled family runs geometry/collision/command/hit/motor natively with only the
event-active answer and raw random sequence prescribed.
"""
import argparse
import json
from pathlib import Path
import random
import struct
import sys

sys.dont_write_bytecode = True
from battle_capability_census import R, git, load, sha, write
from review_npc_command_arm import ORACLE, BINARY


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output', type=Path, required=True)
    args = p.parse_args()
    helper = R.parent / 'Python/tools/arm_harness.py'
    raw = git(R.parent / 'Python', 'show', ORACLE + ':tools/arm_harness.py')
    assert helper.read_bytes().replace(b'\r\n', b'\n') == raw.replace(b'\r\n', b'\n')
    sys.path[:0] = [str(R / 'build/arm-oracle-deps'), str(helper.parent)]
    from arm_harness import ArmHarness
    binary = R.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
    assert sha(binary.read_bytes()) == BINARY
    review = load(R / 'reports/npc-command-review-arm-vectors-151.json')
    c, types = review['synthetic_constants'], review['synthetic_animation_types']
    lines = ['SERAPH_FIELD_AUTO_ARM_V1', ' '.join(map(str, c)), ' '.join(map(str, types))]
    counts = dict(C=0, D=0, P=0, F=0)

    def row(kind, values):
        lines.append(kind + ' ' + ' '.join(map(str, values)))
        counts[kind] += 1

    for v in review['vectors']:
        if v['mode'] == 0:
            row('C', [v['command'], *v['before'], *v['after'], *v['animation']])
    for v in review['auto_dispatch']['vectors']:
        log = ';'.join(','.join(map(str, entry)) for entry in v['calls'])
        row('D', [*[v[k] for k in ['pattern', 'action', 'active', 'elapsed', 'duration', 'frequency',
                                   'pass_flags', 'facing', 'roll', 'draws']], log])

    h = ArmHarness(str(binary), native=('GetPassFlags', 'GetEventData'), null_guard=True)
    h.arg_count = 8
    field, actor, table, event, layers = [h.alloc(n) for n in (0x10000, 200, 8, 64, 80)]
    h.w32(field + 0xf3d8, 1)
    h.w64(field + 0xf3e0, table)
    h.w64(table, event)
    h.w32(field + 0xdc38, 2)
    h.w64(field + 0xdc40, layers)
    PASS = '_ZN10FieldClass12GetPassFlagsEPiiiii'
    CHECK = next(s for s in h.syms if '13CheckMovePassEPiiiiii' in s)
    delta = [(0, -1), (0, 1), (-1, 0), (1, 0)]
    rng = random.Random(20261104)
    for case in range(1536):
        width, height = rng.choice([0, 1, 5, 8]), rng.choice([0, 1, 5, 8])
        pattern, layer = case % 4, rng.choice([-1, 0, 1, 2])
        edge = [-2147483648, -1, 0, 1, 2, 4, 7, 8, 2147483647]
        x, y = rng.choice(edge), rng.choice(edge)
        wrap = [((case // 4) >> i) & 1 for i in range(4)]
        rect = [rng.choice([0, 1, 3, 7, 255]) for _ in range(4)]
        request = (case // 4) % 16
        if case < 768:
            pattern, width, height = 2, 5, 5
            rect = [[0, 0, 5, 5], [1, 1, 3, 3], [2, 2, 1, 1], [0, 0, 0, 5],
                    [0, 0, 5, 0], [4, 4, 1, 1]][(case // 16) % 6]
            x, y = [(0, 0), (4, 4), (1, 1), (2, 2), (3, 3), (-1, 2), (5, 2), (2, 5)][case % 8]
            request = (case // 48) % 16
        returns = [rng.randrange(3) for _ in range(4)]
        h.w32(actor + 15 * 4, pattern)
        h.w32(actor + 19 * 4, 0)
        h.w32(field + 0xdc18, width)
        h.w32(field + 0xdc1c, height)
        h.write(event + 2, bytes(rect))
        for i in range(2):
            h.w8(layers + i * 40 + 3, wrap[2 * i])
            h.w8(layers + i * 40 + 4, wrap[2 * i + 1])
        calls = []

        def check(args):
            assert args[:2] == [field, actor]
            assert [h.s32(v) for v in args[2:5]] == [layer, x, y]
            d = delta.index(tuple(h.s32(v) for v in args[5:7]))
            calls.append(d)
            return returns[d]

        h.retval[CHECK] = check
        h.null_hits.clear()
        result = h.call(PASS, field, actor, layer, x, y, request)
        assert not h.null_hits and set(h.call_names()) <= {CHECK}, h.call_names()
        row('P', [width, height, pattern, layer, x, y, *wrap, *rect, request, *returns,
                  result, len(calls), *calls])

    h = ArmHarness(str(binary), native=(), null_guard=True)
    ACTIVE = '_ZN10FieldClass16CheckEventActiveEi'
    extra = ('MtxAnmCtrl10SetAnimeID', 'MtxAnmCtrl4Exec', 'GetBuffToWord', 'GameClass4Rand', 'MATH_')
    h.is_native = lambda name: (name.startswith('_ZN10FieldClass') and name != ACTIVE) or any(v in name for v in extra)
    h.use_block_hook()
    field, game, constants, typ, layers, tiles, sheets, sheet, chip, table, event = [
        h.alloc(n) for n in (0x10000, 0x60000, 256, 64, 40, 128, 8, 8, 16, 8, 64)]
    h.set_applet(game)
    h.w64(game + 0x44c90, constants)
    h.write(constants, bytes(c))
    h.write(typ, bytes(types))
    for case in range(384):
        h.write(field, bytes(0x10000))
        h.w64(field + 0xfbc0, constants)
        h.w64(field + 0xfbc8, typ)
        h.w32(field + 0xdc18, 8)
        h.w32(field + 0xdc1c, 8)
        h.w32(field + 0xdc38, 1)
        h.w64(field + 0xdc40, layers)
        h.write(layers, bytes(40))
        h.w8(layers, 1)
        h.w64(layers + 16, tiles)
        h.write(tiles, bytes(128))
        h.w64(field + 0xdaf0, sheets)
        h.w64(sheets, sheet)
        h.w64(sheet, chip)
        passage = [15, 0, 3, 5, 10, 12][case % 6]
        effect = 512 if case % 11 == 0 else 0
        h.write(chip, struct.pack('<4I', 0, passage, effect, 0))
        header = bytearray(64)
        header[:8] = bytes([0, 8, 0, 0, 8, 8, 1, 0])
        h.write(event, header)
        h.w32(field + 0xf3d8, 1)
        h.w64(field + 0xf3e0, table)
        h.w64(table, event)
        base = field + 0xc68
        for slot in range(64):
            h.w32(base + slot * 200, -1)
        actors = [[0] * 50 for _ in range(3)]
        for slot, a in enumerate(actors):
            a[0], a[20], a[2], a[3], a[4] = [125, 8, 9][slot], slot, 0, 2, 2
            a[6] = a[23] = a[24] = a[25] = case % 4
            a[7], a[11], a[12], a[15], a[16], a[17] = 7, 1, case % 8, 2, case % 5, [5, 6, 7][case % 3]
            a[18], a[21], a[22], a[26], a[29], a[30] = 0xc43, 80, 80, 6, 2, 1
            a[38], a[39], a[40], a[41], a[42], a[44], a[46] = 0x202, 0, 5, 6, 1, 1, 2
        npc, player, other = actors[1], actors[0], actors[2]
        npc[18] = [0xc43, 0xd43, 0xe43, 0xc53, 0xc03][case % 5]
        npc[15] = 3 if case % 13 == 0 else 2
        npc[30] = [1, 2, 3, 6][case % 4]
        dx, dy = delta[case % 4]
        player[3], player[4] = 2 + dx, 2 + dy
        player[21], player[22] = player[3] * 32 + 16, player[4] * 32 + 16
        player[38] = player[3] | (player[4] << 8)
        player[30] = 2 if case % 17 == 0 else 1
        other[3], other[4], other[21], other[22], other[38], other[23] = 4, 2, 144, 80, 0x204, 2
        other[30] = 2 if case % 7 == 0 else 1
        for slot, a in enumerate(actors):
            h.write(base + slot * 200, struct.pack('<50i', *a))
        h.w64(field + 0x9a68, base)
        ctrl = field + 0x3e68 + 0xf0
        h.w32(ctrl + 0x84, 2)
        h.write(ctrl + 0x88, struct.pack('<f', 7.25))
        h.write(ctrl + 0x94, struct.pack('<f', 1.5))
        h.w8(ctrl + 0x1a, 1)
        queued = 32 if case % 16 == 7 else 0
        h.w32(field + 0xf2cc, queued)
        for i in range(queued):
            h.w32(field + 0xf2d0 + 8 * i, 0x70 + i)
            h.w32(field + 0xf2d4 + 8 * i, -i)
        active, roll = int(case % 9 == 0), case % 4
        h.retval[ACTIVE] = active
        used = h.rand_sequence([roll])
        h.null_hits.clear()
        h.call('_ZN10FieldClass13MoveCharaAutoEPi', field, base + 200)
        assert not h.null_hits, (case, h.null_hits)
        diagnostic = '_ZN9GameClass8_sprintfEPKcz'
        assert set(h.call_names()) <= {ACTIVE, '_Z7GetRandv', diagnostic}, (case, h.call_names())
        prints = h.call_names().count(diagnostic)
        assert not prints or queued == 32, (case, h.call_names())
        out = list(struct.unpack('<50i', h.read(base + 200, 200)))
        for slot in (0, 2):
            assert h.read(base + slot * 200, 200) == struct.pack('<50i', *actors[slot])
        n = h.r32(field + 0xf2cc)
        assert n in (0, 1, 32)
        triggers = [v for i in range(n) for v in [h.r32(field + 0xf2d0 + 8 * i), h.r32(field + 0xf2d4 + 8 * i, True)]]
        phase, = struct.unpack('<f', h.read(ctrl + 0x88, 4))
        rate, = struct.unpack('<f', h.read(ctrl + 0x94, 4))
        row('F', [active, roll, passage, effect, queued, *npc, *player, *other, *out, n, *triggers,
                  h.r32(ctrl + 0x84, True), phase, rate, len(used), prints])
    payload = ('\n'.join(lines) + '\n').encode()
    args.output.mkdir(parents=True, exist_ok=True)
    (args.output / 'field_auto_arm.txt').write_bytes(payload)
    write(args.output / 'field-auto-arm.json', dict(oracle_commit=ORACLE, harness_sha256=sha(raw),
        binary_sha256=BINARY, fixture_sha256=sha(payload), cases=counts,
        new_direct_original_calls=counts['P'] + counts['F'], reused_review_cases=counts['C'] + counts['D'],
        null_hits=0, seed=20261104, exporter_sha256=sha(Path(__file__).read_bytes()),
        geometry_services=['CheckMovePass directional answers prescribed'],
        coupled_services=[ACTIVE, '_Z7GetRandv', '_ZN9GameClass8_sprintfEPKcz (full trigger queue diagnostic)'], coupled_native='All FieldClass helpers except CheckEventActive; scalar Mtx animation, Rand and buffer readers',
        scope='Geometry masks and coupled flat NPC action; event-active and raw RNG remain inputs. No full scheduler, wrapped motor, field drawing or whole-story ARM claim.'))
    print(json.dumps(dict(cases=counts, fixture_sha256=sha(payload))))


if __name__ == '__main__':
    main()
