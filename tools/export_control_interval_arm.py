"""Original ARM Stop/Sap/Doom setters and interval lifecycle.

Expected complete battle-image hashes come only from the pinned shared object.
The whole interval profiles retain inert/Float/Poison work while adding factors.
"""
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
h=ArmHarness(str(binary),native=('MATH_','SetMagicStatusER','CheckMagicStatusIntervalER','GetCharacterParam','CalcMyTimer','ClearCommandER','ClsChrGuardER','AddCommandQueueER','AddMenuQueueER'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle=h.alloc(0x50000),h.alloc(0x8bc8);h.set_applet(game)
actor=lambda k:battle+0x1a8+k*0x840
rows=['SERAPH_CONTROL_INTERVAL_ARM_V1'];counts={};calls=[];executions=0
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
    token={'S':'SetMagicStatusER','T':'CheckMagicStatusIntervalER','I':'CheckChrStatusIntervalEv'}[kind]
    args=(battle,actor(k),typ,duration) if kind=='S' else (battle,actor(k),typ) if kind=='T' else (battle,)
    result=h.call(find(token),*args)&0xff;executions+=1
    assert not h.null_hits,(kind,k,typ,h.null_hits)
    assert all(any(t in name for t in ('SetChrWaitAnimER','DeadBtlCharacterER','ClsWaitEffectER','memcpy','memmove','memset')) for name,_ in h.calls),(kind,h.calls)
    rows.append('E '+' '.join(map(str,[result,fnv(normalized()),len(calls),*calls])))

# Setters include native command-ring removal and guard cleanup for Stop.
for typ in (3,5,17):
 for i in range(96):
    k=(0,6)[i%2];duration=[0,1,2,32,100,-1,-2147483648][i%7];begin('S',k,typ,duration)
    bw(0x7de0,[0,1,90,-1,2147483647,-2147483648][i//7%6]);aw(k,4,k);aw(k,0x98,1<<typ if i%11==0 else 0)
    aw(k,0xb8,[0,0x43,0x10a00000,0x3140000,0x20000000][i%5]);aw(k,0xc0,0x100100);aw(k,0x1b0,[0,1,-1,500][i%4])
    for off in (0x1d0,0x1d4,0x1ec,0x1f0):aw(k,off,[0,1,-1,99,100][(i+off)%5])
    for base,head in ((0x7ff0,0x7fe8),(0x8060,0x8058)):
        start=i%13;length=i%5;bw(head,start);bw(head+4,(start+length)%13)
        for j in range(length):
            other=[k,1,5,k][j];aw(other,4,other);pointer(base+8*((start+j)%13),other)
    finish('S',k,typ,duration)
# Direct interval transitions: refresh, signed overflow, lethal/nonlethal and Stop-paused Doom.
for typ in (3,5,17):
 for i in range(192):
    k=(0,6)[i%2];begin('T',k,typ);bw(0x7de0,[0,1,90,-1,2147483647,-2147483648][i%6])
    aw(k,0x14,[0,1,2][i//2%3]);aw(k,0xb8,[0,1,2,0x40,0x43,0x20000041][i%6]);aw(k,0xbc,0x11)
    for off in (0x1b0,0x1d0,0x1ec):aw(k,off,[0,1,2,15,16,17,90,-1,2147483647,-2147483648][(i+off)%10])
    aw(k,0x1d4,[0,1,2,-1,2147483647,-2147483648][i//6%6]);aw(k,0x1f0,[0,1,2,-1,99][i//6%5]);aw(k,0x138,[8,16,24,-1][i//5%4])
    aw(k,0x2c,[0,1,63,64,1010,-1,-129,2147483647][i//3%8]);aw(k,0x30,[0,1,7,126,500,-1,2147483647,-2147483648][i//4%8]);aw(k,0x62f,i%3==0,1)
    finish('T',k,typ)
# Full interval: original ordering, repeated automatic statuses, factors/Regen/Poison,
# direct Sap/Doom death callbacks (record-only seam), and native skip rules.
for i in range(256):
    begin('I',0,0);bw(0x7de0,[1,37,90,32768][i%4]);bw(0x7e8c,30);bw(0x15c,32);bw(0x14c,32);bw(0x150,32)
    for k in (0,1,5,6):
        aw(k,0,0 if k==6 and i%3==0 else 1,1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x2c,1010);aw(k,0x30,[1,7,120,126,500,1010][(i+k)%6]);aw(k,0x34,111);aw(k,0x38,50);aw(k,0x40,12);aw(k,0x68,20);aw(k,0x62f,i%3==0,1)
        aw(k,0x138,[8,16,24][(i+k)%3]);aw(k,0x140,32);aw(k,0x144,[24,32][(i+k)%2]);aw(k,0x14c,[32,24][(i+k)%2])
        aw(k,0xb8,[0,1,2,0x40,0x43,0xc3,0x20000040][(i+k)%7])
        for off in (0x1b0,0x1b4,0x1bc,0x1c0,0x1c8,0x1cc,0x1d0,0x1d4,0x1ec,0x1f0):aw(k,off,[0,1,2,16,90,-1][(i+k+off)%6])
        aw(k,0x9c,[0,8,0x20,0x20000,0x20028,0x2053e][(i+k)%6]);aw(k,0x98,[0,8,0x20020][(i+k)%3])
        if k==5 and i%11==0:aw(k,0xb4,0x80)
        if k==1 and i%13==0:aw(k,0xb8,0x440)
    if i%4==0:aw(0,0xb4,1 if i%8 else 2);aw(0,0x1d8,[0,8,16,100][i//4%4]);bw(0x7f08,1);pointer(0x7f10,0)
    finish('I',0,0)
fixture=ROOT/'tests/fixtures/control_interval_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(original_top_level_invocations=executions,profiles=counts,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original Stop/Sap/Doom setters, direct timers and complete scheduler intervals. Full normalized battle images and ordered wait/death/effect-release requests.',seams=['DeadBtlCharacter is recorded without mutation: complete real death ownership is a separate existing contract and new adapter test.','SetChrWaitAnim and ClsWaitEffect are recorded; command rings and guard cleanup execute original code.','No live gameplay, script or GPU claim.'])
(ROOT/'reports/control-interval-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(manifest,indent=2))
