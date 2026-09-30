"""Native MoveScript0x20 packet, lookup and position helpers; no prescribed callees."""
from pathlib import Path
import hashlib
import json
import struct
import sys

project = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(project/'build/arm-oracle-deps'), str(project.parent/'Python/tools')]
from arm_harness import ArmHarness

library = project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest = hashlib.sha256(library.read_bytes()).hexdigest()
assert digest == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers = ('GetCharaOfEventID', 'SetCharaPosition', 'CompressPosition', 'MATH_')
h = ArmHarness(str(library), native=helpers, null_guard=True)
field, game, packet, result = h.alloc(0x10000), h.alloc(0x60000), h.alloc(32), h.alloc(80)
h.set_applet(game)
symbol = '_ZN10FieldClass10MoveScriptEPcPi'


def random_words(seed):
    words = []
    for _ in range(64*50):
        seed ^= (seed << 13) & 0xffffffff
        seed ^= seed >> 17
        seed ^= (seed << 5) & 0xffffffff
        words.append(seed)
    for i in range(64):
        words[i*50] = 1000+i
    words[5*50] = 0xffffffff
    return words


def signed(n):
    return n if n < 0x80000000 else n-0x100000000


edges = (-0x80000000, 0x7fffffff, -33, -31, -1, 0, 31, 33, 0x04000000,
         0x07ffffff, -0x08000000, 255)
indirect_masks = (0, 63, 1, 2, 4, 8, 16, 32)
work_indices = (32, 47, 111, 112, 191, 255)
rows = []
mutated_words = set()
for update_mask in range(32):
    for pattern, indirect in enumerate(indirect_masks):
        case = update_mask*8+pattern
        seed = 20261001+case
        width = (1, 27, 256, 0x7fffffff)[(update_mask+pattern) % 4]
        height = (45, 1, 255, 0x40000000)[(update_mask*3+pattern) % 4]
        literal = [(0, 6, 125, 255)[(update_mask+pattern) % 4],
                   (0, 255, 128, 3)[update_mask % 4],
                   (0, 255, 128, 27)[(update_mask+pattern) % 4],
                   (255, 0, 129, 45)[(update_mask*3+pattern) % 4],
                   (update_mask*3+pattern) % 8,
                   (0, 128, 255, 31)[(update_mask+pattern) % 4]]
        work = [(-1, -0x80000000, 0x7fffffff, 6, 125, 255, -17, 0)[update_mask % 8],
                edges[(update_mask+pattern) % len(edges)],
                edges[(update_mask*3+pattern) % len(edges)],
                edges[(update_mask*5+pattern+2) % len(edges)],
                (update_mask+pattern*3) % 8,
                edges[(update_mask+pattern*2+3) % len(edges)]]
        operands = [work_indices[i] if indirect & (1 << i) else literal[i] for i in range(6)]
        target = work[0] if indirect & 1 else literal[0]
        slot = 5 if target == -1 else (0, 17, 63)[case % 3]
        duplicate = 63 if slot in (5, 17) else -1
        actors = random_words(seed)
        chosen = actors[slot*50:(slot+1)*50]
        chosen[0] = target & 0xffffffff
        chosen[2] = edges[(update_mask+pattern*3) % len(edges)] & 0xffffffff
        chosen[3] = edges[(update_mask+pattern) % len(edges)] & 0xffffffff
        chosen[4] = edges[(update_mask*3+pattern) % len(edges)] & 0xffffffff
        chosen[5] = edges[(update_mask+pattern*2) % len(edges)] & 0xffffffff
        chosen[18] = (chosen[18] & ~0x100) | (0x100 if (update_mask ^ pattern) & 1 else 0)
        chosen[23] = (update_mask+pattern) % 8
        actors[slot*50:(slot+1)*50] = chosen
        if duplicate >= 0:
            actors[duplicate*50] = target & 0xffffffff
        h.write(field, bytes(0x10000))
        before_actors = struct.pack('<3200I', *actors)
        h.write(field+0xc68, before_actors)
        # Original actor controllers and work storage must not change.
        h.write(field+0x3e68, bytes((i*29+case) & 255 for i in range(64*0xf0)))
        h.w32(field+0xdc18, width)
        h.w32(field+0xdc1c, height)
        for index, value in zip(work_indices, work):
            h.w32(field+0xe9ac+index*4, value)
        h.write(packet, bytes((0x20, update_mask, indirect, *operands)))
        h.write(result, bytes([0x5a])*80)
        before_field = h.read(field, 0x10000)
        before_game = h.read(game, 0x60000)
        h.null_hits.clear()
        h.call(symbol, field, packet, result)
        assert not h.calls, (case, h.call_names())
        assert not h.null_hits, (case, h.null_hits)
        after = h.read(field+0xc68, len(before_actors))
        assert after[:slot*200] == before_actors[:slot*200]
        assert after[(slot+1)*200:] == before_actors[(slot+1)*200:]
        expected = struct.unpack('<50i', after[slot*200:(slot+1)*200])
        allowed = {2, 3, 4, 5, 6, 21, 22, 23, 24, 25, 38}
        for word in range(50):
            if expected[word] != signed(chosen[word]):
                mutated_words.add(word)
                assert word in allowed, (case, word)
        after_field = bytearray(h.read(field, 0x10000))
        # MoveScript's own argument scratch area is distinct from actor ownership.
        after_field[0xf46c:0xf494] = before_field[0xf46c:0xf494]
        after_field[0xc68+slot*200:0xc68+(slot+1)*200] = before_field[0xc68+slot*200:0xc68+(slot+1)*200]
        assert after_field == before_field, case
        assert h.read(game, 0x60000) == before_game, case
        assert h.read(result, 80) == bytes([0x5a])*80, case
        rows.append(' '.join(map(str, (seed, width, height, slot, duplicate, update_mask,
                                      indirect, *operands, *work,
                                      *map(signed, chosen), *expected))))

# Missing ID is a real invalid dereference, not an additional passing native case.
probe = ArmHarness(str(library), native=helpers, null_guard=True)
pf, pg, pp, pr = probe.alloc(0x10000), probe.alloc(0x60000), probe.alloc(16), probe.alloc(80)
probe.set_applet(pg)
for i in range(64):
    probe.w32(pf+0xc68+i*200, 1000+i)
probe.w32(pf+0xdc18, 27)
probe.w32(pf+0xdc1c, 45)
probe.write(pp, bytes((0x20, 31, 0, 250, 0, 1, 1, 0, 0)))
probe.call(symbol, pf, pp, pr)
assert probe.null_hits, 'Expected original missing-ID NULL access'

payload = ('SERAPH_ACTOR_POSITION_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(project/'tests/fixtures/field_actor_position_arm.txt').write_bytes(payload)
(project/'reports/field-actor-position-arm.json').write_text(json.dumps(dict(
    binary_sha256=digest, fixture_sha256=hashlib.sha256(payload).hexdigest(), cases=len(rows),
    first_seed=20261001, native_helpers=list(helpers), prescribed_services=[],
    update_masks=list(range(32)), indirect_masks=list(indirect_masks), work_indices=list(work_indices),
    observed_mutated_actor_words=sorted(mutated_words),
    missing_id_probe=dict(passing_case=False, null_hits=[dict(pc=hex(pc), address=hex(address),
        size=size, write=write) for pc,address,size,write in probe.null_hits]),
    scope='Native MoveScript0x20, GetCharaOfEventID, SetCharaPosition, CompressPosition and MATH helpers. '
          '256 packet cases with clean NULL guard; every actor word, unrelated actor slot, controller bytes, '
          'work storage, game bytes and script result checked. All32 update masks crossed with literal/all/single '
          'indirection, unsigned high bytes, work aliases32..255, signed extremes, wrapping pixel/origin arithmetic, '
          'clamps, recentering, truncated old elevation, look lock, duplicate IDs and indirect target-1. '
          'A separate missing-ID NULL probe is not counted as a passing case. No frame-tail or renderer claim.'
), indent=2)+'\n', encoding='utf8')
print('Exported', len(rows), 'actor-position ARM cases; fixture SHA256', hashlib.sha256(payload).hexdigest())
