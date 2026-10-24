"""Original walking-Poison predicate and complete persistent-member mutations."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('_ZN10FieldClass','GetPartyMemberData','MATH_'),null_guard=True)
game,field,fc=[h.alloc(n) for n in (0x50000,0x10000,256)]
h.set_applet(game);h.w64(game+0x44c90,fc)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
def fnv(data):
 v=14695981039346656037
 for b in data:v=((v^b)*1099511628211)&0xffffffffffffffff
 return v
r=random.Random(20261024);rows=[];edge=[-2147483648,-1,0,1,2,16,9999,2147483647]
for case in range(512):
 h.write(game+0x1a180,bytes(8*0x4c4));h.w32(game+0x21424,0)
 ids=[r.choice([-1,*range(8)]) for _ in range(8)]
 if case%8==0:ids=[0]*8 # Same persistent owner must be damaged8 times.
 values=[(r.choice(edge),r.choice(edge),r.choice([0,1,3,0x41,0x81,0xc1,0x2001,r.getrandbits(32)])) for _ in range(8)]
 steps=r.choice(edge);period=r.choice([0,1,2,6,255]);divisor=r.choice([0,1,2,16,255]);index=r.randrange(128)
 if case%8==1:period=4;steps=[3,4,5,8][(case//8)%4] # Retail cadence and its exact boundaries.
 h.w8(fc+0x83,divisor);h.w8(fc+0x85,period);h.w8(fc+0x2f,index);h.w32(field+0xe7ac+4*index,steps)
 for i,member in enumerate(ids):h.w32(game+0x21428+4*i,member)
 for i,(hp,maximum,status) in enumerate(values):
  p=game+0x1a180+0x4c4*i;h.write(p,bytes((case+17*i+13*j)&255 for j in range(0x4c4)))
  for off,value in [(0x118,hp),(0x1f0,maximum),(0x120,status)]:h.w32(p+off,value)
 before=h.read(game+0x1a180,8*0x4c4);h.calls.clear();h.null_hits.clear()
 due=h.call(find('IsDamagedPoisonEv'),field)&0xffffffff
 assert not h.calls and not h.null_hits,(case,h.calls,h.null_hits)
 assert before==h.read(game+0x1a180,8*0x4c4),'predicate mutated members'
 sound=[];h.retval[find('ReserveSEEi')]=lambda args:sound.append(args[1]) or 0
 h.calls.clear();h.null_hits.clear();h.call(find('DamagedPoisonEv'))
 assert not h.null_hits,(case,h.null_hits)
 assert all('ReserveSEEi' in n for n,args in h.calls),(case,h.calls)
 after=h.read(game+0x1a180,8*0x4c4)
 rows.append([case,steps,period,divisor,*ids,*[v for triple in values for v in triple],due,len(sound),*[struct.unpack_from('<i',after,0x4c4*i+0x118)[0] for i in range(8)],fnv(after)])
 assert all(v==12 for v in sound)
fixture=ROOT/'tests/fixtures/walking_poison_arm.txt'
fixture.write_bytes(('SERAPH_WALKING_POISON_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode())
report=dict(cases=512,original_invocations=1024,binary_sha256=sha(binary),harness_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',harness_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),null_hits=0,seams=['Only ReserveSE is intercepted to record every original ordered request. Party lookup and all member mutations execute natively.'],scope='Eight slots, holes/duplicate persistent aliases, all eligibility masks, signed overflow/clamping, zero/edge divisors and periods. Complete8*0x4c4 member images compared by FNV; read-only predicate separately checked.')
(ROOT/'reports/walking-poison-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8',newline='\n')
print('Exported512 predicate/mutation profiles,1024 original invocations; zero NULL accesses.')
