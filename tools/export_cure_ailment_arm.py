"""Original ARM ClsStatus for owned basic/incapacitation/Curse removals, complete images and ready rings."""
from pathlib import Path
import hashlib,json,struct,sys

ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
decompile=ROOT.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decompile)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('MATH_','SetMagicStatusER','CheckMagicStatusIntervalER','GetCharacterParam','CalcMyTimer','ClearCommandER','ClsChrGuardER','AddCommandQueueER','AddMenuQueueER','GameClass4RandEi'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle=h.alloc(0x50000),h.alloc(0x8bc8);h.set_applet(game)
actor=lambda k:battle+0x1a8+k*0x840
rows=['SERAPH_CURE_AILMENT_ARM_V1'];counts={};calls=[];executions=0
h.retval[find('SetChrWaitAnimER')]=lambda a:calls.append(4*((a[1]-actor(0))//0x840)+1) or 0
h.retval[find('DeadBtlCharacterER')]=lambda a:calls.append(4*((a[1]-actor(0))//0x840)+2) or 0
h.retval[find('ClsWaitEffectER')]=lambda a:calls.append(4*((a[1]-actor(0))//0x840)+3) or 0
for name in h.fstarts.values():
    if name in ('memcpy','memmove','memset'):
        h.retval[name]=lambda a,n=name:h.write(a[0],bytes(a[2]) if n=='memset' else h.read(a[1],a[2])) or a[0]
def bw(off,value,width=4):
    rows.append(f'B {off} {width} {int(value)}');getattr(h,'w'+str(width*8))(battle+off,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def pointer(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def begin(kind,k,typ,duration=0):
    h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.calls.clear();h.null_hits.clear();calls.clear()
    rows.append(f'C {kind} {k} {typ} {duration}');counts[kind]=counts.get(kind,0)+1
def normalized():
    data=bytearray(h.read(battle,0x8bc8))
    for off in [*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8),*range(0x7ff0,0x8058,8),*range(0x8060,0x80c8,8),*range(0x80c8,0x8130,8)]:
        ptr=int.from_bytes(data[off:off+8],'little')
        if actor(0)<=ptr<actor(13) and (ptr-actor(0))%0x840==0:data[off:off+8]=((ptr-actor(0))//0x840+1).to_bytes(8,'little')
    return data
def fnv(data):
    n=14695981039346656037
    for byte in data:n=((n^byte)*1099511628211)&0xffffffffffffffff
    return n
def finish(kind,k,typ,duration=0):
    global executions
    token={'A':'AddStatusER','C':'ClsStatusER','I':'CheckChrStatusIntervalEv'}[kind]
    args=(battle,) if kind=='I' else (battle,actor(k))
    calls.clear();h.calls.clear();h.null_hits.clear()
    raw=[0,1,31,9999,10000,2147483647,4294967295,1234,9876,4000,72,500,900,700,42,1,2,3,4,5,6,7,8,9,10,11];rows.append('R '+' '.join(map(str,raw)));used=h.rand_sequence(raw)
    result=h.call(find(token),*args)&0xff;executions+=1
    if kind=='C':result=0 # Original ClsStatus is void.
    assert not h.null_hits,(kind,k,typ,h.null_hits)
    assert all(any(t in name for t in ('SetChrWaitAnimER','DeadBtlCharacterER','ClsWaitEffectER','memcpy','memmove','memset','GetRand')) for name,_ in h.calls),(kind,h.calls)
    rows.append('E '+' '.join(map(str,[result,len(used),fnv(normalized()),len(calls),*calls])))


for i in range(512):
 k=(0,6)[i%2];begin('C',k,0);aw(k,0,1,1);aw(k,4,k);aw(k,0x14,i%2)
 aw(k,0xb4,[0,3,4,8,15,0x4000,0x400c,0x580f,0x1800,0x800,0x1000,0x2000,0x80,0x4080][i//2%14]);aw(k,0xdc,[0x4000,0xdf7f,0x5f7f,0x400f,0x5800,0x580f,3,4,8][i//3%9])
 aw(k,0xb8,[0,0x3140000,0x10000000,0x4000000][i//4%4]);aw(k,0xc0,0x100104)
 for off in(0x638,0x500,0x1c4,0x22c,0x230,0x234,0x1d8,0x1fc,0x208,0x250):aw(k,off,123)
 for base,head in((0x7ff0,0x7fe8),(0x8060,0x8058)):
  start=i%13;length=i%5;bw(head,start);bw(head+4,(start+length)%13)
  for j in range(length):
   other=[k,1,5,k][j];aw(other,4,other);pointer(base+8*((start+j)%13),other)
 finish('C',k,0)
fixture=ROOT/'tests/fixtures/cure_ailment_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original ClsStatus for basic ailments, Sleep/Paralysis and Curse removal. Full normalized battle images, original ordering and both ready-ring/command cleanup, signed cure masks and actual-bit intersection.',seams=['No additions, transformation/stone cures or unknown actual removed bits are enabled. Original ClsStatus is void.','No effect/GPU or whole battle claim; live and isolated adapters are separate evidence.'])
(ROOT/'reports/cure-ailment-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
