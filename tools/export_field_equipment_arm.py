"""Run immutable ARM64 field equipment leaves, with explicit refresh-service inputs."""
from pathlib import Path
import sys, hashlib, json, random, struct
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('MenuClass8MakeSort','MenuClass7IsEquip','MenuClass11IsPartEquip','MenuClass10IsBothHand','GameClass9QuickSort','GameClass17AddQuickSortStack','MenuClass7UnEquip','GameClass7AddItem','MenuClass20CalcAfterEquipStatus','GameClass11CalcViewAtc','MATH_'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,jobs=h.alloc(0x50000),h.alloc(0x98)
member,menu=game+0x1a180,game+0x34460
h.set_applet(game)
h.retval[find('GetJobDataEi')]=lambda a:jobs
rng=random.Random(20261025)
rows=['SERAPH_FIELD_EQUIPMENT_ARM_V1'];counts={};executions=0
def fnv(raw):
 n=14695981039346656037
 for c in raw:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def emit(tag,v):rows.append(tag+' '+' '.join(map(str,v)));counts[tag]=counts.get(tag,0)+1
def run(token,*args):
 global executions
 h.null_hits.clear();v=h.call(find(token),*args);executions+=1
 assert not h.null_hits,(token,h.null_hits)
 return v
def profile(i):
 # Shared test input, not expected output: bag, part, class, flags, locks, types, five slots;
 # sixteen records (type, flags, job mask, four signed sort stats), then 16 counts and32 slots.
 p=[i%3,i%5,rng.choice([0,1,2,31]),rng.choice([0,2,4,6]),rng.choice([0,0,0,31]),0xffffffff]
 p.extend(rng.randrange(17) for _ in range(5))
 for k in range(16):p.extend([rng.choice([1,2,8,15,16,17,19,20,22,23,24,25]),rng.randrange(8),rng.choice([0,0,0,2,4,0x80000000]),*[rng.choice([-32768,-1,0,1,10,100,32767]) for _ in range(4)]])
 p.extend(rng.choice([0,0,1,98,99]) for _ in range(16))
 p.extend(rng.randrange(17) for _ in range(32))
 return p
def base(p):
 bag,part,cls,flags,locks,types,*tail=p
 h.write(game,bytes(0x50000));h.write(jobs,bytes(0x98))
 h.w8(jobs+0x1c,cls);h.w8(member+0x12c,flags);h.w32(member+0x58,locks);h.w32(member+0x128,types)
 h.w32(game+0x21730,bag);h.w64(game+0x25338,game+0x21734+bag*0xa00);h.w64(game+0x25340,game+0x23534+bag*0xa00)
 for k in range(5):h.w16(member+0x4e+2*k,tail[k])
 off=5
 for k in range(1,17):
  t,f,j,*stats=tail[off:off+7];off+=7;it=game+0x25380+k*0x60
  h.w8(it+0x10,t);h.w16(it+0x26,f);h.w32(it+0x5c,j)
  for n,v in enumerate(stats):h.w16(it+0x38+2*n,v)
 for k in range(16):h.w32(game+0x21734+bag*0xa00+4*(k+1),tail[off+k])
 off+=16
 for k in range(32):h.w32(game+0x23534+bag*0xa00+4*k,tail[off+k])
def check_seams(allowed):assert all(any(t in n for t in allowed) for n,_ in h.calls),h.calls
for i in range(512):
 p=profile(i);base(p);remove=i%2;flags=i%8
 run('MenuClass8MakeSortEiibi',menu,p[1],0,remove,flags)
 check_seams(('GetJobDataEi',))
 n=h.r32(game+0x17654)
 emit('L',[i,*p,remove,flags,n,*[h.r32(game+0x1766c+4*k,signed=True) for k in range(n)],*[struct.unpack('<q',h.read(game+0x185c0+8*k,8))[0] for k in range(n)]])
for i in range(512):
 p=profile(i);p[1]=i%7-1;base(p)
 ret=run('MenuClass7UnEquipEii',menu,p[1],0)&1
 check_seams(('_sprintf',))
 emit('U',[i,*p,ret,fnv(h.read(member,0x4c4)),fnv(h.read(game+0x21734,0x3c00))])
refreshes=[];responses=[]
def refresh(a):
 ptr=a[1];refreshes.append([h.r16(ptr+0x4e+2*k,signed=True) for k in range(5)])
 stats=responses[len(refreshes)-1]
 for k,v in enumerate(stats):h.w32(ptr+0x1f0+4*k,v)
 for cur,mx in ((0x118,0x1f0),(0x11c,0x1f4)):
  if h.r32(ptr+cur,signed=True)>h.r32(ptr+mx,signed=True):h.w32(ptr+cur,h.r32(ptr+mx))
 return 0
h.retval[find('SetMemberEquipStatusER13MEMBER_STATUS')]=refresh
for i in range(512):
 p=profile(i);base(p);candidate=i%17;level=rng.choice([-128,-127,-4,-1,0,98,127]);hp,mp=rng.randrange(500),rng.randrange(100)
 h.w8(member+0x114,level);h.w32(member+0x118,hp);h.w32(member+0x11c,mp)
 responses=[[rng.randrange(1,300),rng.randrange(1,80),rng.choice([-2147483648,-1,0,99,100,101,255,2147483647]),*[rng.getrandbits(32) for _ in range(10)]] for _ in range(2)]
 refreshes=[];run('MenuClass20CalcAfterEquipStatusEiii',menu,0,p[1],candidate)
 check_seams(('SetMemberEquipStatusER13MEMBER_STATUS',));assert len(refreshes)==2
 emit('P',[i,*p,candidate,level,hp,mp,*responses[0],*responses[1],*[h.r32(menu+0x33c+4*k,signed=True) for k in range(13)],fnv(h.read(member,0x4c4)),fnv(h.read(game+0x21734,0x3c00)),*[v for call in refreshes for v in call]])
out=ROOT/'tests/fixtures/field_equipment_arm.txt';out.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest={'profiles':counts,'original_invocations':executions,'null_hits':0,'binary_sha256':sha(binary),'source_sha256':sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),'harness_sha256':sha(helper),'exporter_sha256':sha(Path(__file__)),'fixture_sha256':sha(out),'sort_flags':list(struct.unpack('<15I',h.read(0x319f28,60))),'seams':['GetJobData resolves the explicitly allocated job record; original native equipment predicates and quicksort execute','CalcAfterEquipStatus uses two prescribed SetMemberEquipStatus response images; ordered temporary/restored slots and persistent HP/MP clamping are checked, not native full-refresh equivalence','No widget, bitmap scratch tail, font or GPU equivalence claimed']}
(ROOT/'reports/field-equipment-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
