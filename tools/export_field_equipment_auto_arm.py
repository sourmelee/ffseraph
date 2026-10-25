"""Original ARM64 Optimize/Remove All; explicit equipment-refresh responses."""
from pathlib import Path
import sys,hashlib,json,random,struct
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('MenuClass14SetEquipStrong','MenuClass15EquipTakeOffAll','MenuClass17IsEquipTakeOffAll','MenuClass8MakeSort','MenuClass5EquipEiii','MenuClass7IsEquip','MenuClass11IsPartEquip','MenuClass10IsBothHand','GameClass9QuickSort','GameClass17AddQuickSortStack','GameClass7AddItem','GameClass11GetItemData','GameClass18GetPartyMemberData','GameClass20SetMemberEquipStatusEi','MATH_'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,jobs=h.alloc(0x50000),h.alloc(0x130)
member,menu=game+0x1a180,game+0x34460
h.set_applet(game)
h.retval[find('GetJobDataEi')]=lambda a:jobs+0x98*a[1]
rng=random.Random(20261025122);rows=['SERAPH_FIELD_EQUIPMENT_AUTO_ARM_V1'];counts={};executions=0
coverage=dict(remove_success=0,remove_refused=0,optimize_success=0,optimize_refused=0,remove_alias_refresh=0,original_two_hand_examples=[])
events=[];responses=[];member_inputs=[];items=[]
def fnv(raw):
 n=14695981039346656037
 for c in raw:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def refresh(a):
 ptr=a[1];id=(ptr-member)//0x4c4
 assert ptr in (member,member+0x4c4)
 slots=[h.r16(ptr+0x4e+2*k,signed=True) for k in range(5)]
 events.append([1,id,h.r32(ptr+0x118,signed=True),h.r32(ptr+0x11c,signed=True),*slots])
 n=sum(e[0]==1 for e in events)-1;assert n<2
 for k,v in enumerate(responses[n]):h.w32(ptr+0x1f0+4*k,v)
 flags=member_inputs[id][3]
 for item in slots:
  if item:flags|=items[item-1][7]
 h.w8(ptr+0x12c,flags);h.w32(ptr+0x128,member_inputs[id][4])
 for cur,mx in ((0x118,0x1f0),(0x11c,0x1f4)):
  if h.r32(ptr+cur,signed=True)>h.r32(ptr+mx,signed=True):h.w32(ptr+cur,h.r32(ptr+mx))
 return 0
def sound(a):events.append([2,a[1],0,0,0,0,0,0,0]);return 0
h.retval[find('SetMemberEquipStatusER13MEMBER_STATUS')]=refresh
h.retval[find('SoundCtrlClass9ReserveSEEi')]=sound
def profile(i):
 members=[]
 for k in range(2):
  members.append([int(i%7==0) if k==0 else 1,rng.randrange(2),rng.choice([0,0,0,1,2,4,8,16,31]),rng.choice([0,2,4,6]),0x7fffff,rng.choice([0,0,1,31]),rng.randrange(1,250),rng.randrange(1,100),200,80,rng.randrange(5),rng.randrange(5),rng.choice([0,7,8]),rng.choice([0,9,10]),rng.choice([0,11,12])])
 types=[1,1,1,1,16,16,17,19,20,22,23,23,1,14,15,25]
 data=[[t,rng.randrange(8),rng.choice([0,0,0,2,4,0x80000000]),*[rng.choice([-32768,-1,0,1,10,40,100,32767]) for _ in range(4)],rng.choice([0,0,0,2,4])] for t in types]
 quantities=[[rng.choice([0,0,1,2,5,97,98] if i%8>=2 else [0,1,98,99]) for _ in range(16)] for _ in range(3)]
 slot_lists=[[rng.randrange(17) for _ in range(32)] for _ in range(3)]
 if i%8==0:members[0][10]=1;quantities[i%3][0]=99
 if i%8==1:members[0][10:12]=[1,1];quantities[i%3][0]=98
 response=[[20,10,*[rng.getrandbits(32) for _ in range(11)]],[100,50,*[rng.getrandbits(32) for _ in range(11)]]]
 if i<32:
  members[0]=[0,int(i%4>=2),[0,0,1,2][i%4],4,0x7fffff,0,70,40,200,80,0,0,0,0,0]
  for d in data:d[2]=0;d[7]=0
  data[0][1]=1;data[0][3]=70 if i%2 else 80;data[0][4]=0
  data[1][1]=4;data[1][3:5]=[55,0];data[2][1]=4;data[2][3:5]=[50 if i%2 else 40,0]
  quantities[i%3]=[2]*16;quantities[i%3][1:3]=[1,1];slot_lists[i%3]=[1,2,3,7,9,11]+[0]*26
 return [i%3,(i//3)%3,i%8],members,data,quantities,slot_lists,response
def flatten(p):
 head,ms,it,qs,sl,rs=p
 return [*head,*[v for m in ms for v in m],*[v for d in it for v in d],*[v for q in qs for v in q],*[v for s in sl for v in s],*[v for r in rs for v in r]]
def base(p):
 global events,responses,member_inputs,items
 head,member_inputs,items,qty,slot_lists,responses=p;bag,side,pos=head;events=[]
 h.write(game,bytes(0x50000));h.write(jobs,bytes(0x130));h.w32(game+0x21730,bag);h.w32(game+0x21424,side)
 h.w64(game+0x25338,game+0x21734+bag*0xa00);h.w64(game+0x25340,game+0x23534+bag*0xa00)
 for s in range(3):
  for k in range(8):h.w32(game+0x21428+s*0x20+4*k,-1)
 h.w32(game+0x21428+side*0x20+pos*4,0)
 for id,m in enumerate(member_inputs):
  ptr=member+id*0x4c4;alias,hand,locks,flags,types,cls,hp,mp,mhp,mmp,*gear=m
  h.w8(ptr+0x30,alias);h.w8(ptr+0x33,hand);h.w8(ptr+0x34,id);h.w32(ptr+0x58,locks);h.w8(ptr+0x12c,flags);h.w32(ptr+0x128,types);h.w32(ptr+0x118,hp);h.w32(ptr+0x11c,mp);h.w32(ptr+0x1f0,mhp);h.w32(ptr+0x1f4,mmp);h.w8(jobs+id*0x98+0x1c,cls)
  for k,v in enumerate(gear):h.w16(ptr+0x4e+2*k,v)
 for id,d in enumerate(items,1):
  t,f,j,*rest=d;ptr=game+0x25380+id*0x60;h.w8(ptr+0x10,t);h.w16(ptr+0x26,f);h.w32(ptr+0x5c,j)
  for k,v in enumerate(rest[:4]):h.w16(ptr+0x38+2*k,v)
 for b in range(3):
  for k,v in enumerate(qty[b],1):h.w32(game+0x21734+b*0xa00+4*k,v)
  for k,v in enumerate(slot_lists[b]):h.w32(game+0x23534+b*0xa00+4*k,v)
def run(token,*args):
 global executions
 h.null_hits.clear();ret=h.call(find(token),*args)&0xffffffff;executions+=1;assert not h.null_hits,(token,h.null_hits)
 assert all(any(t in n for t in ('GetJobDataEi','_sprintf','SetMemberEquipStatusER13MEMBER_STATUS','SoundCtrlClass9ReserveSEEi')) for n,_ in h.calls),h.calls
 return ret
def emit(tag,p,out):rows.append(tag+' '+' '.join(map(str,[*flatten(p),*out,len(events),*[v for e in events for v in e]])));counts[tag]=counts.get(tag,0)+1
for i in range(512):
 p=profile(i);base(p);can=run('MenuClass17IsEquipTakeOffAllEi',menu,p[1][0][0]);ret=run('MenuClass15EquipTakeOffAllEi',menu,p[0][2])
 emit('R',p,[can,ret,fnv(h.read(member,2*0x4c4)),fnv(h.read(game+0x21734,0x3c00))])
 coverage['remove_success' if ret==0 else 'remove_refused']+=1
 coverage['remove_alias_refresh']+=int(any(e[0]==1 and e[1]==1 for e in events))
for i in range(512):
 p=profile(i);base(p);ret=run('MenuClass14SetEquipStrongEP13MEMBER_STATUS',menu,member)
 emit('O',p,[ret,fnv(h.read(member,2*0x4c4)),fnv(h.read(game+0x21734,0x3c00))])
 coverage['optimize_success' if ret else 'optimize_refused']+=1
 if i<4:coverage['original_two_hand_examples'].append(dict(profile=i,dominant=p[1][0][1],locks=p[1][0][2],final_hands=[h.r16(member+0x4e),h.r16(member+0x50)],final_hp=h.r32(member+0x118),final_mp=h.r32(member+0x11c)))
out=ROOT/'tests/fixtures/field_equipment_auto_arm.txt';out.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest=dict(profiles=counts,coverage=coverage,original_invocations=executions,null_hits=0,binary_sha256=sha(binary),source_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(out),strong_sort_flags=list(struct.unpack('<5I',h.read(0x319fa0,20))),seams=['GetJobData resolves the two allocated input job records; original party lookup, item lookup, sort, predicates, Equip, AddItem and integer refresh wrapper execute','Full equipment refresh uses prescribed stat responses plus explicit member equip masks/passive flags and item-granted flags; ordered member/HP/MP/slot inputs and complete member/bag outputs are compared','ReserveSE is an ordered reservation seam; debug prints recorded','No whole MenuClass/GameClass scratch, widget, full-refresh formula or GPU equivalence claimed'])
(ROOT/'reports/field-equipment-auto-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
