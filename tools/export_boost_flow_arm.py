"""Original ARM scripted physical/Thundara attacks, impact overrides, power and party child-action requests."""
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

native=('SetCommandER','CalcMyTimer','AddCommandQueueER','SetTargetNormalPhysicAttack','SetNormalPhysicAttack','IsPhysicAttackHit','BSC_SetTarget','BSC_TargetSave','BSC_TargetLoad','GetBuffToWord','GetBuffToLong','BSC_SetAttackStatus','SetActionMagicAttack','BSC_GetOtherValue','BSC_GetValue','BSC_GetParamValue','BSC_SetParamValue','BSC_SetValue','MATH_','GameClass4RandEi','GetCharacterParam','CalcElementPoint','CalcRacePoint',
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
h.retval[find('SetChrStatusNoDispER')]=lambda a:event(9,slot(a[1]))
h.retval[find('CheckEnemyPositionEv')]=lambda a:event(10)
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
        for p in (0x448,0x450,0x458,0x460,0x4a0,0x4a8,0x4b0,0x4b8,0x4f0,0x618):
            value=h.r64(battle+off+p)
            if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:replace(off+p,slot(value)+1)
    for off in [*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8)]:
        value=h.r64(battle+off)
        if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:replace(off,slot(value)+1)
    for off in [*range(0x7ff0,0x8058,8),*range(0x8060,0x80c8,8)]:
        value=h.r64(battle+off)
        if actor(0)<=value<actor(13)and(value-actor(0))%0x840==0:replace(off,slot(value)+1)
    if h.r64(battle+0x81b8):replace(0x81b8,1)
    return raw

h.retval[find('ClsWaitEffectER')]=lambda a:event(11,slot(a[1]))
rows=['SERAPH_BOOST_FLOW_ARM_V1'];counts={};executions=0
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



code=h.alloc(512)
def packet(raw):
 blob=(1).to_bytes(4,'little')+(12).to_bytes(4,'little')+(12+len(raw)).to_bytes(4,'little')+raw
 rows.append('Z '+blob.hex());h.write(code,blob);h.w64(battle+0x81b8,code)
 bw(0x81c0,0);bw(0x81cc,0);bw(0x81d0,100);bw(0x81d4,7);bw(0x8130,7);bw(0x81d8,current_k);bw(0x81dc,current_k);bw(0x81e0,12)

def endcase(kind,k,t,arg=0):
 global executions
 rows.append('K '+str(arg));used=h.rand_sequence([11,1234,9000,43,8127,9999,4321,9]);result=0
 if kind=='T':result=h.s32(h.call(find('BSC_SetTargetEi'),battle,arg))
 elif kind in('S','L'):h.call(find('BSC_TargetSaveEi'if kind=='S'else'BSC_TargetLoadEi'),battle,arg)
 elif kind=='H':h.call(find('BSC_SetParamValueEii'),battle,5,arg)
 elif kind=='A':h.call(find('SetActionMagicAttackER'),battle,actor(k))
 elif kind=='Q':result=h.s32(h.call(find('BSC_SetActionEii'),battle,0,1))
 else:h.call(find('BattleScriptExecEv'),battle)
 executions+=1;assert not h.null_hits,(kind,h.null_hits,h.calls)
 allowed=('GetMgcData','GetRand','GetCommandAbilityData','GetItemData','SetChrWaitAnim','SetChrStatusNoDisp','CheckEnemyPosition','ClsWaitEffect','memcpy','memmove')
 assert all(any(x in n for x in allowed)for n,_ in h.calls),(kind,h.calls)
 rows.append('E '+' '.join(map(str,[result,len(used),fnv(normalized()),len(events),*[v for e in events for v in[len(e),*e]]])))


def retail(ident):
 boot=(ROOT.parent/'Android/proper_obb/boot_data.dat').read_bytes();assert hashlib.sha256(boot).hexdigest()=='000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d'
 p=struct.unpack_from('<I',boot,8)[0]+2
 for i in range(ident+1):
  for _ in range(2):n=boot[p];p+=n+1
  body=boot[p:p+54];p+=54
 out=bytearray(88)
 def put(off,val,width=1):out[off:off+width]=val.to_bytes(width,'little')
 be=lambda o:struct.unpack_from('>H',body,o)[0]
 put(0x10,body[0]);put(0x11,body[1]);put(0x14,int.from_bytes(body[2:6],'big'),4)
 for k in range(3):put(0x18+k,body[6+k])
 put(0x1c,be(9),2);put(0x1e,be(11),2);put(0x20,body[13]);put(0x44,body[14])
 for k in range(7):put(0x22+2*k,body[15+k])
 put(0x38,int.from_bytes(body[22:26],'big'),4);put(0x32,body[26]);put(0x34,body[27]);put(0x36,be(28),2)
 for k in range(3):put(0x3c+k,body[30+k])
 for off,src in[(0x40,33),(0x42,35),(0x46,37),(0x48,40),(0x4a,43),(0x56,52)]:put(off,be(src),2)
 for off,src in[(0x4e,39),(0x4f,42),(0x50,45),(0x4c,46),(0x51,47)]:put(off,body[src])
 for k in range(4):put(0x52+k,body[48+k])
 return bytes(out)
RAISE=retail(9);assert hashlib.sha256(RAISE).hexdigest()=='d42d03ef589dd252151ea0601a11ba08d2105c32a0a38639cafd62426ab7b359'
def seed(kind,k=0):
 global current_k
 current_k=k;begin(kind,0,5);rows[-1]=f'C {kind} {k} 5';base(0,5,0)
 for off in range(0,88,2):gw(off,int.from_bytes(RAISE[off:off+2],'little'),2)
 for i in range(13):
  aw(i,0,1,1);aw(i,4,i);aw(i,0x14,int(i>=5));aw(i,0x2c,1000);aw(i,0x30,700);aw(i,0x138,16);aw(i,0x140,32);aw(i,0x144,32);aw(i,0x14c,32);aw(i,0x150,100)
  aw(i,0x434,1);aw(i,0x46c,9);aw(i,0x418,5);aw(i,0x630,1,1)
  rows.append(f'O {i}');h.w64(actor(i)+0x648,obj+i*0x300)
 bw(0x81c0,0);bw(0x81dc,k)


for variant in range(256):
 k=0 if variant%2==0 else 5;seed('P',k);aw(k,0x46c,162);aw(k,0x418,45);aw(k,0xb8,0x400);aw(k,0x54,200);aw(k,0x3c,24);aw(k,0x40,20);aw(k,0x44,30);aw(k,0x48,24)
 n=1+variant%4;bw(0x7f08,n)
 for j in range(n):
  t=5+j if k==0 else j;pointer(0x7f10+8*j,t);pointer(0x7f80+8*j,(t+1)%13)
  aw(t,0x58,4);aw(t,0x5c,3);aw(t,0x60,3);aw(t,0x64,180);aw(t,0xbc,4 if variant&32 and j==0 else 0)
  aw(t,0xb4,[0,0,0x40,0x80,0x20,0x2000,0x4000,0][variant//4%8]);aw(t,0xb8,[0,4,0x800,0x100000,0x80000,0,0,0][variant//8%8])
 packet(bytes([0x6e,0,0,0,0])+struct.pack('>h',230)+bytes([0,0])+struct.pack('>h',5)+bytes([2,1,255]));endcase('P',k,5)
for kind in('B','X'):
 for variant in range(128):
  seed(kind,0)
  for j in range(7):bw(0xe4+4*j,0x12340000+variant+j)
  raw=bytes([0x32,variant%4,variant%7,[0,1,2,255][variant//7%4]])if kind=='B'else bytes([0x33])
  packet(raw+bytes([2,1,255]));endcase(kind,0,5)
body=bytes.fromhex(json.loads((ROOT/'reports/boost-jump-retail-records-147.json').read_text())['commands'][-1]['body_hex'])
def command45():
 for off,src,width in [(0x10,0,2),(0x12,2,1),(0x14,3,2),(0x16,5,1),(0x18,6,2),(0x1a,8,2),(0x1c,10,1),(0x1e,11,2),(0x20,13,4),(0x24,17,2),(0x26,19,1),(0x28,20,2),(0x2a,22,1),(0x2b,23,1),(0x2c,24,1)]:write('D',off,width,int.from_bytes(body[src:src+width],'big'))
for variant in range(512):
 k=[-1,0,1,4,5,12,13][variant%7];seed('C',k);command45();bw(0x7c6c,1,1);bw(0x7de0,[0,1,100,500][variant//7%4]);bw(0x7df0,0x10000);bw(0x805c,variant%13)
 for j in range(13):bw(0x8138+4*j,k if j==0 and 0<=k<13 else -1)
 bw(0x8134,int(0<=k<13));bw(0x6ce8,int(bool(variant&16)))
 if 0<=k<13:
  rows.append('MP '+str(k));h.w64(actor(k)+8,member);aw(k,0x14,variant//28%2);aw(k,0x138,16);aw(k,0x40,20);aw(k,0x478,1);aw(k,0x47c,162)
  aw(k,0x504,int(variant%3!=0),1);depth=[0,1,2,7][variant//56%4];aw(k,0x608,depth);aw(k,0x506,int(bool(variant&16)),1)
  for j in range(depth+1):aw(k,0x508+32*j,10);aw(k,0x50c+32*j,7);aw(k,0x510+32*j,100)
  aw(k,0xb4,[0,0x40,0x80,0x200,0x400,0][variant//112%6]);aw(k,0xb8,0x400|[0,0x200000,0x800000,0x10000000][variant//14%4]);aw(k,0xc0,[0,4,0x300000,0x100104][variant//28%4]);aw(k,0xbc,[0,0x80000,0x200000,0][variant//56%4]);mw(0x14c,[-100,0,25,100,2147483647][variant//7%5])
 packet(bytes([0x68,45,2,1,255]));endcase('C',k,5)
fixture=ROOT/'tests/fixtures/boost_flow_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original230%-power/status5 landing attacks, SHAKE/STOP packets and complete COMMAND45 transfer with action-stack flush, native timer, charge queue and frame retirement. Whole normalized battle images/RNG/ordered services.',seams=['Original-layout actors, exact retail command45 and allocated pending/action/ring owners. SetCommand, CalcMyTimer, ResetAction and queue math run natively. ClsWaitEffect is recorded with no persistent effect handle; actual nonzero payloads retain their runtime guard. No live/GPU claim.'])
(ROOT/'reports/boost-flow-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
