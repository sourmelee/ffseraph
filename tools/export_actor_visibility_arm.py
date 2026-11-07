"""Original MoveScript actor visibility and packed parameters fixtures."""
import argparse
from pathlib import Path
import hashlib, json, struct, sys

project = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--parameters-output', type=Path)
parser.add_argument('--harness', type=Path)
args = parser.parse_args()
helper_dir = project.parent/'Python/tools'
if args.parameters_output:
    if not args.harness:
        parser.error('--parameters-output requires the pinned --harness file')
    assert args.harness.name == 'arm_harness.py'
    assert hashlib.sha256(args.harness.read_bytes()).hexdigest() == (
        '8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104')
    helper_dir = args.harness.resolve().parent
sys.path[:0] = [str(project/'build/arm-oracle-deps'), str(helper_dir)]
from arm_harness import ArmHarness

library = project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest = hashlib.sha256(library.read_bytes()).hexdigest()
assert digest == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
native = ('GetCharaOfEventID', 'SetCharaFlags')
if args.parameters_output:
    native += ('SetCharaLookDir', 'GetBuffToLong')
h = ArmHarness(str(library), native=native, null_guard=True)
field = h.alloc(0x10000)
game = h.alloc(0x60000)
packet = h.alloc(32)
result = h.alloc(80)
h.set_applet(game)

def actor_words(seed, target, slot):
    words = []
    for _ in range(64*50):
        seed ^= (seed << 13) & 0xffffffff
        seed ^= seed >> 17
        seed ^= (seed << 5) & 0xffffffff
        words.append(seed)
    for i in range(64):
        words[i*50] = 1000+i
    words[5*50] = 0xffffffff  # Free-slot sentinel must not alias packet ID255.
    if slot >= 0:
        words[slot*50] = target
        if slot == 17:
            words[63*50] = target  # Only first matching record changes.
    return words

if args.parameters_output:
    rows = ['SERAPH_ACTOR_PARAMETERS_ARM_V1']
    for case in range(128):
        seed = 20261107 + case
        slot, target = ((0, 125), (17, 6), (63, 255), (-1, 225), (5, -1))[case % 5]
        indirect = case % 2 or target < 0
        index = (case * 71) % 256
        if case == 127:
            index = 255
        # Cycle through empty, all, singleton and mixed properties while
        # independently setting/clearing each bit in the actor flag mask.
        mask = (case * 131) & 0x7ff
        flags = (case * 239) & 0x7ff
        prop = (0, 255, *(1 << i for i in range(8)), 0xa5, 0x5a)[case % 12]
        desc = (flags << 19) | (mask << 8) | prop
        values = bytes((case * 19 + i * 53) % 256 for i in range(8) if prop & (1 << i))
        command = bytes((0x7a, int(indirect), index if indirect else target))
        command += struct.pack('>I', desc) + values
        before = struct.pack('<3200I', *actor_words(seed, target & 0xffffffff, slot))
        h.write(field+0xc68, before)
        h.w32(field+0xe9ac+4*index, target if indirect else 0)
        h.write(field+0xf46c, bytes([0xa5])*40)
        h.write(packet, command)
        h.write(result, bytes(80))
        h.null_hits.clear()
        h.call('_ZN10FieldClass10MoveScriptEPcPi', field, packet, result)
        assert not h.null_hits, h.null_hits
        calls = h.call_names()
        assert set(calls) <= {'_ZN9GameClass8_sprintfEPKcz'}, calls
        assert bool(calls) == (slot == -1), calls
        after = h.read(field+0xc68, len(before))
        at = max(slot, 0)*200
        if slot >= 0:
            assert after[:at] == before[:at] and after[at+200:] == before[at+200:]
        else:
            assert after == before
        scratch = struct.unpack('<10i', h.read(field+0xf46c, 40))
        assert scratch == (target, *([0]*9)), (case, scratch)
        expected = struct.unpack('<50i', after[at:at+200])
        rows.append(' '.join(map(str, (seed, target, slot, len(command), *command,
                                       *scratch, *expected))))
    payload = ('\n'.join(rows)+'\n').encode()
    args.parameters_output.write_bytes(payload)
    print('Exported', len(rows)-1, 'actor-parameters ARM cases', hashlib.sha256(payload).hexdigest())
    sys.exit(0)

rows = []
for case in range(64):
    seed = 20260930+case
    slot = (0,17,63,-1)[case % 4]
    target = (0,6,125,255)[case//4 % 4]
    visible = (0,1,128,255)[case//16]
    before = struct.pack('<3200I', *actor_words(seed,target,slot))
    h.write(field+0xc68, before)
    h.write(packet, bytes((0x21,target,visible)))
    h.write(result, bytes(80))
    h.null_hits.clear()
    h.call('_ZN10FieldClass10MoveScriptEPcPi', field, packet, result)
    assert not h.null_hits, h.null_hits
    calls = h.call_names()
    assert set(calls) <= {'_ZN9GameClass8_sprintfEPKcz'}, calls
    assert bool(calls) == (slot == -1), calls
    after = h.read(field+0xc68, len(before))
    # ARM must leave all non-target words intact, including all other actors.
    if slot >= 0:
        at = slot*200+18*4
        assert after[:at] == before[:at] and after[at+4:] == before[at+4:]
    else:
        assert after == before
    chosen = max(slot,0)*200
    expected = struct.unpack('<50i', after[chosen:chosen+200])
    rows.append(' '.join(map(str, (seed,target,visible,slot,*expected))))

payload = ('SERAPH_ACTOR_VISIBILITY_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(project/'tests/fixtures/field_actor_visibility_arm.txt').write_bytes(payload)
(project/'reports/field-actor-visibility-arm.json').write_text(json.dumps(dict(
    binary_sha256=digest, fixture_sha256=hashlib.sha256(payload).hexdigest(), cases=len(rows),
    first_seed=20260930, native_helpers=list(h.native),
    prescribed_services=['Diagnostic _sprintf only for missing actor IDs'],
    scope='Original MoveScript0x21 with native GetCharaOfEventID and SetCharaFlags. '
          'All 64 actor records checked for mutation scope; fixture stores full selected record. '
          'IDs0/6/125/255, visibility bytes0/1/128/255, first/middle/last/missing slots, '
          'duplicate IDs, free-slot sentinel, clean NULL guard. No appearance or frame-tail execution.'
), indent=2)+'\n', encoding='utf8')
print('Exported',len(rows),'actor-visibility ARM cases')
