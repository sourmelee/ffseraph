"""Original MoveScript0x24 lookup/flag mutation; all 64 actor records checked."""
from pathlib import Path
import hashlib, json, struct, sys

project = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(project/'build/arm-oracle-deps'), str(project.parent/'Python/tools')]
from arm_harness import ArmHarness

library = project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest = hashlib.sha256(library.read_bytes()).hexdigest()
assert digest == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h = ArmHarness(str(library), native=('GetCharaOfEventID', 'SetCharaFlags'), null_guard=True)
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

rows = []
for case in range(64):
    seed = 20260930+case
    slot = (0,17,63,-1)[case % 4]
    target = (0,6,125,255)[case//4 % 4]
    enabled = (0,1,128,255)[case//16]
    before = struct.pack('<3200I', *actor_words(seed,target,slot))
    h.write(field+0xc68, before)
    h.write(packet, bytes((0x24,target,enabled)))
    h.write(result, bytes(80))
    all_before=h.read(field,0x10000)
    h.null_hits.clear()
    h.call('_ZN10FieldClass10MoveScriptEPcPi', field, packet, result)
    assert not h.null_hits, h.null_hits
    calls = h.call_names()
    assert set(calls) <= {'_ZN9GameClass8_sprintfEPKcz'}, calls
    assert bool(calls) == (slot == -1), calls
    after = h.read(field+0xc68, len(before))
    all_after=h.read(field,0x10000)
    assert all_after[:0xc68]==all_before[:0xc68] and all_after[0xc68+len(before):]==all_before[0xc68+len(before):]
    assert h.read(result,80)==bytes(80)
    # ARM must leave all non-target words intact, including all other actors.
    if slot >= 0:
        at = slot*200+18*4
        assert after[:at] == before[:at] and after[at+4:] == before[at+4:]
    else:
        assert after == before
    chosen = max(slot,0)*200
    expected = struct.unpack('<50i', after[chosen:chosen+200])
    rows.append(' '.join(map(str, (seed,target,enabled,slot,*expected))))

payload = ('SERAPH_ACTOR_COLLISION_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(project/'tests/fixtures/field_actor_collision_arm.txt').write_bytes(payload)
(project/'reports/field-actor-collision-arm.json').write_text(json.dumps(dict(
    binary_sha256=digest, fixture_sha256=hashlib.sha256(payload).hexdigest(), cases=len(rows),
    first_seed=20260930, native_helpers=list(h.native),
    prescribed_services=['Diagnostic _sprintf only for missing actor IDs'],
    scope='Original MoveScript0x24 with native GetCharaOfEventID and SetCharaFlags. '
          'All 64 actor records checked for mutation scope; fixture stores full selected record. '
          'IDs0/6/125/255, collision enable bytes0/1/128/255, first/middle/last/missing slots, '
          'duplicate IDs, free-slot sentinel, clean NULL guard. No appearance or frame-tail execution.'
), indent=2)+'\n', encoding='utf8')
print('Exported',len(rows),'actor-collision ARM cases')
