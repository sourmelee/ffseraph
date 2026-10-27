"""Original ARM Sleep/Paralysis AddStatus/ClsStatus/interval with full images and effect-release requests."""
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
rows=['SERAPH_INCAPACITATION_ARM_V1'];counts={};calls=[];executions=0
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


for kind in ('A','C'):
 for i in range(384):
    k=(0,6)[i%2];begin(kind,k,0);bw(0x7de0,[0,1,90,-1,2147483647,-2147483648][i%6]);bw(0x7e8c,[0,1,30,-1][i%4]);aw(k,0x68,[0,1,20,999,-1][i//2%5]);aw(k,4,k)
    aw(k,0x14,i%2);aw(k,0xb4,[0,0x800,0x1000,0x1800,0x180f,0x2000,0x80][i//3%7]);aw(k,0xb8,[0,0x200000,0x10000000,0x10200000,0x3140000,0x4000000][i//4%6]);aw(k,0xc0,0x100104)
    aw(k,0xe4,[0x800,0x1000,0x1800,0x180f,0x808,0x1003][i%6] if kind=='A' else 0);aw(k,0xdc,[0x800,0x1000,0x1800,0x5e00,0x5f7f][i%5] if kind=='C' else 0)
    for off in (0x638,0x500,0x1c4,0x22c,0x230,0x234,0x1fc,0x208,0x250):aw(k,off,123)
    for base,head in ((0x7ff0,0x7fe8),(0x8060,0x8058)):
        start=i%13;length=i%5;bw(head,start);bw(head+4,(start+length)%13)
        for j in range(length):
            other=[k,1,5,k][j];aw(other,4,other);pointer(base+8*((start+j)%13),other)
    finish(kind,k,0)
for i in range(256):
    begin('I',0,0);bw(0x7de0,[1,37,90,32768][i%4]);bw(0x7e8c,30)
    for k in (0,1,5,6):
        aw(k,0,0 if k==6 and i%3==0 else 1,1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x2c,1010);aw(k,0x30,500);aw(k,0x40,[0,12,999,-1,2147483647][(i+k)%5]);aw(k,0x48,[0,20,999,-1,2147483647][(i+k)%5]);aw(k,0x68,20)
        aw(k,0x138,[8,16,24][(i+k)%3]);aw(k,0x140,32);aw(k,0x144,32);aw(k,0x14c,32)
        aw(k,0xb4,[0x800,0x1000,0x1800,0x180f,0x80,0x1840][(i+k)%6]);aw(k,0xb8,[0,2,0x4000000][(i+k)%3]);aw(k,0x1b0,999);aw(k,0xc0,4 if i%5==0 else 0)
        aw(k,0xb9,4 if k==5 and i%13==0 else 0,1)
        for off in (0x1c4,0x230):aw(k,off,[0,1,8,16,24,25,100,-1,2147483647,-2147483648][(i+k+off)%10])
        for off in (0x22c,0x234):aw(k,off,[-25600,-1,0,31,79999,80000,80007,80008,2147483647,-2147483648][(i+k+off)%10])
        for off in (0x208,0x244):aw(k,off,[0,50,150,999,-1][(i+k)%5])
    for frame in range(8):finish('I',0,0)
fixture=ROOT/'tests/fixtures/incapacitation_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original Sleep/Paralysis AddStatus/ClsStatus and full scheduler intervals. Full normalized battle images, original RNG/service order, command/guard queues, signed timer arithmetic, recovery thresholds and skip/Stop rules.',seams=['SetChrWaitAnim and ClsWaitEffect are recorded; native guard and ready-ring mutation executes unchanged. Real persistent effect payloads remain guarded in the runtime.','Original RNG words prescribed per call. No live gameplay or whole GPU parity claim.'])
(ROOT/'reports/incapacitation-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
