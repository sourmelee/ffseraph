"""Original ARM Blink/Reflect/Dispel spell cast/use/effect phases."""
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
        'CalcPhysicAttackDmg','CalcMagicDmgER','CalcMagicHpDamage','CalcMagicMpDamage','CalcMagicStatusER','SetMagicDamage',
        'SetTargetMagicDamage','SetMagicTarget','SetMagicHit','IsMagicHit',
        'SetAtkTargetBuf','SetRandomTarget','SetTargetER','SetPlayAction',
        'ResetActionER','ResetChrActionER','IsMagicUseER','GetMagicUseLostValue',
        'CalcMagicUseLostValue','PlayMagicStartEffect','PlayTargetMagicEffect','CheckRefrecER','CheckEquipFlag',
        'BattleClass10EffectPlayEiiP6BTLACT','CreateTargetIDList','GameClass9QuickSort','SetTargetPalRotateEi')
h=ArmHarness(str(binary),native=native,null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,mgc,obj,ef=[h.alloc(n) for n in (0x50000,0x8bc8,0x58,13*0x300,0x100)]
member=game+0x1a180
mirror=h.alloc(0x58)
item,cmd,bag=[h.alloc(n)for n in(0x48,0x30,640*4)]
h.set_applet(game)
actor=lambda slot:battle+0x1a8+0x840*slot
slot=lambda ptr:(ptr-actor(0))//0x840
object_slot=lambda ptr:(ptr-obj)//0x300 if ptr else -1
h.retval[find('GetMgcDataEi')]=lambda args:mirror if args[1]==21 else mgc
h.retval[find('GetItemDataEi')]=lambda args:item
h.retval[find('GetCommandAbilityDataEi')]=lambda args:cmd
h.retval[find('AddItemEii')]=lambda args:event(6,h.s32(args[1]),h.s32(args[2]))
for name in ('memcpy','memmove'):
    h.retval[name]=lambda args:h.write(args[0],h.read(args[1],args[2])) or args[0]
h.retval['memset']=lambda args:h.write(args[0],bytes([args[1]&255])*args[2]) or args[0]
empty_message=h.alloc(16);h.write(empty_message,bytes(16))
h.retval[find('GetSystemMessageEi')]=empty_message
h.retval['__strcpy_chk']=lambda args:h.write(args[0],b'\0') or args[0]
events=[]
h.retval[find('CalcActivateParamEb')]=lambda a:event(7,a[1])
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

rows=['SERAPH_UTILITY_MAGIC_ARM_V1'];counts={};executions=0
def write(kind,off,width,value):
    rows.append(f'{kind} {off} {width} {value}')
    base={'B':battle,'M':member,'G':mgc,'J':item,'D':cmd}[kind]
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
    for base,size in ((game,0x50000),(battle,0x8bc8),(mgc,0x58),(mirror,0x58),(obj,13*0x300),(ef,0x100),(item,0x48),(cmd,0x30),(bag,640*4)):h.write(base,bytes(size))
    h.w32(h.syms['g_ActivePartyCount'],5);h.w64(game+0x25338,bag);h.w64(item,empty_message)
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
    allowed=('GetMgcData','GetItemData','GetCommandAbilityData','AddItem','GetRand','SetChrWaitAnim','SetStatusPal','StartFlushPalette','SetAnimeID','EffectPlay','CalcActivateParam','memcpy','memmove','GetSystemMessage','strcpy')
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
    gw(0x10,1,1);gw(0x1a,100,1);gw(0x1e,100,2);gw(0x22,0,2);gw(0x24,0,2);gw(0x28,2,2);gw(0x38,0);gw(0x32,15,2);gw(0x46,1,2)
    bw(0x7f08,1);pointer(0x7f10,t)

for context in (0,1,2):
 for kind,action,steps in [('A',2,[0,1,2,100,101,400,500]),('U',11,[0,1,2,100,200,201]),('E',12,[0,1,100,101])]:
  for side in (0,1):
   for step in steps:
    for variant in range(32):
     k,t=(0,5)if side==0 else(5,0);begin(kind,k,t);base(k,t,side)
     rows.append('L 70 2 46');h.w16(mirror+0x46,46)
     mask=0
     gw(0x10,1+variant%2,1);gw(0x28,2,2);gw(0x22,0,2);gw(0x24,0,2);gw(0x34,4 if context==2 else 0,2);gw(0x3e,2 if context==2 else 0,1);gw(0x40,0x200 if context==2 else 0,2);gw(0x38,0 if context==2 else 1<<(12+context));gw(0x32,15,2);gw(0x42,([0x200,0x201,0x300,0x204] if context==2 else [4,5,0x105,0x201])[variant%4],2);gw(0x46,27,2)
     aw(k,0x468,1);aw(k,0x418,6);aw(k,0x470,0);aw(k,0x46c,8)
     write('J',0x1c,2,8);write('J',0x20,2,4 if variant%4==0 else 20);write('J',0x26,2,64)
     stock=[0,1,99][variant%3];rows.append(f'N {stock}');h.w32(bag+420*4,stock)
     bw(0x6dfc,0 if variant==12 else 2);bw(0x7dec,0x400 if variant==13 else 0);write('D',0x18,2,8 if variant==14 else 0)
     aw(k,0xb4,8 if variant==14 else 0);mw(0x4e,420 if variant==15 else 0,2);mw(0x50,420 if variant==18 else 0,2)
     aw(k,0x508,action);aw(k,0x510,step);aw(k,0x504,1,1);aw(k,0x628,variant%2,1);aw(k,0x62c,1 if variant%3 else 0,1)
     aw(k,0x434,4 if side==0 else 0);pointer(0x1a8+k*0x840+0x448,t)
     status=[0,0x10,0x20,0x30,0x40,0x140,0x100,0x80][variant%8]
     if side and kind=='U' and step in(0,1)and(status&0x80 or(status&0x40 and(context or not(mask&0x40)))):status=0 # Empty player random fallback stays guarded.
     aw(t,0xb4,status);aw(t,0x30,500);aw(t,0xd8,0x100);aw(t,0xdc,0x400)
     bw(0x8134,1);bw(0x8130,7)
     for j in range(13):bw(0x8138+4*j,k if j==0 else -1)
     bw(0x81c0,0 if variant>=24 else -1);bw(0x7e9c,1);pointer(0x7ea0,t)
     reflected=variant%4==1
     if reflected:aw(t,0xb8,0x20);pointer(0x7f80,k)
     if kind=='U' and step==2 and reflected:aw(t,0xbc,4)
     if kind=='E':aw(t,0xbc,4 if reflected else 0x101);gw(0x52,6,1)
     gw(0x56,[0,8,1,0][variant%4],2)
     finish(kind,k,t,[11,1234,9000,43])
fixture=ROOT/'tests/fixtures/utility_magic_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Blink/Reflect/Dispel full spell cast/use/effect images, RNG and ordered effect requests; target eligibility, costs and action return. Status application is compared separately.',seams=['Original-layout synthetic magic/item/command records; original ARM produces every expectation.','AddItem requests recorded; inventory mutation is the existing independently verified owner and real runtime adapters.','Post-effect removal is a separate native fixture; unowned actual cure bits retain runtime guards. Effects recorded on zero-texture objects; no GPU parity claim.'])
(ROOT/'reports/utility-magic-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
