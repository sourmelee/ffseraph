"""Original ARM Blink/Reflect, Dispel and bounce-buffer contracts; no PC goldens."""
from pathlib import Path
import hashlib,json,sys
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
h=ArmHarness(str(binary),native=('MATH_','GameClass4RandEi','GetCharacterParam','CalcMagicStatusER','SetMagicStatusER','CheckMagicStatusIntervalER','SetRandomTarget','SetTargetER','CheckEquipFlag','CheckRefrecER','SetMagicHitER','IsMagicHitER','SetTargetBuf_Refrec','SetMagicDamage','CalcMyTimer','CheckChrStatusInterval','ClearCommandER','ClsChrGuardER','CalcMagicDmgER','CalcMagicHpDamage','CalcElementPoint','CalcRacePoint','CalcRevisionDmg','IsAtkRangeBack'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,mgc,item=[h.alloc(n) for n in (0x50000,0x8bc8,0x58,0x48)]
h.set_applet(game);actor=lambda k:battle+0x1a8+k*0x840;slot=lambda p:(p-actor(0))//0x840
h.retval[find('GetMgcDataEi')]=lambda a:mgc
h.retval[find('GetItemDataEi')]=lambda a:item
events=[]
h.retval[find('SetChrWaitAnimER')]=lambda a:events.append(slot(a[1])) or 0
for name in ('memcpy','memmove'):h.retval[name]=lambda a:h.write(a[0],h.read(a[1],a[2])) or a[0]
h.retval['memset']=lambda a:h.write(a[0],bytes([a[1]&255])*a[2]) or a[0]
rows=['SERAPH_UTILITY_ARM_V1'];counts={};executions=0
def begin(kind,k=1,type=12,duration=15,count=1,party=5):
 for p,n in ((game,0x50000),(battle,0x8bc8),(mgc,0x58),(item,0x48)):h.write(p,bytes(n))
 h.w32(h.syms['g_ActivePartyCount'],party);rows.append(f'C {kind} {k} {type} {duration} {count} {party}');counts[kind]=counts.get(kind,0)+1
def write(tag,p,w,n):
 rows.append(f'{tag} {p} {w} {int(n)}');getattr(h,'w'+str(w*8))((battle if tag=='B' else mgc)+p,n)
def bw(p,n,w=4):write('B',p,w,n)
def aw(k,p,n,w=4):bw(0x1a8+k*0x840+p,n,w)
def gw(p,n,w=4):write('G',p,w,n)
def ptr(p,k):rows.append(f'P {p} {k}');h.w64(battle+p,actor(k))
def member(k,equip=False):
 rows.append(f'M {k} {int(equip)}');h.w64(actor(k)+8,game+0x1a180+k*0x4c4)
 if equip:h.w16(game+0x1a1ce+k*0x4c4,1);h.w16(item+0x26,0x4000)
def fnv(data):
 n=14695981039346656037
 for x in data:n=((n^x)*1099511628211)&0xffffffffffffffff
 return n
def norm():
 data=bytearray(h.read(battle,0x8bc8));offsets=[0x7e90,*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8)]
 for k in range(13):
  offsets.extend(0x1a8+k*0x840+p for p in (0x448,0x450,0x458,0x460,0x4f0))
  p=0x1a8+k*0x840+8
  if h.r64(battle+p):data[p:p+8]=(k+1).to_bytes(8,'little')
 for p in offsets:
  value=int.from_bytes(data[p:p+8],'little')
  if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:data[p:p+8]=(slot(value)+1).to_bytes(8,'little')
 return data
def finish(kind,k,type=12,duration=15,count=1,party=5):
 global executions
 raw=[0,9999,49,50,2147483647,1,10000,9998]*16;rows.append('R '+' '.join(map(str,raw)));used=h.rand_sequence(raw)
 events.clear();h.calls.clear();h.null_hits.clear()
 token={'Q':'CalcMagicStatusER','S':'SetMagicStatusER','I':'CheckMagicStatusIntervalER','N':'CheckChrStatusIntervalEv','R':'SetRandomTargetEii','F':'CheckRefrecER','H':'SetMagicHitER','B':'SetTargetBuf_RefrecEv','D':'SetMagicDamageER','L':'SetMagicDamageER'}[kind]
 args=(battle,actor(k),type,duration&0xffffffff,count) if kind=='Q' else (battle,actor(k),type,duration&0xffffffff) if kind=='S' else (battle,actor(k),type) if kind=='I' else (battle,) if kind in ('N','B') else (battle,type,count) if kind=='R' else (battle,actor(k),actor(type)) if kind in ('F','D','L') else (battle,actor(k))
 result=h.s32(h.call(find(token),*args));executions+=1
 if kind in ('H','B','D','L'):result=0
 assert not h.null_hits,(kind,counts,h.null_hits)
 assert all(any(t in n for t in ('GetMgcData','GetItemData','GetRand','SetChrWaitAnim','memcpy','memmove','memset')) for n,_ in h.calls),(kind,h.calls)
 rows.append('E '+' '.join(map(str,[result,len(used),fnv(norm()),len(events),*events])))

for kind in ('Q','S','I'):
 for i in range(512 if kind!='I' else 256):
  k=[0,1,5,12][i%4];type=12+i//4%2;duration=[-2147483648,-7,-1,0,1,2,15,2147483647][i//8%8];count=i//64%5
  begin(kind,k,type,duration,count);aw(k,0,1,1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x98,1<<type if i%7==0 else 0)
  aw(k,0xb8,[0,4,0x20,0x24,0x82][i//5%5]);aw(k,0xe8,0x800);aw(k,0x1dc,[0,1,2,5,-1][i//3%5]);aw(k,0x1e0,[-2147483648,-1,0,1,2,15,100,2147483647][i//7%8]);bw(0x7de0,[1,90,32768,2147483647][i//11%4])
  for j in range(8 if kind=='I' else 1):finish(kind,k,type,duration,count)
for i in range(128):
 begin('N');bw(0x7de0,[1,90,32768][i%3])
 for k in (0,1,5,6):
  aw(k,0,int((i+k)%11!=0),1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x138,16);aw(k,0x140,32);aw(k,0x144,32);aw(k,0x14c,32)
  aw(k,0xb4,[0,0x40,0x80][(i+k)//7%3]);aw(k,0xb9,4 if (i+k)%13==0 else 0,1);aw(k,0xb8,[0,4,0x20,0x24][(i+k)%4]);aw(k,0x9c,[0,0x1000,0x2000,0x3000][(i+k)//3%4]);aw(k,0x1dc,1);aw(k,0x1e0,[-1,0,1,2,5,100][(i+k)//5%6])
 for j in range(8):finish('N',1)
for kind in ('R','F','H','B'):
 for i in range(512):
  k=0 if i%2 else 5;target=1 if i%2 else 6;side=i//2%2;mask=i//4%16;begin(kind,k,side if kind=='R' else target,0,mask)
  gw(0x10,1,1);gw(0x28,2,2);gw(0x1a,[0,50,100][i//11%3],1);gw(0x42,[0,1,5,0x201][i//13%4],2);gw(0x3e,2 if i%3==0 else 0,1);gw(0x40,[0,0x40,0x80,0xc0][i//17%4],2)
  for a in range(13):
   aw(a,0,int((i+a)%7!=0),1);aw(a,4,a);aw(a,0x10,a);aw(a,0x14,int(a>=5));aw(a,0x28,30);aw(a,0x50,16);aw(a,0x58,12);aw(a,0x5c,4);aw(a,0xa0,(i+a)%2)
   aw(a,0xb4,[0,0,0,0x40,0x80,0x4][(i+a)//3%6]);aw(a,0xb8,[0,4,0x20,0x24,0x800,0x20000,0x400,0x2000000][(i+a)//5%8]);aw(a,0xbc,0)
   if a<5:member(a,(i+a)%9==0)
  aw(k,0,1,1);aw(k,0x46c,8);aw(k,0xb8,0x1000 if i%23==0 else 0);bw(0x7e98,mask);ptr(0x7e90,k)
  n=1+i%5;bw(0x7f08,n)
  for j in range(n):ptr(0x7f10+8*j,(target+j)%13)
  if kind=='B':
   for j in range(n):
    t=(target+j)%13;aw(t,0xbc,4 if (i+j)%4 else 0);ptr(0x7f80+8*j,((target if i%3==0 else k)+j%2)%13)
  if kind=='R':finish(kind,k,side,0,mask)
  else:finish(kind,k,target)
for i in range(768):
 k,t=(0,5) if i%2 else (5,0);mode=i//2%3;begin('D',k,t)
 for a in (k,t):aw(a,0,1,1);aw(a,4,a);aw(a,0x14,int(a>=5))
 aw(k,0x46c,8);aw(k,0x468,1);gw(0x10,[1,2,17][i//3%3],1);gw(0x28,2,2);gw(0x42,4|(0x100 if i%5 else 0),2);gw(0x34,4 if mode==2 else 0,2);gw(0x3e,2 if mode==2 else 0,1);gw(0x38,0 if mode==2 else 1<<(12+mode));gw(0x32,[-7,0,2,15][i//7%4],2);gw(0x3d,i%9,1);gw(0x56,0x400 if i%11==0 else 0,2)
 if mode==2:gw(0x40,0x200 if i%4 else 0,2)
 aw(t,0xbc,1);aw(t,0xb4,[0,0x200,0x6ff][i//11%3]);aw(t,0xb8,[0,0x24,0xfffffff,0x10800000][i//13%4]);aw(t,0x98,0x3000 if i%5==0 else 0);aw(t,0x138,24);aw(t,0x140,40);aw(t,0x144,24);aw(t,0x14c,24)
 for p in range(0x1b0,0x1f0,4):aw(t,p,[0,1,-1,900][(i+p)%4])
 bw(0x7f08,1+i%4)
 for j in range(1+i%4):a=(t+j)%13;aw(a,4,a);ptr(0x7f10+8*j,a)
 finish('D',k,t)
for i in range(256):
 k,t=(0,5) if i%2 else (5,0);original=1 if k==0 else 6;begin('L',k,t)
 for a in (k,t,original):
  aw(a,0,1,1);aw(a,4,a);aw(a,0x10,a);aw(a,0x14,int(a>=5));aw(a,0x28,30);aw(a,0x2c,1000);aw(a,0x30,700);aw(a,0x54,20);aw(a,0x58,20);aw(a,0x138,16);aw(a,0x140,32);aw(a,0x144,32);aw(a,0x14c,32);member(a)
 aw(k,0x468,1);gw(0x10,1,1);gw(0x22,1,2);gw(0x24,2,2);gw(0x28,2,2);gw(0x2a,20,2);gw(0x42,4,2);aw(t,0xbc,1);aw(original,0xbc,4);bw(0x7f08,1);ptr(0x7f10,original);ptr(0x7f80,t)
 aw(t,0xc8,[-99,0,99][i%3]);aw(t,0x84,0x80 if i%5==0 else 0);aw(k,0x628,i%2,1)
 rows.append(f'X {k}');h.w32(actor(k)+0x46c,1);finish('L',k,t)
out=ROOT/'tests/fixtures/utility_arm.txt';out.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(out),scope='Complete normalized battle images, RNG use and wait-service order for Blink/Reflect queue/set/interval, full status intervals, standalone random targeting, CheckRefrec, SetMagicHit, the native bounce-list quirk and complete SetMagicDamage on pure utility records.',seams=['Native hit, random, equipment-check, status and buffer helpers execute unchanged. GetItemData/GetMgcData resolve isolated original-layout records; wait requests are recorded.','Synthetic isolated inputs never become saved live expectations. Graphics/effect phases are separately compared; no original GPU parity claim.'])
(ROOT/'reports/utility-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(report,indent=2))
