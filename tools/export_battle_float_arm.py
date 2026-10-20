"""Original SetMagicStatus(_,0,_), including both immunity predicates."""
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
target = next(n for n in h.fstarts.values() if 'SetMagicStatusER6BTLACTii' in n)
game, battle, actor = h.alloc(0x50000), h.alloc(0x9000), h.alloc(0x840)
h.set_applet(game)
rng = random.Random(20261022)
rows = []
for i in range(512):
    original = bytes(rng.randrange(256) for _ in range(0x840)); h.write(actor, original)
    h.null_hits.clear()
    value = h.call(target, battle, actor, 0, rng.getrandbits(32))
    after = h.read(actor, 0x840)
    assert not h.calls and not h.null_hits
    assert original[:0xb4] == after[:0xb4] and original[0xb8:] == after[0xb8:]
    rows.append([original[0x95], int.from_bytes(original[0x98:0x9c], 'little'),
                 int.from_bytes(original[0xb4:0xb8], 'little'),
                 int.from_bytes(after[0xb4:0xb8], 'little'), value])
fixture = ROOT / 'tests/fixtures/battle_float_arm.txt'
fixture.write_bytes(('SERAPH_BATTLE_FLOAT_ARM_V1\n' + '\n'.join(' '.join(map(str, row)) for row in rows) + '\n').encode())
report = dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96', helper_sha256=sha(helper), binary_sha256=sha(binary),
              decompile_sha256=sha(ROOT.parent / 'Decomp/Functions/libjniproxy_c.c'), exporter_sha256=sha(Path(__file__)),
              fixture=fixture.relative_to(ROOT).as_posix(), fixture_sha256=sha(fixture), cases=len(rows), original_executions=len(rows),
              prescribed_services=[], null_hits=0, scope='SetMagicStatus type0 only; full actor image unchanged outside status word.')
(ROOT / 'reports/battle-float-arm.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
print('512 original Float status applications; full actor image mutation footprint verified')
