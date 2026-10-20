"""Execute original GetReference target18 against owned encounter-area words."""
from pathlib import Path
import hashlib
import json
import random
import sys

ROOT = Path(__file__).resolve().parents[1]
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
helper = ROOT / 'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper) == '8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(helper.parent)]
from arm_harness import ArmHarness

binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary) == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h = ArmHarness(str(binary), null_guard=True)
target = next(n for n in h.fstarts.values() if 'GetReferenceEiiii' in n)
game, field, areas = h.alloc(0x50000), h.alloc(0x10000), h.alloc(8 * 24)
h.set_applet(game)
h.w64(field + 0xac8, areas)
rng = random.Random(20261020)
rows = []
for i in range(512):
    count = 1 + i % 8
    words = [rng.getrandbits(32) for _ in range(count * 6)]
    for k, value in enumerate(words):
        h.w32(areas + k * 4, value)
    h.w32(field + 0xac0, count)
    area, element = rng.randrange(count), rng.randrange(6)
    if i % 4 == 0:
        area, element = -1, 6 + rng.randrange(count * 6)
    if i % 4 == 1:
        # ARM performs 32-bit arithmetic before sign extending the array index.
        area, element = 0x80000000, rng.randrange(count * 6)
    ignored = rng.getrandbits(32)
    before = h.read(game, h._brk - game)
    h.null_hits.clear()
    result = h.s32(h.call(target, field, 18, area, element, ignored))
    assert not h.calls and not h.null_hits and before == h.read(game, h._brk - game)
    rows.append([count, area, element, ignored, result, *map(h.s32, words)])
fixture = ROOT / 'tests/fixtures/field_encounter_arm.txt'
fixture.write_bytes(('SERAPH_FIELD_ENCOUNTER_ARM_V1\n' + '\n'.join(' '.join(map(str, row)) for row in rows) + '\n').encode())
report = dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',
              helper_sha256=sha(helper), binary_sha256=sha(binary),
              decompile_sha256=sha(ROOT.parent / 'Decomp/Functions/libjniproxy_c.c'),
              exporter_sha256=sha(Path(__file__)), fixture=fixture.relative_to(ROOT).as_posix(),
              fixture_sha256=sha(fixture), cases=len(rows), original_executions=len(rows),
              null_hits=0, mutated_heap_images=0, prescribed_services=[],
              scope='GetReference target18; valid allocated linear indices including adjacent-row aliases and 32-bit arithmetic. Unsafe wild pointers remain unsupported.')
(ROOT / 'reports/field-encounter-arm.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
print('512 original encounter-reference executions; zero services, NULL accesses or heap mutations')
