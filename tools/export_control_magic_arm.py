"""Original ARM Regen queue and White/Black spell action phases.

Every expected result/image is produced by the original shared object. Inputs
are sparse writes into otherwise zeroed owners, never PC-derived goldens.
"""
from pathlib import Path
import hashlib,json,random,struct,sys

ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c')=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness,ARG_REGS

native=('MATH_','GameClass4RandEi','GetCharacterParam','CalcElementPoint','CalcRacePoint',
        'CalcRevisionDmg','IsAtkRangeBack','CheckEquipFlag','SetUseWeaponParam',
        'CalcPhysicAttackDmg','CalcMagicDmgER','CalcMagicHpDamage','CalcMagicStatusER','SetMagicDamage',
        'SetTargetMagicDamage','SetMagicTarget','SetMagicHit','IsMagicHit',
        'SetAtkTargetBuf','SetRandomTarget','SetTargetER','SetPlayAction',
        'ResetActionER','ResetChrActionER','IsMagicUseER','GetMagicUseLostValue',
        'CalcMagicUseLostValue','PlayMagicStartEffect','PlayTargetMagicEffect','CheckRefrecER',
        'BattleClass10EffectPlayEiiP6BTLACT','CreateTargetIDList','GameClass9QuickSort')
h=ArmHarness(str(binary),native=native,null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,mgc,obj,ef=[h.alloc(n) for n in (0x50000,0x8bc8,0x58,13*0x300,0x100)]
member=game+0x1a180
h.set_applet(game)
actor=lambda slot:battle+0x1a8+0x840*slot
slot=lambda ptr:(ptr-actor(0))//0x840
object_slot=lambda ptr:(ptr-obj)//0x300 if ptr else -1
h.retval[find('GetMgcDataEi')]=lambda args:mgc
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

rows=['SERAPH_CONTROL_MAGIC_ARM_V1'];counts={};executions=0
def write(kind,off,width,value):
    rows.append(f'{kind} {off} {width} {value}')
    base={'B':battle,'M':member,'G':mgc}[kind]
    getattr(h,'w'+str(width*8))(base+off,value)
def bw(off,value,width=4):write('B',off,width,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def mw(off,value,width=4):write('M',off,width,value)
def gw(off,value,width=4):write('G',off,width,value)
def pointer(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def begin(kind,k,t):
    global pending_effect
    pending_effect=-1
    events.clear();h.calls.clear();h.null_hits.clear()
    for base,size in ((game,0x50000),(battle,0x8bc8),(mgc,0x58),(obj,13*0x300),(ef,0x100)):h.write(base,bytes(size))
    h.w32(h.syms['g_ActivePartyCount'],5)
    rows.append(f'C {kind} {k} {t}');counts[kind]=counts.get(kind,0)+1
def finish(kind,k,t,raw,timed=None):
    global executions
    rows.append(('R '+' '.join(map(str,raw))).rstrip());used=h.rand_sequence(raw)
    token={'Q':'CalcMagicStatusER','A':'ChrActionMagicER','U':'ChrActionMagicUseER','E':'ChrActionPlayMagicEffectER'}[kind]
    if kind=='Q':
        index,duration,count=timed;rows.append(f'T {index} {duration} {count}');args=(battle,actor(t),index,duration&0xffffffff,count)
    else:args=(battle,actor(k))
    result=h.s32(h.call(find(token),*args));executions+=1
    assert not h.null_hits,(kind,counts,h.null_hits,h.calls,events,hex(ef))
    allowed=('GetMgcData','GetRand','SetChrWaitAnim','SetStatusPal','StartFlushPalette','SetAnimeID','EffectPlay','CalcActivateParam','memcpy','memmove','GetSystemMessage','strcpy')
    assert all(any(token in n for token in allowed) for n,_ in h.calls),(kind,h.calls)
    if pending_effect>=0:events[pending_effect][-2:]=[h.r32(ef+0x2c),h.r32(ef+0x34)]
    rows.append('E '+' '.join(map(str,[result if kind=='Q' else 0,len(used),fnv(normalized()),len(events),*[v for ev in events for v in [len(ev),*ev]]])))

def base(k,t,side):
    aw(k,0,1,1);aw(k,4,k);aw(k,0x14,side);aw(t,0,1,1);aw(t,4,t);aw(t,0x14,1-side)
    rows.append(f'MP {k}');h.w64(actor(k)+8,member)
    for a in (k,t):
        rows.append(f'O {a}');h.w64(actor(a)+0x648,obj+a*0x300)
        for off,value in ((0x28,30),(0x2c,1000),(0x30,700),(0xa8,100),(0x140,32),(0x144,32),(0x148,100),(0x14c,32),(0x150,100),(0x174,-1)):
            aw(a,off,value)
    aw(k,0x4c,20);aw(k,0x50,4);aw(k,0x46c,8);aw(k,0x468,1)
    for off,value in ((0x20c,20),(0x210,200),(0x184,0)):mw(off,value)
    gw(0x10,1,1);gw(0x1a,100,1);gw(0x1e,100,2);gw(0x22,0,2);gw(0x24,0,2);gw(0x28,2,2);gw(0x38,8);gw(0x32,15,2);gw(0x46,1,2)
    bw(0x7f08,1);pointer(0x7f10,t)

# The pure original queue writes no result flags and consumes no RNG for these
# control indices. Full images retain prior queued bits and unrelated timers.
for index in (3,5,17):
    for duration in (-2147483648,-7,-1,0,1,6,15,31,2147483647):
        for count in (0,1,2,3,13):
            for immune in (False,True):
                k,t=0,5;begin('Q',k,t);base(k,t,0)
                aw(t,0x98,1<<index if immune else 0);aw(t,0xe8,0x2000);aw(t,0xec+4*index,777);aw(t,0xbc,0x102)
                finish('Q',k,t,[],(index,duration,count))

for kind,action,steps in [('A',2,[0,1,2,100,101,400]),('U',11,[0,1,2,100,200,201]),('E',12,[0,1,100,101])]:
    for side in (0,1):
        for step in steps:
            for variant in range(16):
                k,t=(0,5) if side==0 else (5,0);begin(kind,k,t);base(k,t,side)
                index=(3,5,17)[variant%3];gw(0x38,1<<index);gw(0x32,(-7,0,6,32)[(variant//4)%4]&0xffff,2)
                gw(0x42,0x201|(0x100 if variant&8 else 0),2);gw(0x56,(4 if variant&1 else 0)|(1 if variant&2 else 0)|(8 if variant&4 else 0),2);gw(0x10,17 if variant>=12 else 2,1);gw(0x22,1 if variant&8 else 0,2);gw(0x24,1 if variant&8 else 0,2);gw(0x2a,30,2)
                gw(0x18,1,1);gw(0x19,(7,8,10,16)[variant%4],1);aw(k,0x38,100 if variant!=5 else 0)
                aw(k,0x508,action);aw(k,0x510,step);aw(k,0x504,1,1);aw(k,0x628,variant%2,1);aw(k,0x62c,1,1)
                aw(k,0x434,4 if side==0 else 0);pointer(0x1a8+k*0x840+0x448,t)
                if variant==4:aw(k,0xb4,8);gw(0x20,0x20,1)
                if variant==1:aw(t,0x98,1<<index)
                if variant==13:gw(0x1a,0,1)
                if variant==14:aw(t,0x98,0x104)
                if variant==6 and not(kind=='U' and step in (0,1)):aw(t,0xb4,0x80)
                if variant in (7,11,15):
                    other=t+1;aw(other,0,1,1);aw(other,4,other);aw(other,0x14,1-side)
                    for off,value in ((0x2c,1000),(0x30,700),(0x140,32),(0x144,32),(0x14c,32),(0x150,100)):aw(other,off,value)
                    rows.append(f'O {other}');h.w64(actor(other)+0x648,obj+other*0x300)
                    if kind=='U' and step in (0,1):aw(k,0x434,5 if side==0 else 1)
                bw(0x8134,1);bw(0x8130,7)
                for j in range(13):bw(0x8138+4*j,k if j==0 else -1)
                bw(0x81c0,0 if variant>=6 else -1);bw(0x7e9c,1);pointer(0x7ea0,t)
                if variant==3 and step not in (0,1):bw(0x7e9c,0);bw(0x7f08,0)
                if kind=='E':
                    aw(t,0xbc,0x101);gw(0x52,1+variant%6 if variant%3 else 0,1)
                    aw(k,0x83c,1 if variant&4 else 0,1);bw(0x7de8,4 if variant&8 else 0)
                    if variant in (7,11,15):bw(0x7e9c,2);pointer(0x7ea8,other);aw(other,0xbc,0x101)
                    gw(0x53,1+(variant*3)%27 if variant>=4 else 0,1)
                    gw(0x54,1+variant%2 if variant>=8 else 0,1);gw(0x55,5 if variant>=12 else 0,1)
                    bw(0x50,0x43);bw(0x5c,17);bw(0x60,81);bw(0x64,9);bw(0x68,4)
                finish(kind,k,t,[11,1234,9000,43])

fixture=ROOT/'tests/fixtures/control_magic_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest={'profiles':counts,'original_top_level_invocations':executions,'null_hits':0,
 'binary_sha256':sha(binary),'harness_sha256':sha(helper),'decompile_sha256':sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),
 'exporter_sha256':sha(Path(__file__)),'fixture_sha256':sha(fixture),
 'scope':'Sap/Stop/Doom timed spell queue and complete White/Black cast/use/effect battle images. Native timed indices3/5/17, immunity, signed duration division, single/all targets, costs/seals, source attribution and owned visuals.',
 'seams':['Original-layout synthetic spell returned by GetMgcData; expected outputs execute original ARM only.',
 'Prescribed GetRand words; original Rand, targets, target ordering, hit and timed queue logic execute and RNG consumption is checked.',
 'Animation, status palette, static flash and EffectPlay recorded with normalized object identities. Target objects have no textures; native target palette event work has separate frozen evidence.',
 'CalcActivateParam intercepted without mutation; no active field aura. Names are null; empty MP message uses a bounded string-copy seam.',
 'Complete battle images normalize actor/member/object pointers. This fixture queues timers but does not claim timer application, scheduler expiry, live gameplay or whole GPU/widget parity.']}
(ROOT/'reports/control-magic-arm.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
print(json.dumps(manifest,indent=2))
