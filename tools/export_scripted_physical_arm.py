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

native=('SetTargetNormalPhysicAttack','SetNormalPhysicAttack','IsPhysicAttackHit','BSC_SetTarget','BSC_TargetSave','BSC_TargetLoad','GetBuffToWord','GetBuffToLong','BSC_SetAttackStatus','SetActionMagicAttack','BSC_GetOtherValue','BSC_GetValue','BSC_GetParamValue','BSC_SetParamValue','BSC_SetValue','MATH_','GameClass4RandEi','GetCharacterParam','CalcElementPoint','CalcRacePoint',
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
        for p in (0x448,0x450,0x458,0x460,0x4f0,0x618):
            value=h.r64(battle+off+p)
            if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:replace(off+p,slot(value)+1)
    for off in [*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8)]:
        value=h.r64(battle+off)
        if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:replace(off,slot(value)+1)
    if h.r64(battle+0x81b8):replace(0x81b8,1)
    return raw

rows=['SERAPH_SCRIPTED_PHYSICAL_ARM_V1'];counts={};executions=0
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
 allowed=('GetMgcData','GetRand','GetCommandAbilityData','GetItemData','SetChrWaitAnim','SetChrStatusNoDisp','CheckEnemyPosition','memcpy','memmove')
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


THUNDARA=retail(27)
def targetseed(kind,k,variant):
 seed(kind,k)
 raw=THUNDARA if kind=='M'else RAISE
 for off in range(0,88,2):gw(off,int.from_bytes(raw[off:off+2],'little'),2)
 aw(k,0x46c,27 if kind=='M'else 159);aw(k,0x3c,24);aw(k,0x40,20);aw(k,0x44,30);aw(k,0x48,24);aw(k,0x54,200)
 mw(0x20c,20);mw(0x210,200);bw(0x81c8,2048)
 n=1+variant%4;bw(0x7f08,n)
 for j in range(n):
  t=(5+j)if k==0 else j;pointer(0x7f10+8*j,t);pointer(0x7f80+8*j,(t+1)%13)
  aw(t,0x58,4);aw(t,0x5c,3);aw(t,0x60,3);aw(t,0x64,180);aw(t,0xa4,1 if variant&16 else 0)
  aw(t,0xbc,4 if variant&32 and j==0 else 0);aw(t,0xb4,[0,0,0x40,0x80,0x20,0x2000,0x4000,0][variant//4%8])
  aw(t,0xb8,[0,4,0x800,0x100000,0x80000,0,0,0][variant//8%8]);aw(t,0x1dc,2)
  aw(t,0x70,32 if variant&64 else 0);aw(t,0x74,32 if variant&128 else 0)
 return n

for kind in('P','M'):
 for variant in range(256):
  k=0 if variant%2==0 else 5;targetseed(kind,k,variant)
  power=[72,80,100,145,0,-25,200,32767][variant//4%8];ind=variant%3==0
  if ind:bw(0x87cc,power)
  value=0 if ind else power
  header=bytes([0x6e,0 if kind=='P'else 3,0,0,int(ind)])+struct.pack('>h',value)
  operands=bytes([32,0])+struct.pack('>h',[4,0,3,0x104,0x800,0x1000,0x20,0x80][variant//8%8])if kind=='P'else struct.pack('>h',27)
  packet(header+operands+bytes([2,1,255]));endcase(kind,k,5)

for kind in('E','C','W','R'):
 for variant in range(64):
  k=[-1,0,5,13][variant%4];seed(kind,k)
  bw(0x81a8,0x12345678);bw(0x81ac,0xabcdef);bw(0x81b0,999);bw(0x81b4,888)
  if 0<=k<13:aw(k,0xa8,-123)
  if kind=='E':raw=bytes([0x66,variant])+struct.pack('>h',[-1,0,51,32767][variant//4%4])+bytes([variant%3])
  elif kind=='C':raw=bytes([0x67])
  elif kind=='W':
   ind=variant%2;value=[100,-50,0,32767][variant//4%4];bw(0x87cc,value);raw=bytes([0x6f,ind])+struct.pack('>h',0 if ind else value)
  else:raw=bytes([0x70])
  packet(raw+bytes([2,1,255]));endcase(kind,k,5)

for variant in range(128):
 k=[0,0,-1,13][variant%4];seed('Q',k);bw(0x81f0,[4,5,1,2][variant//4%4]);bw(0x81f4,5);bw(0x81c8,[0,2048,3,0x1049][variant//8%4])
 for j in range(13):bw(0x8138+4*j,0 if j==(5 if variant&16 else 0) else -1)
 bw(0x8134,1);bw(0x8130,7)
 if k==0:aw(k,0x608,variant//32%3);aw(k,0x41c,variant//64%2);aw(k,0x504,1,1)
 write('D',0x26,1,1);write('D',0x24,2,0x3000)
 endcase('Q',k,5)

script=(ROOT.parent/'Android/proper_obb/bsc.dat').read_bytes()
assert hashlib.sha256(script).hexdigest()=='2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1'
for variant in range(128):
 seed('G',0);n=variant%9;pass_id=variant//9%2;aw(0,0x41c,pass_id);aw(0,0x434+4*pass_id,5)
 for k in range(5,13):aw(k,0,int(k<5+n),1)
 packet(script[121746:121811]+bytes([2,1,255]));endcase('G',0,5)

fixture=ROOT/'tests/fixtures/scripted_physical_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),thundara_sha256=hashlib.sha256(THUNDARA).hexdigest(),
 scope='Original VM sub0 physical/sub3 Thundara packets, event override/clear, power/reset, explicit-target party command1 child-action requests, and exact Gale target/count/145-divide/72-cap prefix. Whole normalized battle images, RNG and ordered callbacks.',
 seams=['Isolated original-layout actors and exact retail Thundara record. Small programs yield after the packet. Original battle code executes all numeric work; external palette/model services are not claimed here.', 'Party ACTION requires an existing pending parent and records CheckEnemyPosition. Full live input supplies actual resource owners. No original GPU parity claim.'])
(ROOT/'reports/scripted-physical-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
