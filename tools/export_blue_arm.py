"""Original ARM offensive Blue Magic math, HP and complete spell action phases."""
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

rows=['SERAPH_BLUE_ARM_V1'];counts={};executions=0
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
    token={'D':'CalcMagicDmgER','H':'CalcMagicHpDamageER','M':'CalcMagicMpDamageER','T':'SetMagicDamageER','A':'ChrActionMagicER','U':'ChrActionMagicUseER','E':'ChrActionPlayMagicEffectER'}[kind]
    args=(battle,mgc,actor(k),actor(t)) if kind in ('H','M') else (battle,actor(k),actor(t)) if kind in ('D','T') else (battle,actor(k))
    result=h.s32(h.call(find(token),*args));executions+=1
    assert not h.null_hits,(kind,counts,h.null_hits,h.calls,events,hex(ef))
    allowed=('GetMgcData','GetItemData','GetCommandAbilityData','AddItem','GetRand','SetChrWaitAnim','SetStatusPal','StartFlushPalette','SetAnimeID','EffectPlay','CalcActivateParam','memcpy','memmove','GetSystemMessage','strcpy')
    assert all(any(token in n for token in allowed) for n,_ in h.calls),(kind,h.calls)
    if pending_effect>=0:events[pending_effect][-2:]=[h.r32(ef+0x2c),h.r32(ef+0x34)]
    rows.append('E '+' '.join(map(str,[result if kind=='D' else 0,len(used),fnv(normalized()),len(events),*[v for ev in events for v in [len(ev),*ev]]])))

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


RETAIL={155: '000000000000000000000000000000001000000000000000010864000c0064002a00010001000000010010000000000000000000000000000000000000000000000001008400840000000000000000000000050000000000', 156: '000000000000000000000000000000001000000000000000010a6400180064002a00010001000000010023000000000000000000000000000000000000000000000001008400820000000000000000000000060000000100', 160: '00000000000000000000000000000000100000000000000001106400180064002a0001000100000001002c000000000000000000000000000000000000000000000001008400870000000000000000000000060000000100', 163: '00000000000000000000000000000000100000000000000001166400180064000a0001000100000001002600000000000000000000000000000000000080000000000001880000008a008a000000000000000112010a0000', 170: '00000000000000000000000000000000100000000000000001206400280064000a0001000100000001003c000000000000000000000000000000000000080000000001008c00940000000000000000000000070000000100', 174: '00000000000000000000000000000000100000000000000001266400360064002a00010001000000010058000000000000000200000000000800000000020000000001008400930000000000000000000000050000000100', 187: '000000000000000000000000000000001000000000000000012a6400320064000a00010001000000010064000000000000000000000000000000000000200000000000008400a50000000000000000000000040000000000', 189: '000000000000000000000000000000001000000000000000013064002d0064002a000100010000000100a5000000000000000000000000000000000000000000000001008400a60000000000000000000000060000000100', 199: '00000000000000000000000000000000100000000000000001566400410064002a000100010000000100dc000000000000000000000000000000000000080000000000018a000000aa00aa00000000000000030000000002'}

def retail(ident):
 data=bytes.fromhex(RETAIL[ident])
 for off in range(0,0x58,2):gw(off,int.from_bytes(data[off:off+2],'little'),2)

for kind in ('D','H','T'):
 for ident in RETAIL:
  for side in (0,1):
   for variant in range(32):
    k,t=(0,5)if side==0 else(5,0)
    if variant==31:t=k
    begin(kind,k,t);base(k,t,side);retail(ident)
    for a in set((k,t)):
     aw(a,0x2c,1000);aw(a,0x30,[1,100,700,1000][variant%4]);aw(a,0xc8,[-12000,-3,0,17,12000][variant%5]);aw(a,0xbc,1);aw(a,0x14c,[24,32,101][variant//3%3]);aw(a,0x150,[50,100,200][variant//5%3])
    aw(k,0x50,[0,4,99,300][variant%4]);aw(k,0x54,[0,7,99,200][variant%4]);aw(k,0x58,[1,9,72,150][variant%4]);aw(t,0x60,[0,11,255,400][variant//2%4]);aw(t,0x84,0x80 if variant&4 else 0);aw(t,0xb8,0x100000 if variant&8 else 0);aw(k,0xc0,0x2000000 if variant&16 else 0);aw(k,0x630,int(bool(variant&16)),1);bw(0x7df0,0x10000 if variant&8 else 0)
    if variant&16:gw(0x28,2,2) # Explicit isolated spirit-formula variant; retail records use formula1.
    if variant&1:aw(t,0x98,0x8000);aw(t,0x9c,0x8000)
    if variant&2:
     other=6 if t!=6 and k!=6 else 7;aw(other,0,1,1);aw(other,4,other);aw(other,0x14,1-side);aw(other,0x30,700);bw(0x7f08,2);pointer(0x7f18,other)
    mw(0x198,-70 if variant&4 else 80);aw(t,0x98,(0x8000 if variant&1 else 0)|(8 if variant%5==0 else 0))
    finish(kind,k,t,[11,1234,9000,43,8127,9999,4321,9])

for ident in RETAIL:
 for kind,action,steps in [('A',2,[0,1,2,100,101,400,500]),('U',11,[0,1,2,100,200,201]),('E',12,[0,1,100,101])]:
  for side in (0,1):
   for step in steps:
    for variant in range(8):
     k,t=(0,5)if side==0 else(5,0);begin(kind,k,t);base(k,t,side);retail(ident)
     rows.append('L 70 2 46');h.w16(mirror+0x46,46)
     aw(k,0x38,0 if variant==3 else 120);aw(k,0x630,int(bool(variant&4)),1)
     aw(k,0x418,7);aw(k,0x470,0);aw(k,0x434,(5 if side==0 else 1)if variant==4 else(4 if side==0 else 0));pointer(0x1a8+k*0x840+0x448,t)
     aw(k,0x508,action);aw(k,0x510,step);aw(k,0x504,1,1);aw(k,0x628,variant%2,1);aw(k,0x62c,1 if variant%3 else 0,1)
     bw(0x6dfc,2);bw(0x8134,1);bw(0x8130,7)
     for j in range(13):bw(0x8138+4*j,k if j==0 else -1)
     bw(0x81c0,0 if variant>=6 else -1);bw(0x7e9c,1);pointer(0x7ea0,t)
     reflected=variant==1
     if reflected:aw(t,0xb8,0x20);pointer(0x7f80,k)
     if variant==2:gw(0x1e,0,2)
     if variant==5:aw(k,0xb4,8)
     if variant==6 and not(kind=='U' and step in(0,1)):aw(t,0xb4,0x80)
     if kind=='U' and step==2 and reflected:aw(t,0xbc,4)
     if variant==4:
      other=t+1;aw(other,0,1,1);aw(other,4,other);aw(other,0x14,1-side)
      for off,value in((0x2c,1000),(0x30,700),(0x140,32),(0x144,32),(0x14c,32),(0x150,100)):aw(other,off,value)
      rows.append(f'O {other}');h.w64(actor(other)+0x648,obj+other*0x300)
      if kind=='E':bw(0x7e9c,2);pointer(0x7ea8,other);aw(other,0xbc,0x101)
     if kind=='E':
      aw(t,0xbc,4 if reflected else 0x101);aw(k,0x83c,1 if variant==7 else 0,1);bw(0x7de8,4 if variant==7 else 0)
     finish(kind,k,t,[11,1234,9000,43,8127,9999,4321,9])
fixture=ROOT/'tests/fixtures/blue_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),retail_records=RETAIL,scope='Nine offensive Blue records and explicit formula2 scalar/HP/target-damage variants, including Stop/immunity; exact retail cast/use/effects with shared/per-target effects, reflection and screen/priority state. Whole normalized images, RNG and ordered external services.',seams=['Exact retail seed records with null name pointers; explicit formula2 variants in math cases, isolated original-layout actors and prescribed random words. All expectations execute the original ARM.','Texture-free objects, recorded external graphics services and empty bounded MP messages. Retail effect probes and input-only replays are separate evidence.','Self/undead/enemy/reflected/edge cases are isolated conformance, not live enemy gameplay or GPU pixel parity.'])
(ROOT/'reports/blue-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
