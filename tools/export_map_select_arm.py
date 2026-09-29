"""Capture original select-map bank reset; synthetic state, no model or map load."""
from pathlib import Path
import hashlib
import json
import struct
import sys

project = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(project / 'build/arm-oracle-deps'), str(project.parent / 'Python/tools')]
from arm_harness import ArmHarness

library = project.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest = hashlib.sha256(library.read_bytes()).hexdigest()
assert digest == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
native = ('GetFlagSize', 'GetVariableSize', 'SetFlagValue', 'SetVariable')
h = ArmHarness(str(library), native=native, null_guard=True)
field = h.alloc(0x10000)
game = h.alloc(0x60000)
h.set_applet(game)
start, end = 0xe464, 0xf2cc
count = (end - start) // 4
requests = [-2147483648, -1, 0, 1, 2, 3, 4, 5, 6, 254, 255, 2147483647]


def initial_words(seed, pattern):
    words = []
    value = seed
    for _ in range(count):
        value ^= (value << 13) & 0xffffffff
        value ^= value >> 17
        value ^= (value << 5) & 0xffffffff
        words.append(0 if pattern == 0 else 0xffffffff if pattern == 1 else value)
    return words


rows = []
for base in range(6):
    for index, request in enumerate(requests):
        seed = 20260929 + base * 101 + index
        pattern = index % 3
        words = initial_words(seed, pattern)
        h.write(field + start, struct.pack(f'<{count}I', *words))
        h.w32(field + 0xe470, base)
        h.call('_ZN10FieldClass11SetVariableEiii', field, 5, 2, request)
        h.w32(game + 0x1a174, seed ^ 0xfedcba98)
        before = h.read(field, 0x10000)
        before_game = h.read(game, 0x60000)
        h.null_hits.clear()
        h.call('_ZN10FieldClass27InitFlagAndVariableOfSelectEv', field)
        assert not h.null_hits, h.null_hits
        assert not h.call_names(), h.call_names()  # All helpers must execute natively.
        after = h.read(field, 0x10000)
        # Record every bank and adjacent metadata, and prove other field/game
        # storage was preserved by the original rather than omitting it silently.
        assert before[:start] == after[:start] and before[end:] == after[end:]
        assert before_game == h.read(game, 0x60000)
        expected = struct.unpack(f'<{count}I', after[start:end])
        rows.append(' '.join(map(str, [base, request, seed, pattern, *expected,
                                      h.r32(game + 0x1a174)])))

payload = ('SERAPH_MAP_SELECT_ARM_V1\n' + '\n'.join(rows) + '\n').encode()
(project / 'tests/fixtures/field_map_select_arm.txt').write_bytes(payload)
report = dict(binary_sha256=digest, fixture_sha256=hashlib.sha256(payload).hexdigest(),
              cases=len(rows), initial_seed=20260929, native_helpers=list(native),
              prescribed_services=[], null_guard=True, snapshot_words=count,
              scope='Original InitFlagAndVariableOfSelect, all six base pages, twelve '
                    'page-selection inputs, zero/one/random bank words. Full bank and '
                    'adjacent metadata snapshot; untouched field/game memory checked. '
                    'Does not execute InitInit, LoadMap or destination actors.')
(project / 'reports/field-map-select-arm.json').write_text(
    json.dumps(report, indent=2) + '\n', encoding='utf8')
print('Exported', len(rows), 'map-select ARM cases with', count, 'snapshot words each')
