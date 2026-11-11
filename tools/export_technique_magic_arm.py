"""Original ARM cast / use / effect actions for the retail records of technique-category spells
(songs, dances, monk, knight and ninja arts, Soul Despair) that no earlier spell family covers."""
from pathlib import Path
import hashlib,json,random,struct,sys

ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
try:import unicorn  # a platform build already on the path wins over the bundled Windows one
except ImportError:sys.path[:0]=[str(ROOT/'build/arm-oracle-deps')]
sys.path[:0]=[str(helper.parent)];sys.path.append(str(ROOT/'build/arm-oracle-deps'));sys.path.append(str(ROOT.parent/'Python'))
from arm_harness import ArmHarness,ARG_REGS
from ffd.abilities.parser import parse_magic_android
from ffd.battle.actor import Magic
boot=ROOT.parent/'Android/proper_obb/boot_data.dat'
records=parse_magic_android(boot.read_bytes())
image=lambda i:bytes(Magic.from_body(bytes(records[i].get('body') or records[i]['_body'])).b)
SPELLS=[71,72,86,106,112,117,121,125,127,128,129,131,213,222,229,231,233,385]

native=('MATH_','GameClass4RandEi','GetCharacterParam','CalcElementPoint','CalcRacePoint',
        'CalcRevisionDmg','IsAtkRangeBack','CheckEquipFlag','SetUseWeaponParam',
        'CalcPhysicAttackDmg','CalcMagicDmgER','CalcMagicHpDamage','CalcMagicMpDamage','CalcMagicStatusER','SetMagicDamage','CalcBattleFieldParam','CalcAddStatus',
        'SetTargetMagicDamage','SetMagicTarget','SetMagicHit','IsMagicHit',
        'SetAtkTargetBuf','SetRandomTarget','SetTargetER','SetPlayAction',
        'ResetActionER','ResetChrActionER','IsMagicUseER','GetMagicUseLostValue',
        'CalcMagicUseLostValue','PlayMagicStartEffect','PlayTargetMagicEffect','CheckRefrecER',
        'BattleClass10EffectPlayEiiP6BTLACT','CreateTargetIDList','GameClass9QuickSort','SetTargetPalRotateEi')
h=ArmHarness(str(binary),native=native,null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,mgc,obj,ef,mirror,item=[h.alloc(n) for n in (0x50000,0x8bc8,0x58,13*0x300,0x100,0x58,0x48)]
member=game+0x1a180
h.set_applet(game)
actor=lambda slot:battle+0x1a8+0x840*slot
slot=lambda ptr:(ptr-actor(0))//0x840
object_slot=lambda ptr:(ptr-obj)//0x300 if ptr else -1
h.retval[find('GetMgcDataEi')]=lambda args:mirror if args[1]==21 else mgc
h.retval[find('GetItemDataEi')]=lambda args:item
for name in ('memcpy','memmove'):
    h.retval[name]=lambda args:h.write(args[0],h.read(args[1],args[2])) or args[0]
h.retval['memset']=lambda args:h.write(args[0],bytes([args[1]&255])*args[2]) or args[0]
empty_message=h.alloc(16);h.write(empty_message,bytes(16))
h.retval[find('GetSystemMessageEi')]=empty_message
h.retval['__strcpy_chk']=lambda args:h.write(args[0],b'\0') or args[0]
events=[]
pending_effect=-1
def event(tag,*values):events.append([tag,*values]);return 0
h.retval[find('StartFlushPaletteER')]=lambda args:event(1,slot(args[1]))
h.retval[find('SetStatusPalER')]=lambda args:event(2,slot(args[1]))
h.retval[find('SetChrWaitAnimER')]=lambda args:event(3,slot(args[1]))
h.retval[find('MtxAnmCtrl10SetAnimeID')]=lambda args:event(4,object_slot(args[0]-0x70),h.s32(args[1]))
def effect(args):
    global pending_effect
    if pending_effect>=0:events[pending_effect][-2:]=[h.r32(ef+0x2c),h.r32(ef+0x34)]
    values=[h.uc.reg_read(r) for r in ARG_REGS]
    events.append([5,values[1],values[2],object_slot(values[3]),object_slot(values[4]),
                   h.s32(values[5]),h.s32(values[6]),h.s32(values[7]),0,0])
    pending_effect=len(events)-1
    h.write(ef,bytes(0x100));return ef
h.retval[find('BattleClass10EffectPlayEiiP10MtxObjCtrl')]=effect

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

rows=['SERAPH_TECHNIQUE_MAGIC_ARM_V1'];counts={};executions=0;seen={}
def write(kind,off,width,value):
    rows.append(f'{kind} {off} {width} {value}')
    base={'B':battle,'M':member,'G':mgc}[kind]
    getattr(h,'w'+str(width*8))(base+off,value)
def bw(off,value,width=4):write('B',off,width,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def mw(off,value,width=4):write('M',off,width,value)
def pointer(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def begin(kind,k,t,spell,step,variant):
    global pending_effect
    pending_effect=-1
    events.clear();h.calls.clear();h.null_hits.clear()
    for base,size in ((game,0x50000),(battle,0x8bc8),(mgc,0x58),(obj,13*0x300),(ef,0x100),(mirror,0x58),(item,0x48)):h.write(base,bytes(size))
    h.w32(h.syms['g_ActivePartyCount'],5)
    rows.append(f'C {kind} {k} {t} {spell} {step} {variant}');counts[kind]=counts.get(kind,0)+1
def finish(kind,k,raw):
    global executions
    rows.append(('R '+' '.join(map(str,raw))).rstrip());used=h.rand_sequence(raw)
    token={'A':'ChrActionMagicER','U':'ChrActionMagicUseER','E':'ChrActionPlayMagicEffectER'}[kind]
    h.call(find(token),battle,actor(k));executions+=1
    assert not h.null_hits,(rows[-60:],h.null_hits,h.calls)
    for n,_ in h.calls:seen[n]=seen.get(n,0)+1
    if pending_effect>=0:events[pending_effect][-2:]=[h.r32(ef+0x2c),h.r32(ef+0x34)]
    rows.append('E '+' '.join(map(str,[len(used),fnv(normalized()),len(events),*[v for ev in events for v in [len(ev),*ev]]])))
def person(a,side):
    aw(a,0,1,1);aw(a,4,a);aw(a,0x14,side)
    rows.append(f'MP {a}');h.w64(actor(a)+8,member)
    rows.append(f'O {a}');h.w64(actor(a)+0x648,obj+a*0x300)
    for off,value in ((0x28,30),(0x2c,1000),(0x30,700),(0x34,200),(0x38,150),(0xa8,100),(0x140,32),(0x144,32),(0x148,100),(0x14c,32),(0x150,100),(0x174,-1),
                      (0x4c,20),(0x50,4),(0x54,25),(0x58,18),(0x5c,22),(0x60,12),(0x64,9),(0x68,15)):aw(a,off,value)

RNG=([11,1234,9000,43,8127,9999,4321,9],[9998,77,2600,9100,640,3333,8800,12])
for spell in SPELLS:
    data=image(spell);u16=lambda o:int.from_bytes(data[o:o+2],'little')
    ally=bool(data[0x44]&0x23) and not data[0x44]&0x8c   # target class: self / one ally / party
    for kind,action,steps in [('A',2,[0,1,2,100,101,400]),('U',11,[0,1,2,100,200,201]),('E',12,[0,1,100,101])]:
        for side in (0,1):
            for step in steps:
                for variant in range(4):
                    k=0 if side==0 else 5;t=(1 if side==0 else 6) if ally else (5 if side==0 else 0)
                    if data[0x44]&1 and variant<2:t=k           # self-targeting records also cast on the caster
                    other=t+1 if t+1!=k else t+2
                    begin(kind,k,t,spell,step,variant);person(k,side);
                    if t!=k:person(t,0 if t<5 else 1)
                    aw(k,0x46c,8);aw(k,0x468,1);aw(k,0x418,5)
                    for off,value in ((0x20c,20),(0x210,200),(0x184,0)):mw(off,value)
                    for off in range(0x10,88,2):
                        if u16(off):write('G',off,2,u16(off))
                    bw(0x7f08,1);pointer(0x7f10,t)
                    aw(k,0x38,100 if variant!=2 else 0)
                    aw(k,0x508,action);aw(k,0x510,step);aw(k,0x504,1,1);aw(k,0x628,variant%2,1);aw(k,0x62c,1,1)
                    mode=(1 if t<5 else 5) if variant==3 else (0 if t<5 else 4)
                    aw(k,0x434,mode);pointer(0x1a8+k*0x840+0x448,t)
                    if variant==1:aw(t,0x94,u16(0x40));aw(t,0x98,int.from_bytes(data[0x38:0x3c],'little'))
                    if variant==3:
                        person(other,0 if other<5 else 1)
                    bw(0x8134,1);bw(0x8130,7)
                    for j in range(13):bw(0x8138+4*j,k if j==0 else -1)
                    bw(0x81c0,-1);bw(0x7e9c,1);pointer(0x7ea0,t);bw(0x6dfc,2);bw(0x7de0,60)
                    if variant==2 and step not in(0,1):bw(0x7e9c,0);bw(0x7f08,0)
                    if kind=='E':
                        result=0x81 if data[0x3e]==1 else 0x41 if data[0x3e]==2 else 0x19 if u16(0x22)==1 else 0x29 if u16(0x22)==2 else 0x101
                        aw(t,0xbc,result if variant!=1 else 2);aw(k,0x83c,1 if variant&2 else 0,1);bw(0x7de8,4 if variant==2 else 0)
                        if variant==3:bw(0x7e9c,2);pointer(0x7ea8,other);aw(other,0xbc,result)
                        bw(0x50,0x43);bw(0x5c,17);bw(0x60,81);bw(0x64,9);bw(0x68,4)
                    finish(kind,k,RNG[variant%2])
fixture=ROOT/'tests/fixtures/technique_magic_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(spells=SPELLS,profiles=counts,original_top_level_invocations=executions,null_hits=0,observed_stubs=seen,binary_sha256=sha(binary),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),
 scope='ChrActionMagic, ChrActionMagicUse and ChrActionPlayMagicEffect on the retail records of 16 technique-category spells: every step, both sides, one or two targets, immune targets, empty MP, back attack. Whole normalized battle images, RNG draws and ordered external requests.')
(ROOT/'reports/technique-magic-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps({k:v for k,v in manifest.items() if k!='spells'},indent=2))
