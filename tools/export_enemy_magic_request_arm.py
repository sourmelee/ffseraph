"""Pin explicit-target enemy requests and magic-use gates to original ARM64.

This is a new, independent fixture. It does not rewrite an inherited oracle.
Request rows contain complete before/after BattleClass images, losslessly RLE
encoded as little-endian words after normalizing actor pointers to slot+1.
"""
from pathlib import Path
import hashlib
import itertools
import json
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sha = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
helper = ROOT / 'build/disabled-layer-arm-source/arm_harness.py'
binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
decompile = ROOT.parent / 'Decomp/Functions/libjniproxy_c.c'
assert sha(helper) == '8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary) == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decompile) == '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(helper.parent)]
from arm_harness import ArmHarness

h = ArmHarness(str(binary), native=('BSC_SetAttackStatus', 'SetStartAction',
    'SetChrStatusNoDisp', 'GameClass4RandEi', 'GetBuffToWord'), null_guard=True)

def find(token):
    matches = [name for name in h.fstarts.values() if token in name]
    assert len(matches) == 1, (token, matches)
    return matches[0]

game, battle, spell, command, script = [h.alloc(n) for n in (0x50000, 0x8bc8, 0x58, 0x30, 2048)]
h.set_applet(game)
a = battle + 0x1a8 + 6 * 0x840
frame = battle + 0x81cc + 0x2c
h.retval[find('GetMgcDataEi')] = spell
h.retval[find('GetCommandAbilityDataEi')] = command
rows = ['SERAPH_ENEMY_MAGIC_REQUEST_ARM_V1']
counts = {}
native_calls = 0
seam_calls = set()

def run(token, *args):
    global native_calls
    h.null_hits.clear()
    result = h.call(find(token), *args)
    native_calls += 1
    assert not h.null_hits, (token, h.null_hits)
    seam_calls.update(name for name, _ in h.calls)
    return result

def emit(tag, values):
    counts[tag] = counts.get(tag, 0) + 1
    rows.append(tag + ' ' + ' '.join(map(str, values)))

def image():
    data = bytearray(h.read(battle, 0x8bc8))
    actor_pointers = {battle + 0x1a8 + i * 0x840: i + 1 for i in range(13)}
    for offset in range(0, len(data) - 7, 4):
        value = struct.unpack_from('<Q', data, offset)[0]
        if value in actor_pointers:
            struct.pack_into('<Q', data, offset, actor_pointers[value])
    words = struct.unpack('<' + 'I' * (len(data) // 4), data)
    return ','.join(str(len(list(group))) + ':' + format(value, '08x')
                    for value, group in itertools.groupby(words))

def base(pass_index=0, queue=0, status=0, target=3, mode=2, modifiers=0):
    h.write(battle, bytes(0x8bc8))
    h.write(command, bytes(0x30))
    h.w32(battle + 0x81c0, 1)
    h.w32(frame + 0x10, 6)
    h.w32(frame + 0x24, mode)
    h.w32(frame + 0x28, target)
    h.w32(battle + 0x8130, 23)
    h.w32(battle + 0x81c4, 0x55)
    h.w32(battle + 0x81c8, modifiers)
    h.w32(battle + 0x7df4, 0x100)
    for i in range(13):
        x = battle + 0x1a8 + i * 0x840
        h.w32(x + 4, i)
        h.w32(battle + 0x8138 + 4 * i, -1 if queue != 2 else 99)
    if queue == 1:
        h.w32(battle + 0x8138 + 4 * 7, 6)
        h.w32(battle + 0x8134, 1)
    elif queue == 2:
        h.w32(battle + 0x8134, 13)
    h.w8(a, 1)
    h.w32(a + 0x14, 1)
    h.w32(a + 0xb4, status)
    h.w32(a + 0xb8, 0xffffffff)
    h.w32(a + 0xc0, 0x5a5a5a5a)
    h.w32(a + 0x41c, pass_index)
    h.w32(a + 0x418, 29)
    h.w32(a + 0x468, 99)
    h.w32(a + 0x46c, 999)
    h.w32(a + 0x434, 9)
    h.w32(a + 0x438, 8)
    h.w64(a + 0x448, battle + 0x1a8 + 5 * 0x840)
    h.w64(a + 0x450, battle + 0x1a8 + 6 * 0x840)
    h.w64(a + 0x618, battle + 0x1a8 + 9 * 0x840)
    h.w32(a + 0x608, 5)
    h.w32(a + 0x508, 0x1234)
    h.w32(a + 0x524, 0x5678)
    h.w8(a + 0x505, 91)
    h.w8(a + 0x834, 1)
    h.w32(battle + 0x7e9c, 1)
    h.w64(battle + 0x7ea0, battle + 0x1a8 + 2 * 0x840)
    h.w32(battle + 0x7f08, 1)
    h.w64(battle + 0x7f10, battle + 0x1a8 + 3 * 0x840)

def request(typ, identity, command_flags=0, command_play=1):
    h.w16(command + 0x24, command_flags)
    h.w8(command + 0x26, command_play)
    before = image()
    used = h.rand_sequence([0x87654321])
    ret = run('BSC_SetActionEii', battle, typ, identity)
    calls = [name for name, _ in h.calls]
    allowed = ('GetCommandAbilityDataEi', 'CheckEnemyPositionEv')
    assert all(any(token in name for token in allowed) for name in calls), calls
    positions = sum('CheckEnemyPositionEv' in name for name in calls)
    assert not used, used
    emit('R', [typ, identity, command_flags, command_play, ret, positions, len(used), before, image()])

# Native full-image matrix: both target-pass owners, free/existing/full queues,
# and status flags that the request deliberately does not reject.
for index, (typ, pass_index, queue, status) in enumerate(itertools.product(
        (0, 1, 2), (0, 1), (0, 1, 2), (0, 8, 0x20, 0x40))):
    modifiers = (0, 1, 0x49, 0x1000, 0x1fff)[index % 5]
    base(pass_index, queue, status, (-1, 0, 3, 12)[index % 4], (2, 5, 9)[index % 3], modifiers)
    request(typ, (1, 336, -1, 0x7fff)[index % 4], (0, 0x1000, 0x2000, 0x3000)[index % 4], 1 + index % 4)

# Exercise every BSC modifier bit independently, plus the final bit12 override.
for typ, bit in itertools.product((1, 2), range(13)):
    base(modifiers=1 << bit)
    request(typ, 336)

# Native early returns must preserve every battle byte and consume no RNG.
for typ in (0, 1, 2):
    for selected in (-1, 13, 0x7fffffff):
        base()
        h.w32(frame + 0x10, selected)
        request(typ, 336)
    base(status=0x80)
    request(typ, 336)
base()
request(3, 336)

# IsMagicUse is the enemy seal gate. It has no persistent member/castable or MP
# dependency. Native output is compared to the existing battleMagicSealedOK.
for category, status, flags in itertools.product((0, 1, 16, 17, 19, 255),
        (0, 8, 0x20, 0x28), (0, 0x20, 0x40, 0x60)):
    base(status=status)
    h.write(spell, bytes(0x58))
    h.w8(spell + 0x10, category)
    h.w8(spell + 0x20, flags)
    before_actor, before_spell = h.read(a, 0x840), h.read(spell, 0x58)
    used = h.rand_sequence([0x87654321])
    ret = run('IsMagicUseER6BTLACTi', battle, a, 336)
    assert h.read(a, 0x840) == before_actor and h.read(spell, 0x58) == before_spell
    assert not used
    assert len(h.calls) == 1 and 'GetMgcDataEi' in h.calls[0][0], h.calls
    emit('U', [category, status, flags, ret, len(used)])

# Run the original weighted opcode with BSC_SetAction as an explicitly recorded
# queue seam. This pins the <= cumulative boundary and the vectorized count9
# loop, including zero-weight candidates and Rand(0) without GetRand.
h.retval[find('BSC_SetActionEii')] = 1
packets = [bytes.fromhex('65025a0000010a010150')]
for count in (1, 2, 8, 9):
    packets.append(bytes([0x65, count]) + b''.join(bytes([0 if i < count - 1 else 9,
        i % 3]) + struct.pack('>h', 100 + i) for i in range(count)))
packets.append(bytes.fromhex('65020000000100010150'))
for packet in packets:
    for raw in (0, 89, 90, 91, 99, 0x8000005b, 0xffffffff):
        h.write(battle, bytes(0x8bc8))
        h.write(script, b'\0' + packet + b'\xff')
        h.w64(battle + 0x81b8, script)
        h.w32(battle + 0x81e0, 1)
        used = h.rand_sequence([raw])
        run('BattleScriptExecEv', battle)
        queued = [args for name, args in h.calls if 'BSC_SetActionEii' in name]
        assert len(queued) == 1, h.calls
        assert all(any(token in name for token in ('BSC_SetActionEii', 'GetRand')) for name, _ in h.calls), h.calls
        emit('W', [packet.hex(), raw, h.s32(queued[0][1]), h.s32(queued[0][2]),
            len(used), h.r32(battle + 0x81e0)])

out = ROOT / 'tests/fixtures/enemy_magic_request_arm.txt'
out.write_text('\n'.join(rows) + '\n', encoding='utf-8', newline='\n')
manifest = {
    'profiles': counts,
    'original_invocations': native_calls,
    'null_hits': 0,
    'complete_battle_image_bytes': 0x8bc8,
    'image_encoding': 'Complete little-endian uint32 image, count:hexword runs; actor pointers normalized to slot+1',
    'binary_sha256': sha(binary),
    'decompile_sha256': sha(decompile),
    'harness_sha256': sha(helper),
    'exporter_sha256': sha(Path(__file__)),
    'fixture_sha256': sha(out),
    'observed_intercepted_symbols': sorted(seam_calls),
    'authority': [
        'BattleClass::BSC_SetAction c:90960; native BSC_SetAttackStatus, SetStartAction and SetChrStatusNoDisp (null effect)',
        'BattleClass::IsMagicUse c:68461; existing battleMagicSealedOK is the same predicate',
        'BattleClass::BattleScriptExec opcode101 c:69947; native Rand and GetBuffToWord; recorded BSC_SetAction seam',
    ],
    'seams': [
        'Request GetCommandAbilityData returns allocated synthetic command; CheckEnemyPosition is recorded without position changes',
        'Explicit target requests type1/type2 perform no spell/item data lookup, castable check, cost check or RNG draw',
        'Requests compare complete normalized battle images; free/existing/full queue and early-return states are independent synthetic profiles',
        'Non-null status-effect release, default targets and party action requests remain explicit production boundaries',
        'Weighted selection consumes prescribed GetRand words; original <= cumulative boundary and zero-sum no-draw are retained',
    ],
    'scope': 'Enemy explicit-target request integration and pure enemy magic-use gate; no whole spell/item execution claim',
}
(ROOT / 'reports/enemy-magic-request-arm.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8', newline='\n')
print(json.dumps(manifest, indent=2))
