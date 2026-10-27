"""Frozen-binary automatic-command, status and target-buffer comparisons."""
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
h=ArmHarness(str(binary),native=('MATH_','GetCharacterParam','CalcMyTimer','ClearCommandER','ClsChrGuardER','ClsDeadChrStatusER','AddCommandQueueER','AddMenuQueueER','GameClass4RandEi','SetRandomTarget','SetTargetER','CheckEquipFlag','GetBuffToLong','GetBuffToWord'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values()if token in n)
game,battle,cmd,bsc=[h.alloc(n)for n in(0x50000,0x8bc8,0x30,128)]
h.set_applet(game)
actor=lambda k:battle+0x1a8+k*0x840
slot=lambda p:(p-actor(0))//0x840
rows=['SERAPH_AUTO_COMMAND_ARM_V1'];counts={};calls=[];executions=0;hook_enabled=False;guest=False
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
 for off in offsets:
  ptr=int.from_bytes(data[off:off+8],'little')
  if actor(0)<=ptr<actor(13)and(ptr-actor(0))%0x840==0:data[off:off+8]=(slot(ptr)+1).to_bytes(8,'little')
 return data
def finish(kind,k,mode=0,chosen=-1):
 global executions
 raw=[(counts[kind]*7919)&0x7fffffff,0,2147483647,6999,10000,72,500,900];rows.append('R '+' '.join(map(str,raw)));used=h.rand_sequence(raw)
 calls.clear();h.calls.clear();h.null_hits.clear()
 token={'A':'AddStatusER','C':'ClsStatusER','P':'CheckPlayerAutoCommandER','N':'CheckEnemyAutoActionER','T':'SetAtkTargetBufEiP6BTLACTS1_i'}[kind]
 args=(battle,mode,actor(k),actor(chosen)if chosen>=0 else 0,0)if kind=='T'else(battle,actor(k))
 result=h.call(find(token),*args)&1
 if kind in('C','T'):result=0
 executions+=1;assert not h.null_hits,(kind,counts,h.null_hits)
 allowed=('GetRand','ClsWaitEffect','SetMagicStatus','CheckPlayerAutoCommand','SetCommand','EndBattleMenu','StartBattleScript','GetCommandAbilityData','BufferControl3Get','memcpy','memmove','memset')
 assert all(any(t in n for t in allowed)for n,_ in h.calls),(kind,h.calls)
 rows.append('E '+' '.join(map(str,[result,len(used),fnv(normalized()),len(calls),*calls])))
def rings(i,k):
 for base,head in((0x7ff0,0x7fe8),(0x8060,0x8058)):
  start=i%13;length=i%5;bw(head,start);bw(head+4,(start+length)%13)
  for j in range(length):
   other=[k,1,5,k][j];aw(other,4,other);pointer(base+8*((start+j)%13),other)
for kind in('A','C'):
 for i in range(768):
  k=(0,6)[i%2];begin(kind,k);aw(k,0,1,1);aw(k,4,k);aw(k,0x14,i%2)
  status=[0,0x200,0x400,0x600,0x3f,0x1e7f,0x4000,0x170,0x5f7f][i//2%9]
  if kind=='C':status&=0x5f7f
  aw(k,0xb4,status);aw(k,0xe4 if kind=='A'else 0xdc,([0x200,0x400,0x600,0x60f,0x1e3f,0x640,0x670][i//3%7]if kind=='A'else[0x200,0x400,0x600,0xdf7f,0x5f7f,0x70][i//3%6]))
  bw(0x7de0,5);bw(0x7e8c,200);aw(k,0x68,31);aw(k,0x138,16);aw(k,0x2c,1010);aw(k,0x30,876)
  aw(k,0xbc,[0,0x80000,0x100000,0x200000,0x380000][i//4%5]);aw(k,0xb8,[0,0x3140000,0x10200000,0x430000][i//5%4]);aw(k,0xc0,0x100104);aw(k,0x9c,[0,0x10,0x506][i//6%3])
  if i%3==0:pointer(0x1a8+k*0x840+0x4f0,k)
  for off in(0x638,0x500,0x1c4,0x22c,0x230,0x234,0x238,0x23c,0x1d8):aw(k,off,123)
  rings(i,k);finish(kind,k)
for kind in('P','N'):
 for i in range(384):
  k=0 if kind=='P'else 6;begin(kind,k);aw(k,0,1,1);aw(k,4,k);aw(k,0x14,int(kind=='N'));aw(k,0x18,2 if i%3 else -1)
  aw(k,0xb4,[0,0x200,0x400,0x600][i%4]);aw(k,0x41c,1);aw(k,0x420,2);aw(k,0x478,4);aw(k,0x490,9)
  pointer(0x1a8+k*0x840+0x448,5);pointer(0x1a8+k*0x840+0x4a0,5)
  if i%3==0:pointer(0x6e20,k)
  for j,id in enumerate([2,3,1,-1]):aw(k,0x2b4+4*j,id)
  all_targets=i//4%2;action=i//8%2;rows.append(f'D {all_targets} {action}');h.w8(cmd+0x1c,8*all_targets);h.w8(cmd+0x26,action)
  hook_enabled=bool(i//16%2);guest=bool(i//32%2);rows.append(f'H {int(hook_enabled)} {int(guest)}')
  h.w32(bsc+4,16);h.write(bsc+24,struct.pack('>i',16));h.write(bsc+36,struct.pack('>h',0 if hook_enabled else -1))
  finish(kind,k)
rng=random.Random(20261027)
for i in range(768):
 mode=[0,1,2,5,6,9][i%6];chosen=[-1,0,1,5,6,12][i//6%6];party=[0,2,5][i//36%3];begin('T',0,mode,chosen,party)
 for off in range(0x7e90,0x7fe8,4):bw(off,0x5a5a5a5a)
 for k in range(13):
  aw(k,0,int(rng.randrange(5)!=0),1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0xb4,rng.choice([0,0,0x40,0x80,0x600]));aw(k,0xb8,rng.choice([0,0,0x20400,0x800,0x2000000]));aw(k,0xa0,rng.randrange(2))
  # Zero equipment uses a real original-layout member, with no attraction flags.
  if k<5:
   aw(k,0x10,k);rows.append(f'M {k}');h.w64(actor(k)+8,game+0x1a180+k*0x528)
 # Normalize member pointers separately, without guessing any live values.
 calls.clear();finish('T',0,mode,chosen)
fixture=ROOT/'tests/fixtures/auto_command_arm.txt'
fixture.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Full normalized BC images, RNG counts and ordered service arguments for AddStatus/ClsStatus, automatic party/enemy command decisions and target modes0/1/2/5/6/9.',seams=['Native status cleanup, target selection and RNG run unchanged. CheckPlayerAutoCommand during AddStatus is recorded and independently compared as a top-level routine.','Menu cancellation, SetCommand and guest-script services are recorded without prescribed game-state changes. Existing SetCommand fixtures and live input routes cover actual charge/menu mutation.','Confused enemy lookup uses a miniature original-layout BSC buffer, real endian readers and a recorded BufferControl::Get.','Target cases use real-layout zero-equipment members; existing random-party fixtures cover attraction equipment. No synthetic fixture is claimed as a live save.'])
(ROOT/'reports/auto-command-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(report,indent=2))
