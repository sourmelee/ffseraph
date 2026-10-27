"""Original gradual Stone and enemy transformation full-image/service comparisons."""
from pathlib import Path
import hashlib,json,random,struct,sys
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
h=ArmHarness(str(binary),native=('MATH_','GetCharacterParam','CalcMyTimer','ClearCommandER','ClsChrGuardER','ClsDeadChrStatusER','AddCommandQueueER','AddMenuQueueER','GameClass4RandEi','SetRandomTarget','SetTargetER','CheckEquipFlag','AddSlowlyStoneER','CheckMagicStatusIntervalER','SetStartActionER','SetPlayActionER','SetChrStatusNoDispER','ResetActionER','ResetChrActionER','GetBuffToLong','GetBuffToWord'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values()if token in n)
game,battle,cmd,bsc=[h.alloc(n)for n in(0x50000,0x8bc8,0x50,128)]
objects=h.alloc(13*0x300)
h.set_applet(game)
actor=lambda k:battle+0x1a8+k*0x840
slot=lambda p:(p-actor(0))//0x840
rows=['SERAPH_PETRIFY_ARM_V1'];counts={};calls=[];executions=0;hook_enabled=False;guest=False
def record(code,*values):calls.extend([code,*map(int,values)]);return 0
def hook(token,fn):h.retval[find(token)]=fn
hook('ClsWaitEffectER',lambda a:record(1,slot(a[1])))
hook('SetMagicStatusER',lambda a:record(2,slot(a[1]),a[2],a[3]))
hook('CheckPlayerAutoCommandER',lambda a:record(3,slot(a[1]))or 1)
hook('SetCommandER',lambda a:record(4,slot(a[1]),a[2]))
hook('EndBattleMenuEb',lambda a:record(5))
hook('StartBattleScript',lambda a:record(6,slot(a[2]),h.s32(a[4]))or int(guest))
hook('GetCommandAbilityDataEi',lambda a:cmd)
hook('BufferControl3GetEv',lambda a:record(7)or bsc)
hook('SetChrWaitAnimER',lambda a:record(4,slot(a[1])))
hook('DeadBtlCharacterER',lambda a:record(5,slot(a[1]),a[2]))
hook('SetStatusPalER',lambda a:record(6,slot(a[1])))
hook('ResetPaletteEventEi',lambda a:record(7,a[1]))
hook('DisposeImageEi',lambda a:record(8,a[1]))
hook('GetEnemyDataEi',lambda a:cmd)
hook('SetBtlEnemyModelER',lambda a:record(9,slot(a[1]),h.s32(a[2]),h.s32(a[3]),a[4]))
hook('ReserveSE2Ei',lambda a:record(10,a[1]))
hook('CopyAnimeData',lambda a:record(11,(a[0]-objects-0x70)//0x300,(a[1]-actor(0)-0x650)%0x840//0xf0))
for name in ('memcpy','memmove'):h.retval[name]=lambda a:h.write(a[0],h.read(a[1],a[2]))or a[0]
h.retval['memset']=lambda a:h.write(a[0],bytes([a[1]&255])*a[2])or a[0]
def bw(off,value,width=4):rows.append(f'B {off} {width} {int(value)}');getattr(h,'w'+str(width*8))(battle+off,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def pointer(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def begin(kind,k,mode=0,chosen=-1,party=5):
 global hook_enabled,guest
 for base,size in((game,0x50000),(battle,0x8bc8),(cmd,0x30),(bsc,128)):h.write(base,bytes(size))
 h.w32(h.syms['g_ActivePartyCount'],party);hook_enabled=False;guest=False
 rows.append(f'C {kind} {k} {mode} {chosen} {party}');counts[kind]=counts.get(kind,0)+1
def fnv(data):
 n=14695981039346656037
 for x in data:n=((n^x)*1099511628211)&0xffffffffffffffff
 return n
def normalized():
 data=bytearray(h.read(battle,0x8bc8))
 offsets=[0x6e20,*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8),*range(0x7ff0,0x8058,8),*range(0x8060,0x80c8,8),*range(0x80c8,0x8130,8)]
 for k in range(13):
  offsets.extend(0x1a8+k*0x840+p for p in(0x4a0,0x4f0,0x448,0x450,0x458,0x460))
  off=0x1a8+k*0x840+8
  if h.r64(battle+off):data[off:off+8]=(k+1).to_bytes(8,'little')
  off=0x1a8+k*0x840+0x648
  if h.r64(battle+off):data[off:off+8]=(k+1).to_bytes(8,'little')
 for off in offsets:
  ptr=int.from_bytes(data[off:off+8],'little')
  if actor(0)<=ptr<actor(13)and(ptr-actor(0))%0x840==0:data[off:off+8]=(slot(ptr)+1).to_bytes(8,'little')
 return data
def finish(kind,k,mode=0,chosen=-1):
 global executions
 raw=[(counts[kind]*7919)&0x7fffffff,0,2147483647,6999,10000,72,500,900];rows.append('R '+' '.join(map(str,raw)));used=h.rand_sequence(raw)
 calls.clear();h.calls.clear();h.null_hits.clear()
 token={'A':'AddStatusER','C':'ClsStatusER','P':'CheckPlayerAutoCommandER','N':'CheckEnemyAutoActionER','T':'SetAtkTargetBufEiP6BTLACTS1_i','S':'AddSlowlyStoneER','I':'CheckChrStatusIntervalEv','F':'SetEnemyTransformStatusER','X':'EneActionTransformER'}[kind]
 args=(battle,)if kind=='I'else(battle,actor(k),mode)if kind in('S','F')else(battle,actor(k))
 result=h.call(find(token),*args)&1
 if kind in('C','T','F','X'):result=0
 executions+=1;assert not h.null_hits,(kind,counts,h.null_hits)
 allowed=('GetRand','ClsWaitEffect','SetMagicStatus','CheckPlayerAutoCommand','SetCommand','EndBattleMenu','StartBattleScript','GetCommandAbilityData','BufferControl3Get','memcpy','memmove','memset','SetChrWaitAnim','DeadBtlCharacter','SetStatusPal','ResetPaletteEvent','DisposeImage','GetEnemyData','SetBtlEnemyModel','ReserveSE2','CopyAnimeData')
 assert all(any(t in n for t in allowed)for n,_ in h.calls),(kind,h.calls)
 rows.append('E '+' '.join(map(str,[result,len(used),fnv(normalized()),len(calls),*calls])))
def rings(i,k):
 for base,head in((0x7ff0,0x7fe8),(0x8060,0x8058)):
  start=i%13;length=i%5;bw(head,start);bw(head+4,(start+length)%13)
  for j in range(length):
   other=[k,1,5,k][j];aw(other,4,other);pointer(base+8*((start+j)%13),other)

for kind in('S','A'):
 for i in range(512):
  k=(0,6)[i%2];step=[1,5,0,-1,20][i//2%5];begin(kind,k,step);aw(k,0,1,1);aw(k,4,k);aw(k,0x14,int(k==6));aw(k,0xb4,[0,0x100,0x108,0x300,0x140][i//3%5]);aw(k,0x1f8,[-1,0,1,14,15,19,20,2147483647,-2147483648][i//5%9]);aw(k,0x1f4,123)
  aw(k,0xe4,[0x100,0x103,0x108,0x110,0x120,0x140,0x170][i//7%7]);bw(0x7de0,[1,5,90,32768][i//9%4]);bw(0x7e8c,30);aw(k,0x68,[1,20,999][i//11%3]);aw(k,0x138,16);aw(k,0x2c,1010);aw(k,0x30,876);aw(k,0xb8,[0,0x100000,0x4000000][i//13%3]);aw(k,0xbc,[0,0x80000,0x100000,0x200000][i//17%4]);rings(i,k);finish(kind,k,step)
for i in range(128):
 begin('I',0);bw(0x7de0,[1,5,90][i%3]);bw(0x7e8c,30)
 for k in(0,1,5,6):
  aw(k,0,int(not(k==6 and i%3==0)),1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x2c,1010);aw(k,0x30,700);aw(k,0x68,20);aw(k,0x138,[8,16,24][(i+k)%3]);aw(k,0x140,32);aw(k,0x144,32);aw(k,0x14c,32)
  aw(k,0xb4,[0x100,0x108,0x500,0x900,0x140,0x180][(i+k)%6]);aw(k,0xb8,2 if(i+k)%7==0 else 0);aw(k,0x1b0,1000);aw(k,0x1f8,[0,5,15,18,19][(i+k)%5]);aw(k,0x1f4,[0,1,16,24,99][(i+k)%5]);aw(k,0x230,1000);aw(k,0x234,-25600);aw(k,0x504,(i+k)%2,1);aw(k,0xb9,4 if k==5 and i%13==0 else 0,1)
 for j in range(8):finish('I',0)
for kind in('F','X'):
 for i in range(512):
  k=5+i%8;animate=i%2;begin(kind,k,animate);aw(k,0,int(i%17!=0),1);aw(k,4,k);aw(k,0x14,0 if i%19==0 else 1);aw(k,0x10,0);aw(k,0xbc,0x4000 if i%11 else 0);aw(k,0xb4,[0,0x10,0x20,0x30][i//2%4]);aw(k,0xb8,0x10000 if i//8%5==0 else 0);aw(k,0x830,i//11%2);aw(k,0xa4,i//13%2)
  h.w16(cmd+0x46,12);h.w8(cmd+0x48,3);aw(k,0x834,1,1);aw(k,0x505,1,1);rows.append(f'O {k}');h.w64(actor(k)+0x648,objects+k*0x300)
  depth=i//3%3;aw(k,0x608,depth);aw(k,0x504,1,1);aw(k,0x506,i//7%2,1);bw(0x6ce8,i//7%2);bw(0x8134,1);bw(0x8130,7)
  for j in range(13):bw(0x8138+4*j,k if j==0 else -1)
  off=0x508+depth*32;aw(k,off,21);aw(k,off+8,[0,1,100,101][i//3%4]);aw(k,off+12,i//5%3);aw(k,off+16,i//7%3);aw(k,off+20,i//11%4);aw(k,off+24,i//13%2)
  finish(kind,k,animate)
fixture=ROOT/'tests/fixtures/petrify_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Full normalized BC images, RNG and service order for AddSlowlyStone, AddStatus, repeated CheckChrStatusInterval, SetEnemyTransformStatus and EneActionTransform.',seams=['Native guard/dead-status/command/action-stack helpers run unchanged. Enemy death, wait/status display, model/texture/copy/sound requests are recorded; runtime adapters and original live inputs cover integration.','Transform cases use original monster record12/palette3 and allocated object pointers. This fixture does not claim GPU or whole-scene pixel parity.','Gradual interval cases preserve actual native counter progression, Stop/skip rules, petrification priority and existing Sleep work. No live save state is injected.'])
(ROOT/'reports/petrify-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(report,indent=2))
