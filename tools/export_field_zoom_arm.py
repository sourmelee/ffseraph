"""SetMapZoom/MoveMapZoom/IsMapZoomActive from the original binary, frozen harness."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert hashlib.sha256(helper.read_bytes()).hexdigest()=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert hashlib.sha256(binary.read_bytes()).hexdigest()=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
native=('10SetMapZoomEii','11MoveMapZoomEv','15IsMapZoomActiveEv','GetBuffToWord','MATH_')
h=ArmHarness(str(binary),native=native,null_guard=True)
game,field,constants=[h.alloc(n) for n in (0x50000,0x10000,0x100)];h.set_applet(game)
h.w64(field+0xfbc0,constants)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
r=random.Random(20261021);rows=[];stubs=set();edge=[-2147483648,-2147483647,-2,-1,0,1,2,3,32767,2147483647]
for case in range(512):
    kind=case//256;initial=[r.getrandbits(32) for _ in range(22)]
    lo=r.choice([-32768,-2,0,2048,4096,32767]);hi=r.choice([-32768,-1,0,2048,4096,32767]);target=r.choice(edge+[r.randint(-100000,100000)]);frames=r.choice(edge)
    initial[20]=r.choice(edge)&0xffffffff;initial[21]=r.choice(edge)&0xffffffff
    count=r.choice([0,1,30,31,32]);trig=[(1+i%7,i-16) for i in range(count)]
    h.write(constants+0x9f,struct.pack('>hh',lo,hi));h.write(field+0xf9d0,struct.pack('<22I',*initial))
    h.w32(field+0xf2cc,count);h.write(field+0xf2d0,bytes(32*8))
    for i,(t,p) in enumerate(trig):h.w32(field+0xf2d0+8*i,t);h.w32(field+0xf2d4+8*i,p&0xffffffff)
    h.null_hits.clear()
    if kind==0:h.call(find('10SetMapZoomEii'),field,target,frames)
    else:h.call(find('11MoveMapZoomEv'),field)
    assert not h.null_hits,(case,h.null_hits)
    for n,a in h.calls:assert '_sprintf' in n,(case,n,a);stubs.add(n)
    prints=len(h.calls);expected=[h.r32(field+0xf9d0+4*i) for i in range(22)];n=h.r32(field+0xf2cc)
    out=[(h.r32(field+0xf2d0+8*i),h.r32(field+0xf2d4+8*i)) for i in range(n)]
    active=h.call(find('15IsMapZoomActiveEv'),field)&1;assert not h.null_hits
    rows.append([kind,*initial,lo,hi,target,frames,count,*expected,n,prints,active,*[v for pair in out for v in pair]])
payload=('SERAPH_FIELD_ZOOM_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode()
(ROOT/'tests/fixtures/field_zoom_arm.txt').write_bytes(payload)
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_snapshot=str(helper.relative_to(ROOT)).replace('\\','/'),helper_sha256=hashlib.sha256(helper.read_bytes()).hexdigest(),
    binary='../Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so',binary_sha256=hashlib.sha256(binary.read_bytes()).hexdigest(),
    decompile='../Decomp/Functions/libjniproxy_c.c',decompile_sha256=hashlib.sha256((ROOT.parent/'Decomp/Functions/libjniproxy_c.c').read_bytes()).hexdigest(),
    fixture='tests/fixtures/field_zoom_arm.txt',fixture_sha256=hashlib.sha256(payload).hexdigest(),exporter_sha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
    seed=20261021,cases=len(rows),set_zoom=256,move_zoom=256,active_queries=512,native=list(native),prescribed_services=sorted(stubs),null_hits=0,
    scope='Complete 22-word selection image, trigger queue/count, overflow diagnostic count and active result. Only diagnostic printf prescribed; no rendering/GL/frame-driver parity claimed.')
(ROOT/'reports/field-zoom-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'original zoom records, zero NULL accesses.')
