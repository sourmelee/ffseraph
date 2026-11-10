"""Original ARM SetTargetNormalMagicAttack: BSC ATTACK sub-operations 1 (INT) and 2 (MND)."""
from pathlib import Path
import hashlib,json,sys

ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
try:import unicorn  # a platform build already on the path wins over the bundled Windows one
except ImportError:sys.path[:0]=[str(ROOT/'build/arm-oracle-deps')]
sys.path[:0]=[str(helper.parent)];sys.path.append(str(ROOT/'build/arm-oracle-deps'));
from arm_harness import ArmHarness

native=('MATH_','GameClass4RandEi','GetCharacterParam','CalcElementPoint','CalcRacePoint','CalcRevisionDmg',
        'SetTargetNormalMagicAttack','SetNormalMagicAttack','CalcNormalMagicAttackDmg','CheckEquipFlag')
h=ArmHarness(str(binary),native=native,null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,obj=[h.alloc(n) for n in (0x50000,0x8bc8,13*0x300)]
member=game+0x1a180
h.set_applet(game)
actor=lambda slot:battle+0x1a8+0x840*slot
slot=lambda ptr:(ptr-actor(0))//0x840
for name in ('memcpy','memmove'):
    h.retval[name]=lambda args:h.write(args[0],h.read(args[1],args[2])) or args[0]
h.retval['memset']=lambda args:h.write(args[0],bytes([args[1]&255])*args[2]) or args[0]

def fnv(raw):
    value=14695981039346656037
    for byte in raw:value=((value^byte)*1099511628211)&0xffffffffffffffff
    return value
def normalized():
    raw=bytearray(h.read(battle,0x8bc8))
    def replace(off,value):raw[off:off+8]=value.to_bytes(8,'little')
    for k in range(13):
        off=0x1a8+0x840*k
        if h.r64(battle+off+8):replace(off+8,1)
        if h.r64(battle+off+0x648):replace(off+0x648,k+1)
        for p in (0x448,0x450,0x458,0x460,0x4f0):
            value=h.r64(battle+off+p)
            if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:replace(off+p,slot(value)+1)
    for off in [*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8)]:
        value=h.r64(battle+off)
        if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:replace(off,slot(value)+1)
    return raw

rows=['SERAPH_SCRIPT_MAGIC_ARM_V1'];executions=0;seen={}
def write(kind,off,width,value):
    rows.append(f'{kind} {off} {width} {value}')
    getattr(h,'w'+str(width*8))({'B':battle,'M':member}[kind]+off,value)
def bw(off,value,width=4):write('B',off,width,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def mw(off,value,width=4):write('M',off,width,value)
def pointer(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def person(a,side):
    aw(a,0,1,1);aw(a,4,a);aw(a,0x14,side)
    rows.append(f'MP {a}');h.w64(actor(a)+8,member)
    rows.append(f'O {a}');h.w64(actor(a)+0x648,obj+a*0x300)
    for off,value in ((0x28,30),(0x2c,1000),(0x30,700),(0x34,200),(0x38,150),(0xa8,100),(0x140,32),(0x144,32),(0x148,100),(0x14c,32),(0x150,100),(0x174,-1),
                      (0x4c,20),(0x50,4),(0x54,25),(0x58,18),(0x5c,22),(0x60,12),(0x64,9),(0x68,15)):aw(a,off,value)
RNG=([11,1234,9000,43,8127,9999,4321,9],[9998,9999,9997,9990,9996,9995,9994,9993],[5000,77,2600,9100,640,3333,8800,12])
VARIANTS=26
for k,t,other in ((0,5,6),(5,0,1),(0,1,2)):
    for use_int in (1,0):
        for heal in (0,1):
            for variant in range(VARIANTS):
                base=[100,30,255,0,-50,1000][variant%6]
                events_before=len(rows)
                for area,size in ((game,0x50000),(battle,0x8bc8),(obj,13*0x300)):h.write(area,bytes(size))
                h.calls.clear();h.null_hits.clear();h.w32(h.syms['g_ActivePartyCount'],5)
                rows.append(f'C {variant} {k} {t} {use_int} {heal} {base}')
                person(k,0 if k<5 else 1);person(t,0 if t<5 else 1)
                aw(k,0x46c,8);aw(k,0x468,1);aw(k,0x418,5)
                for off,value in ((0x20c,20),(0x210,200),(0x184,0)):mw(off,value)
                bw(0x7f08,1);pointer(0x7f10,t);raw=RNG[variant%3]
                if variant==1:aw(k,0xac,1)
                elif variant==2:aw(k,0xac,0x40);aw(t,0xb4,0x2000)
                elif variant==3:aw(k,0xac,0x100)
                elif variant==4:aw(k,0xac,0x104);aw(t,0x84,0x80)
                elif variant==5:aw(k,0xb0,0x80);aw(t,0x84,0x80)
                elif variant==6:aw(k,0xb0,4);aw(t,0x84,4);aw(t,0x88,4)
                elif variant==7:aw(k,0xc0,0x2000);aw(t,0xa4,1)
                elif variant==8:aw(k,0xc0,0x4000);aw(t,0xb4,0x2000)
                elif variant==9:aw(k,0xc0,0x40)
                elif variant==10:aw(k,0xc0,0x2000040);aw(t,0x84,0x80)
                elif variant==11:aw(k,0xb8,0x4000)
                elif variant==12:aw(t,0xb4,0x20);aw(t,0x60,200)
                elif variant==13:aw(t,0x14c,24);aw(t,0x60,300)
                elif variant==14:aw(t,0x14c,120);aw(t,0x150,150)
                elif variant==15:aw(t,0x150,0)
                elif variant==16:aw(k,0x631,1,1)
                elif variant==17:aw(k,0x154,1,1);aw(k,0x158,-321)
                elif variant==18:aw(k,0x630,1,1);aw(k,0xac,0x100)
                elif variant==19:aw(t,0xb9,4,1)
                elif variant==20:
                    person(other,0 if other<5 else 1);bw(0x7f08,2);pointer(0x7f18,other)
                elif variant==21:aw(t,0xc8,-9990);aw(k,0xc8,9990);aw(k,0xac,0x100)
                elif variant==22:bw(0x7df0,0x200)
                elif variant==23:aw(t,0xbc,4);pointer(0x7f80,other);person(other,0 if other<5 else 1)
                elif variant==24:aw(k,0x4c,99);aw(k,0x58,99);aw(k,0x5c,99);aw(k,0x28,99)
                elif variant==25:aw(t,0xb8,0x100000);aw(t,0x58,250);aw(t,0x5c,250)
                rows.append(('R '+' '.join(map(str,raw))).rstrip());used=h.rand_sequence(raw)
                h.call(find('SetTargetNormalMagicAttackER'),battle,actor(k),use_int,heal,base&0xffffffff);executions+=1
                assert not h.null_hits,(rows[-30:],h.null_hits,h.calls)
                for n,_ in h.calls:seen[n]=seen.get(n,0)+1
                rows.append('E '+' '.join(map(str,[len(used),fnv(normalized())])))
fixture=ROOT/'tests/fixtures/script_magic_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=executions,null_hits=0,observed_stubs=seen,binary_sha256=sha(binary),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),
 scope='BattleClass::SetTargetNormalMagicAttack (BSC ATTACK sub-operations 1 and 2) on synthetic original-layout actors: both stats, heal flag, element and race masks, drain, miss conditions, fixed and lethal damage, one or two targets, reflected alternate: whole battle image and RNG draws.')
(ROOT/'reports/script-magic-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
