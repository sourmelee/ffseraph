"""Original ARM attack-up queue, setter, refresh, expiry and complete interval images."""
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
rows=['SERAPH_ATTACK_FACTOR_ARM_V1'];counts={};executions=0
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
 for i in range(256):
  k=[0,1,5,12][i%4];duration=[-2147483648,-7,-1,0,1,2,15,2147483647][i//4%8];count=i//32%5
  begin(kind,k,6,duration,count);aw(k,0,1,1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x98,0x40 if i%7==0 else 0);aw(k,0x140,[0,24,32,40,48,2147483647][i//3%6]);aw(k,0xe8,0x800);aw(k,0x104,99);aw(k,0x1b8,[-2147483648,-1,0,1,2,15,100,2147483647][i//5%8]);bw(0x7de0,[1,90,32768,2147483647][i//7%4])
  for j in range(4 if kind=='I'else 1):finish(kind,k,6,duration,count)
for i in range(128):
 begin('N');bw(0x7de0,[1,90,32768][i%3])
 for k in (0,1,5,6):
  aw(k,0,int((i+k)%11!=0),1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x138,16);aw(k,0x140,[32,40][(i+k)%2]);aw(k,0x144,32);aw(k,0x14c,32)
  aw(k,0xb4,[0,0x40,0x80][(i+k)//7%3]);aw(k,0xb9,4 if(i+k)%13==0 else 0,1);aw(k,0x98,0x40 if(i+k)%17==0 else 0);aw(k,0x9c,0x40 if(i+k)%3==0 else 0);aw(k,0x1b8,[-1,0,1,2,5,100][(i+k)//5%6])
 for j in range(4):finish('N',1)
fixture=ROOT/'tests/fixtures/attack_factor_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(decompile),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original timed attack-up kind6: queue, immunity, signed duration, stronger/refresh behavior, 40/32 factor, expiry to32 and complete multi-actor intervals with ordered wait requests. Every expected complete image executes the original ARM.',seams=['Isolated original-layout actors; external wait-animation calls recorded. Full interval sequences include auto refresh, inactive/dead/petrified/stopped actors and expiry order.','No original GPU or live command claim; real-input Aura/Mighty Wall routes are separate.'])
(ROOT/'reports/attack-factor-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
