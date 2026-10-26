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
rows=['SERAPH_MAGIC_FACTORS_ARM_V1'];counts={};calls=[];executions=0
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

for typ in (1,2,8,10):
    field,timer,target=(0x138,0x1b4,24 if typ==1 else 8) if typ<3 else (0x144,0x1bc,24) if typ==8 else (0x14c,0x1c0,24)
    for i in range(48):
        k=0 if i%2==0 else 6;unit=[0,1,37,-1,0x7fffffff,-0x80000000,32768,100][i%8];duration=[0,1,6,15,-1,0x7fffffff][i//8]
        begin('S',k,typ,duration);bw(0x7de0,unit);aw(k,0x98,(1<<typ) if i%7==0 else 0)
        aw(k,field,[8,16,24,32,40,-1,0x7fffffff,-0x80000000][(i//3)%8]);aw(k,timer,[-1,0,1,5,99,0x7fffffff,-0x80000000][i%7]);aw(k,0x1a4,0x12345678)
        finish('S',k,typ,duration)
for typ in (1,8,10):
    field,timer,neutral={1:(0x138,0x1b4,16),8:(0x144,0x1bc,32),10:(0x14c,0x1c0,32)}[typ]
    for i in range(64):
        k=0 if i%2==0 else 7;begin('T',k,typ);aw(k,field,[neutral,8,24,40][i%4]);aw(k,timer,[0,1,2,15,-1,-2,0x7fffffff,-0x80000000][i//8]);aw(k,0xbc,0x5a5a5a5a)
        finish('T',k,typ)
for i in range(128):
    begin('I',0,0);bw(0x7de0,[20,37,100,1][i%4]);bw(0x7e8c,30)
    for off in (0x15c,0x14c,0x150):bw(off,[0,17,32,100,-1][(i+off)%5])
    for k in (0,1,5,6):
        aw(k,0,0 if k==6 and i%3==0 else 1,1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x2c,128);aw(k,0x30,80);aw(k,0x40,12);aw(k,0x68,20)
        aw(k,0x138,[8,16,24][(i+k)%3]);aw(k,0x140,32);aw(k,0x144,[24,32][(i+k)%2]);aw(k,0x14c,[32,24][(i+k)%2])
        for off in (0x1b4,0x1bc,0x1c0):aw(k,off,[0,1,2,17,-1,0x7fffffff,-0x80000000][(i+k+off)%7])
        aw(k,0x9c,[0,2,4,0x100,0x400,0x506,0x507][(i+2*k)%7]);aw(k,0x98,[0,0x506,2,0x100][(i+k)%4])
        if k==5 and i%11==0:aw(k,0xb4,0x80)
        if k==1 and i%13==0:aw(k,0xb8,0x400)
    if i%4==0:
        aw(0,0xb4,1 if i%8 else 2);aw(0,0x1d8,[0,8,16,100][i//4%4]);bw(0x7f08,1);pointer(0x7f10,0)
    finish('I',0,0)

fixture=ROOT/'tests/fixtures/magic_factors_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(original_top_level_invocations=executions,profiles=counts,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Haste/Slow/Protect/Shell numeric setters, shared factor timer expiry and whole CheckChrStatusInterval integration including auto reapplication and existing Float/Poison work. Full normalized BC images and ordered wait-animation requests.',seams=['SetChrWaitAnim is recorded without mutating presentation owners; actual status palettes are separately owned.','Complete battle images normalize only target-buffer actor pointers to slot+1. No numeric goldens derive from PC.','Other timed, periodic, ailment, attack-factor and command/death dependencies remain production guards.'])
(ROOT/'reports/magic-factors-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(manifest,indent=2))
