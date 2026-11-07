"""Export synthetic SetMagicDamage results through FFOracle's pinned ARM runner."""

import hashlib
from pathlib import Path
import random
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ORACLE = ROOT.parent / 'Python'
ORACLE_HEAD = '10d02645de06db1880a7a95488c8aeeff42ece88'
BINARY = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
BINARY_SHA = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
SET_MAGIC_DAMAGE = '_ZN11BattleClass14SetMagicDamageER6BTLACTS1_'


def normalized_hash(oracle, member_actor, targets):
    image = bytearray(oracle.read(oracle.BC, 0x8bc8))
    pointers = {0x7f10 + 8 * i: slot + 1 for i, slot in enumerate(targets)}
    pointers[oracle.actor(member_actor) - oracle.BC + 8] = 1
    for offset, value in pointers.items():
        image[offset:offset+8] = value.to_bytes(8, 'little')
    result = 14695981039346656037
    for byte in image:
        result = ((result ^ byte) * 1099511628211) & 0xffffffffffffffff
    return result


def generate(oracle):
    rng = random.Random(167)
    rows = ['SERAPH_WEAPON_STATUS_MAGIC_ARM_V1']
    for side in (0, 1):
        caster, target, other = (0, 5, 6) if side == 0 else (5, 0, 1)
        for ordinary, timed in ((1, 0), (0x402, 0), (0x800, 0), (0x1000, 0),
                                (0, 4), (0, 0x20), (0, 0x24)):
            for variant in range(6):
                oracle.reset()
                oracle.null_hits.clear()
                rows.append(f'C S {caster} {target}')

                def write(kind, offset, value, width=4):
                    rows.append(f'{kind} {offset} {width} {value}')
                    base = {'B': oracle.BC, 'G': oracle.magic(336), 'M': oracle.member(0)}[kind]
                    getattr(oracle, f'w{width * 8}')(base + offset, value)

                def actor(slot, offset, value, width=4):
                    write('B', oracle.actor(slot) - oracle.BC + offset, value, width)

                member_actor = caster if side == 0 else target
                rows.append(f'MP {member_actor}')
                oracle.w64(oracle.actor(member_actor) + 8, oracle.member(0))
                for slot in (caster, target, other):
                    actor(slot, 0, 1, 1)
                    actor(slot, 4, slot)
                    actor(slot, 0x14, side if slot == caster else 1 - side)
                    for offset, value in ((0x2c, 1000), (0x30, 700), (0xa8, 100), (0x140, 32),
                                          (0x144, 32), (0x148, 100), (0x14c, 32), (0x150, 100),
                                          (0x174, -1)):
                        actor(slot, offset, value)
                for offset, value in ((0x3c, 27), (0x4c, 20), (0x50, 4), (0x46c, 336), (0x468, 1)):
                    actor(caster, offset, value)
                actor(caster, 0x630, variant % 2, 1)
                actor(target, 0xbc, 1)
                actor(target, 0xc8, 23)
                if variant == 1:
                    actor(target, 0x94, ordinary & -ordinary)
                    actor(target, 0x98, timed & -timed)
                if variant == 2:
                    actor(target, 0xb8, 0x10000)
                    actor(target, 0x98, timed)
                if variant == 4:
                    actor(other, 0xb4, 0x40)
                for offset, value in ((0x20c, 20), (0x210, 200), (0x184, 0)):
                    write('M', offset, value)
                for offset, width, value in (
                    (0x10, 1, 17), (0x1a, 1, 100), (0x1e, 2, 100), (0x22, 2, 1),
                    (0x24, 2, 1), (0x28, 2, 8), (0x2a, 2, (100, 125, 200)[variant % 3]),
                    (0x32, 2, 41), (0x38, 4, timed), (0x3e, 1, int(bool(ordinary))),
                    (0x40, 2, ordinary), (0x42, 2, 0x100 if variant == 5 else 0),
                    (0x46, 2, 1), (0x56, 2, 0x400 if variant % 2 else 0),
                ):
                    write('G', offset, value, width)
                targets = [target, other] if variant >= 3 else [target]
                write('B', 0x7f08, len(targets))
                for index, slot in enumerate(targets):
                    offset = 0x7f10 + index * 8
                    rows.append(f'P {offset} {slot}')
                    oracle.w64(oracle.BC + offset, oracle.actor(slot))
                raw = [rng.getrandbits(32) for _ in range(4)]
                rows.append('R ' + ' '.join(map(str, raw)))
                used = oracle.rand_sequence(raw)
                oracle.call(SET_MAGIC_DAMAGE, oracle.BC, oracle.actor(caster), oracle.actor(target))
                assert not oracle.null_hits, oracle.null_hits
                assert all('GetRand' in name for name, _ in oracle.calls), oracle.calls
                rows.append(f'E 0 {len(used)} {normalized_hash(oracle, member_actor, targets)} 0')
    return ('\n'.join(rows) + '\n').encode()


def main():
    assert hashlib.sha256(BINARY.read_bytes()).hexdigest() == BINARY_SHA
    for name in ('tools/arm_harness.py', 'tools/battle_oracle.py'):
        pinned = subprocess.check_output(['git', '-C', str(ORACLE), 'show', f'{ORACLE_HEAD}:{name}'])
        assert (ORACLE / name).read_bytes().replace(b'\r\n', b'\n') == pinned
    sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(ORACLE / 'tools')]
    from battle_oracle import BattleOracle

    oracle = BattleOracle(str(BINARY))
    oracle.enable_null_guard()
    fixture = ROOT / 'tests/fixtures/weapon_status_magic_arm_167.txt'
    data = generate(oracle)
    fixture.write_bytes(data)
    print(f'{fixture.name} {hashlib.sha256(data).hexdigest()}')


if __name__ == '__main__':
    main()
