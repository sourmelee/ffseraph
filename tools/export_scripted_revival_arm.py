"""Original ARM Mega Raise script target lists, damage/apply packets, modifiers, direct Raise and HP stores."""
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

native=('BSC_SetTarget','BSC_TargetSave','BSC_TargetLoad','GetBuffToWord','GetBuffToLong','BSC_SetAttackStatus','SetActionMagicAttack','BSC_GetValue','BSC_GetParamValue','BSC_SetParamValue','BSC_SetValue','MATH_','GameClass4RandEi','GetCharacterParam','CalcElementPoint','CalcRacePoint',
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
    if h.r64(battle+0x81b8):replace(0x81b8,1)
    return raw

rows=['SERAPH_SCRIPTED_REVIVAL_ARM_V1'];counts={};executions=0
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
 else:h.call(find('BattleScriptExecEv'),battle)
 executions+=1;assert not h.null_hits,(kind,h.null_hits,h.calls)
 allowed=('GetMgcData','GetRand','SetChrWaitAnim','memcpy','memmove')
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

for requested in(3,0xfb,0xff):
 for variant in range(64):
  selected=(-1,0,5,13)[variant%4];seed('T',selected)
  for i in range(13):
   aw(i,0,int(i<2 or i>=5 or variant&8),1);aw(i,0xb4,(0x80 if i%2 else 0)if variant&4 else 0)
   if variant&16 and i in(1,7):aw(i,0xb8,0x400)
   if variant&32 and i in(2,6):aw(i,0xb4,0xc0)
  if selected in(0,5):pointer(0x1a8+selected*0x840+0x448,selected)
  endcase('T',selected,5,requested)

for kind in('S','L'):
 for variant in range(256):
  seed(kind);index=[0,1,7,8,9,255][variant%6];n=variant//6%14
  if kind=='L'and index==8:n=min(n,8)
  bw(0x7e9c,n if kind=='S'else 13)
  for i in range(13):
   if i%4==3:bw(0x7ea0+8*i,0,8)
   else:pointer(0x7ea0+8*i,(i+variant)%13)
   if index<9:bw(0x89cc+52*index+4*i,-1 if i%4==3 else(i+variant)%13)
  if index<9:bw(0x8b6c+4*index,n)
  endcase(kind,0,5,index)

for variant in range(256):
 selected=(-1,0,5,13)[variant%4];seed('H',selected)
 if selected in(0,5):
  aw(selected,0x2c,[-1000,0,1,8,999,1000,9999,2147483647][variant//4%8]);aw(selected,0xb8,[0,0x20000000,0xffffffff,0x12345678][variant//32%4])
 value=[-10,0,1,124,125,126,1000,2000,-2147483648,2147483647][variant//4%10];endcase('H',selected,5,value)

for kind,total in [('M',256),('C',128),('D',128),('F',128)]:
 for variant in range(total):
  selected=(-1,0,5,13)[variant%4];seed(kind,selected)
  if selected in(0,5):aw(selected,0xb8,[0,0xffffffff,0x20004000][variant//4%3]);aw(selected,0xc0,[0,0xffffffff,0x12345678][variant//7%3])
  bw(0x81c8,0x12345678)
  if kind=='M':
   status=[0,1,3,0x1000,-1,-32768,0x1fff,0x800][variant//4%8];packet(bytes([0x71,variant%256,255-variant%256])+struct.pack('>h',status)+bytes([2,1,255]))
  elif kind=='C':packet(bytes([0x72,2,1,255]))
  elif kind=='D':
   n=variant//4%14;bw(0x7f08,n);bw(0x7e9c,13);bw(0x6e7d,variant%256,1)
   for i in range(13):
    pointer(0x7ea0+8*i,12-i);pointer(0x7f10+8*i,i);pointer(0x7f80+8*i,12-i);aw(i,0xbc,4 if(i+variant)%3==0 else 1)
   packet(bytes([0xf5,255]))
  else:bw(0x6e7c,[0,1,255][variant//4%3],1);bw(0x7db4,0x12345678);packet(bytes([0xf6,255]))
  endcase(kind,selected,5)

for variant in range(256):
 k=0 if variant%2==0 else 5;seed('A',k);n=1+variant//2%13;bw(0x7f08,n);aw(k,0xb8,0x6000 if variant&4 else 0);aw(k,0x46c,9);aw(k,0xa8,100);bw(0x7df0,0x200 if variant&8 else 0)
 for i in range(13):
  pointer(0x7f10+8*i,i);pointer(0x7f80+8*i,12-i);aw(i,0xbc,4 if(i+variant)%7==0 else 0);aw(i,0xb4,0x80 if(i+variant)%3 else 0);aw(i,0x30,0 if(i+variant)%3 else 700)
 endcase('A',k,5)

fixture=ROOT/'tests/fixtures/scripted_revival_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),raise_record_sha256=hashlib.sha256(RAISE).hexdigest(),
 scope='Original BSC target modes3/FB/FF, target save/load, HP setter5 and wait threshold, attack modifiers/clear, damage/apply yields, direct Raise attack without MP. Whole normalized battle images, RNG and ordered callbacks.',
 seams=['Original-layout isolated actors and exact retail Raise record; no live-state replay or GPU claim. All expectations execute original ARM.',
 'Small bounded VM programs execute original packets then yield; pointers normalize to native handles. No implicit scheduler, resource or revival callback result is invented.','Target-load counts stay within13 original entries; malformed overruns remain explicit boundaries.'])
(ROOT/'reports/scripted-revival-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
