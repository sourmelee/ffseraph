"""Original ARM Haste/Slow/Protect/Shell setters and interval lifecycle.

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
h=ArmHarness(str(binary),native=('MATH_','SetMagicStatusER','CheckMagicStatusIntervalER','GetCharacterParam','CalcMyTimer'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle=h.alloc(0x50000),h.alloc(0x8bc8);h.set_applet(game)
actor=lambda k:battle+0x1a8+k*0x840
rows=['SERAPH_REGEN_INTERVAL_ARM_V1'];counts={};calls=[];executions=0
h.retval[find('SetChrWaitAnimER')]=lambda args:calls.append((args[1]-actor(0))//0x840) or 0
def bw(off,value,width=4):
    rows.append(f'B {off} {width} {value}');getattr(h,'w'+str(width*8))(battle+off,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def pointer(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def begin(kind,k,typ,duration=0):
    h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.calls.clear();h.null_hits.clear();calls.clear()
    rows.append(f'C {kind} {k} {typ} {duration}');counts[kind]=counts.get(kind,0)+1
def normalized():
    data=bytearray(h.read(battle,0x8bc8))
    for off in [*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8)]:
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
    assert all('SetChrWaitAnimER' in name for name,_ in h.calls),(kind,h.calls)
    rows.append('E '+' '.join(map(str,[result,fnv(normalized()),len(calls),*calls])))

# Original index4 setter: fresh/repeated status, immunity, signed counters.
for i in range(96):
    k=(0,6)[i%2];begin('S',k,4,[0,1,2,32,-1,-2147483648][i%6]);bw(0x7de0,[0,1,90,-1,2147483647,-2147483648][i//6%6])
    aw(k,0x98,0x10 if i%7==0 else 0);aw(k,0xb8,0x20000000|(0x80 if i%3 else 0));aw(k,0x1c8,[0,1,90,-7][i%4]);aw(k,0x1cc,99)
    finish('S',k,4,[0,1,2,32,-1,-2147483648][i%6])
# Complete pending-heal image, including resolved/reflected target identities.
for i in range(144):
    k=(0,6)[i%2];begin('T',k,4);bw(0x7de0,[0,1,90,-1][i%4]);aw(k,0xb8,0x20000000|(0x80 if i%9 else 0))
    aw(k,0x1c8,[0,1,2,3,90,-1,2147483647,-2147483648][i%8]);aw(k,0x1cc,[0,1,2,32,-1,2147483647][i//8%6]);aw(k,0x2c,[0,1,63,64,1010,-1,-65,2147483647][i//3%8]);aw(k,0xc8,-222);aw(k,0xbc,0x20)
    bw(0x7f08,2);pointer(0x7f10,k);pointer(0x7f18,5);pointer(0x7f80,1);pointer(0x7f88,2);aw(5,0xbc,4 if i%3 else 0);bw(0x6e7c,i%2,1)
    finish('T',k,4)
# Full interval, periodic HP/MP, automatic Regen, factors, poison and skip rules.
for i in range(256):
    begin('I',0,0);bw(0x7de0,[1,37,90,32768][i%4]);bw(0x7e8c,30);bw(0x15c,[0,17,32,-1][i%4])
    for off in (0x14c,0x150):bw(off,[0,1,16,17,32,-1][(i+off)%6])
    for side in range(2):
        bw(0x120+24*side,[0,1,30,-1,-127,255][(i+side)%6]);bw(0x124+24*side,[0,1,50,-1,-255,2147483647][(i+2*side)%6])
    for k in (0,1,5,6):
        aw(k,0,0 if k==6 and i%3==0 else 1,1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x2c,1010);aw(k,0x30,[500,120,126,130,1009,1010][(i+k)%6]);aw(k,0x34,111);aw(k,0x38,[0,10,110,111][(i+k)%4]);aw(k,0x40,12);aw(k,0x68,20);aw(k,0x62f,1,1)
        aw(k,0x138,[8,16,24][(i+k)%3]);aw(k,0x140,32);aw(k,0x144,[24,32][(i+k)%2]);aw(k,0x14c,[32,24][(i+k)%2])
        aw(k,0xb8,(0x80 if (i+k)%3 else 0)|(0x20000000 if i%2 else 0));aw(k,0x1c8,[0,1,2,90,-1][(i+k)%5]);aw(k,0x1cc,[0,1,2,32,-1][(i+k)%5])
        for off in (0x1b4,0x1bc,0x1c0):aw(k,off,[0,1,2,17,-1][(i+k+off)%5])
        aw(k,0x9c,[0,0x10,0x12,0x104,0x410,0x516,0x517][(i+k)%7]);aw(k,0x98,[0,0x10,0x516,0x100][(i+k)%4])
        if k==5 and i%11==0:aw(k,0xb4,0x80)
        if k==1 and i%13==0:aw(k,0xb8,0x480)
    if i%4==0:aw(0,0xb4,1 if i%8 else 2);aw(0,0x1d8,[0,8,16,100][i//4%4]);bw(0x7f08,1);pointer(0x7f10,0)
    finish('I',0,0)
fixture=ROOT/'tests/fixtures/regen_interval_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(original_top_level_invocations=executions,profiles=counts,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original Regen setters and pending-heal timers, complete interval integration with factors/Float/Poison and signed periodic HP/MP arithmetic, full normalized battle images and ordered animation requests.',seams=['SetChrWaitAnim is recorded; presentation has a separate original fixture.','Direct HP depletion requiring DeadBtlCharacter remains a production boundary. Lethal periodic numeric profiles explicitly set native62f to suppress the death hook.','No numeric goldens derive from PC. Normalized actor pointers preserve slot identity.'])
(ROOT/'reports/regen-interval-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(manifest,indent=2))
