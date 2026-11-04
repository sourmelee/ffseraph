"""Measure the unresolved NPC command-mode seam; never run or alter a story.

Synthetic actor/constant/animation inputs only. The complete original command
chain runs natively, without helper substitutions. Outputs are observations,
not a new NPC model or runtime implementation. Explicit output paths allow
independent captures without overwriting the historical evidence.
"""
from pathlib import Path
import argparse
import hashlib
import itertools
import json
import struct
import subprocess
import sys

sys.dont_write_bytecode = True
R = Path(__file__).resolve().parents[1]
ORACLE = 'a966923aae670491b05fa6e6eec4a02ac998b168'
BINARY = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'


def auto_traces(ArmHarness, library):
    """Observe dispatch/order with explicitly prescribed external services."""
    h = ArmHarness(str(library), native=('MoveCharaAuto', 'GameClass4Rand'), null_guard=True)
    h.arg_count = 6
    field, game, actor, constants = [h.alloc(n) for n in (0x10000, 0x60000, 200, 256)]
    h.set_applet(game)
    h.w64(game + 0x44c90, constants)
    h.w8(constants + 0x40, 5)
    symbols = {label: next(s for s in h.syms if fragment in s) for label, fragment in {
        'AUTO': '13MoveCharaAutoEPi', 'ACTIVE': '16CheckEventActiveEi',
        'PASS': '12GetPassFlagsEPiiiii', 'COMMAND': '15SetCharaCommandEPiib',
        'HIT': '19MoveCharaPassiveHitEPii', 'MOTOR': '15MoveCharaActionEPi'}.items()}
    scenarios = [(p, a, active, elapsed, frequency, flags, 0, 0)
                 for p, a, active, elapsed, frequency, flags in itertools.product(
                     range(4), [1, 2, 3, 6], [0, 1], [5, 6, 7], [0, 4], [0, 1, 0x11])]
    # Include every well-formed low/high mask, each candidate and each facing.
    for flags in range(256):
        if (flags >> 4) & ~flags & 15:
            continue
        for facing in range(4):
            for roll in range(max(1, (flags & 15).bit_count())):
                scenarios.append((2, 1, 0, 6, 4, flags, facing, roll))
    rows = []
    for pattern, action, active, elapsed, frequency, flags, facing, roll in scenarios:
        a = [0] * 50
        a[0], a[2], a[3], a[4], a[6] = 8, 1, 4, 4, facing
        a[15], a[16], a[17], a[26], a[30] = pattern, frequency, elapsed, 6, action
        h.write(actor, struct.pack('<50i', *a))
        log = []

        def record(label, count, result=0):
            def call(args):
                assert args[0] == field
                if label == 'ACTIVE':
                    assert args[1] == 8
                else:
                    assert args[1] == actor
                log.append([label, *[h.s32(v) for v in args[2:2 + count]]])
                return result
            return call

        h.retval[symbols['ACTIVE']] = record('ACTIVE', 0, active)
        h.retval[symbols['PASS']] = record('PASS', 4, flags)
        h.retval[symbols['COMMAND']] = record('COMMAND', 2)
        h.retval[symbols['HIT']] = record('HIT', 1)
        h.retval[symbols['MOTOR']] = record('MOTOR', 0)
        used = h.rand_sequence([roll])
        random_value = h.retval['_Z7GetRandv']

        def getrand(args):
            value = random_value(args)
            log.append(['RNG', value])
            return value

        h.retval['_Z7GetRandv'] = getrand
        h.null_hits.clear()
        h.call(symbols['AUTO'], field, actor)
        assert not h.null_hits
        assert set(h.call_names()) <= set(symbols.values()) | {'_Z7GetRandv'}, h.call_names()
        assert h.read(actor, 200) == struct.pack('<50i', *a), 'Unrecorded actor mutation'
        rows.append(dict(pattern=pattern, action=action, active=active, elapsed=elapsed,
                         duration=6, frequency=frequency, pass_flags=flags, facing=facing,
                         roll=roll, draws=len(used), calls=log))
    return dict(cases=len(rows), native_helpers=list(h.native), null_hits=0,
                prescribed_services=[symbols[k] for k in ['ACTIVE', 'PASS', 'COMMAND', 'HIT', 'MOTOR']] + ['_Z7GetRandv'],
                scope='Original MoveCharaAuto dispatch and call ordering; active/pass flags prescribed, '
                      'command/hit/motor recorded without effects, RNG raw value prescribed. '
                      'No GetPassFlags geometry, actual command/hit/motor chain or full-frame claim.', vectors=rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    oracle = R.parent / 'Python'
    harness = oracle / 'tools/arm_harness.py'
    committed = subprocess.check_output(['git', '-C', str(oracle), 'show', ORACLE + ':tools/arm_harness.py'])
    assert harness.read_bytes().replace(b'\r\n', b'\n') == committed.replace(b'\r\n', b'\n'), 'Unreviewed ARM harness'
    sys.path[:0] = [str(R / 'build/arm-oracle-deps'), str(harness.parent)]
    from arm_harness import ArmHarness

    library = R.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
    assert hashlib.sha256(library.read_bytes()).hexdigest() == BINARY
    helpers = ('_ZN10FieldClass', 'MtxAnmCtrl10SetAnimeID', 'MATH_')
    h = ArmHarness(str(library), native=helpers, null_guard=True)
    field, game, constants, types = [h.alloc(n) for n in (0x10000, 0x60000, 256, 64)]
    h.set_applet(game)
    h.w64(game + 0x44c90, constants)
    c = bytearray(256)
    c[0x32:0x35] = bytes([0, 8, 8])
    c[0x37:0x3f] = bytes([12, 10, 8, 6, 4, 3, 2, 1])
    c[0x40] = 5
    c[0x42:0x49] = bytes([0, 3, 7, 12, 19, 31, 45])
    c[0x4a:0x50] = bytes([8, 16, 24, 32, 40, 48])
    t = bytes([0, 1, 0, 1, 5, 9, 13, 0, 1, 2, 3])
    h.write(constants, c)
    h.write(types, t)
    rows = []
    commands = [0, 1, 2, 3, 0x10, 0x11, 0x12, 0x13, 0xb, 0x45, 0x90]
    for case, (command, mode, speed, frequency, flags) in enumerate(itertools.product(
            commands, [0, 1], [-2, -1, 0, 3, 7], [0, 2, 4], [0x4c02, 0x4d02, 0x4e02, 0x4c12])):
        h.write(field, bytes(0x10000))
        h.w64(field + 0xfbc8, types)
        slot = [0, 7, 63][case % 3]
        actor = field + 0xc68 + slot * 200
        ctrl = field + 0x3e68 + slot * 0xf0
        a = [0] * 50
        a[0], a[2], a[3], a[4], a[5] = 8, 1, 4, 4, 32
        a[6] = a[23] = a[24] = a[25] = case % 4
        a[7], a[11], a[12], a[16], a[17], a[18], a[20] = 7, 1, speed, frequency, 19, flags, slot
        a[21] = a[22] = 144
        a[26], a[27], a[29], a[30], a[38], a[39], a[40] = 12, 3, 2, 3, 0x100404, 0, 5
        a[41], a[42], a[44], a[46] = 6, 1, 1, 2  # Deliberately distinct current/base/normal parameters.
        h.write(actor, struct.pack('<50i', *a))
        h.w32(ctrl + 0x84, 2)
        h.write(ctrl + 0x88, struct.pack('<f', 7.25))
        h.write(ctrl + 0x94, struct.pack('<f', 1.5))
        h.w8(ctrl + 0x1a, 1)
        h.null_hits.clear()
        h.call('_ZN10FieldClass15SetCharaCommandEPiib', field, actor, command, mode)
        assert not h.calls, h.call_names()
        assert not h.null_hits, h.null_hits
        out = list(struct.unpack('<50i', h.read(actor, 200)))
        phase, = struct.unpack('<f', h.read(ctrl + 0x88, 4))
        rate, = struct.unpack('<f', h.read(ctrl + 0x94, 4))
        rows.append(dict(command=command, mode=mode, before=a, after=out,
                         animation=[h.r32(ctrl + 0x84, True), phase, rate]))
    result = dict(schema='ffseraph.npc-command-review/1', oracle_commit=ORACLE,
                  harness_git_sha256=hashlib.sha256(committed).hexdigest(), binary_sha256=BINARY,
                  native_helpers=list(helpers), prescribed_services=[], null_hits=0,
                  scope='SetCharaCommand in both modes; full 50 actor words and scalar animation. '
                        'No MoveCharaAuto/GetPassFlags, RNG, motor, wrap or frame-order proof.',
                  synthetic_constants=list(c), synthetic_animation_types=list(t), cases=len(rows), vectors=rows,
                  auto_dispatch=auto_traces(ArmHarness, library))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(result, separators=(',', ':')) + '\n', encoding='utf-8', newline='\n')
    print(json.dumps(dict(command_cases=len(rows), dispatch_cases=result['auto_dispatch']['cases'],
                          binary_sha256=BINARY, output_sha256=hashlib.sha256(args.output.read_bytes()).hexdigest())))


if __name__ == '__main__':
    main()
