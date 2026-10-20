"""Original random-reference leaf/wrapper and native Rand with prescribed GetRand."""
from pathlib import Path
import hashlib
import json
import random
import sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('GameClass4RandEi',),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,field=h.alloc(0x50000),h.alloc(0x10000)
h.set_applet(game)
r=random.Random(20261020);rows=[];zero=0
for i in range(512):
    span=[0,1,2,10,100,214748364][i%6] if i<60 else r.randrange(100000)
    low=r.randrange(-2147483648,2147483648-span);high=low+span;raw=r.getrandbits(32);parameter=r.getrandbits(32)
    before=h.read(game,h._brk-game);returns=[]
    for wrapped in [False,True]:
        used=h.rand_sequence([raw]);h.null_hits.clear()
        result=h.s32(h.call(find('GetReferenceEiiii' if wrapped else 'GetReferenceRandomEiii'),field,*([15,parameter,low,high] if wrapped else [parameter,low,high])))
        assert len(used)==int(span!=0),(i,used,span)
        assert len(h.calls)==len(used) and all('GetRand' in name for name,args in h.calls),(i,h.calls)
        assert not h.null_hits and before==h.read(game,h._brk-game),(i,h.null_hits)
        returns.append(result)
    assert returns[0]==returns[1]
    zero+=int(span==0);rows.append([parameter,low,high,raw,*returns])
fixture=ROOT/'tests/fixtures/field_random_arm.txt'
fixture.write_bytes(('SERAPH_FIELD_RANDOM_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),cases=len(rows),original_executions=2*len(rows),zero_range_cases=zero,prescribed_services=['GetRand raw32 input only'],native_callees=['FieldClass::GetReferenceRandom','FieldClass::GetReference target15','GameClass::Rand'],null_hits=0,mutated_heap_images=0,scope='Nonnegative scaled ranges representable as int32. Original query/Rand arithmetic and draw count; not original platform PRNG parity.')
(ROOT/'reports/field-random-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print('512 original random leaf/wrapper pairs; native Rand, prescribed GetRand, zero NULL accesses/mutations')
