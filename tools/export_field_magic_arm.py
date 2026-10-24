"""Original ARM command discovery, spell lists and field casting with MP costs."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py';binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('GameClass23CreateMemberMenuCommand','GameClass12MakeList_Mgc','GameClass17MakeListToCommand','GameClass9QuickSort','MenuClass8UseMagic','GameClass11AddHitPoint','GameClass13AddMagicPoint','GameClass16GetPartyMemberID','GameClass18GetPartyMemberData','GameClass20GetPartyMemberIDList','GameClass10GetMgcData','GameClass4Rand','GameClass20SetMemberEquipStatusEi','BattleClass19CalcTargetDivDamage','MATH_','CalcParamLimitAdjust'),null_guard=True)
find=lambda t:next(n for n in h.fstarts.values() if t in n)
game,magics,commands,abilities,cmdlist,cmdon=[h.alloc(n) for n in [0x60000,32*0x58,16*0x30,32*0x30,64,16]]
h.set_applet(game);member=game+0x1a180;menu=game+0x34460
rng=random.Random(20261024);rows=['SERAPH_FIELD_MAGIC_ARM_V1'];executions=0;known=0;teleport=0;sounds=[];refresh=[];models=[]
h.retval[find('IsMagicLearnER13MEMBER_STATUSi')]=lambda a:(known>>a[2])&1 if a[2]<32 else 0
h.retval[find('IsTeleportEnabledEv')]=lambda a:teleport
h.retval['memset']=lambda a:h.write(a[0],bytes([a[1]&255])*a[2]) or a[0]
h.retval[find('SetMemberEquipStatusER')]=lambda a:refresh.append((a[1]-member)//0x4c4) or 0
h.retval[find('ReadPlayerJobModelER')]=lambda a:models.append(a[3]-11) or 0
h.retval[find('MtxAnmCtrl10SetAnimeIDEi')]=0
h.retval[find('ReserveSEEi')]=lambda a:sounds.append((a[1],0)) or 0
h.retval[find('ReserveSE2Ei')]=lambda a:sounds.append((a[1],1)) or 0
allowed={find(t) for t in ['IsMagicLearnER13MEMBER_STATUSi','IsTeleportEnabledEv','SetMemberEquipStatusER','ReadPlayerJobModelER','MtxAnmCtrl10SetAnimeIDEi','ReserveSEEi','ReserveSE2Ei']}|{'memset'}
def run(t,*args):
 global executions
 h.null_hits.clear();ret=h.call(find(t),*args);executions+=1
 assert not h.null_hits,(t,h.null_hits)
 assert all(n in allowed or 'GetRand' in n for n,_ in h.calls),h.calls
 return ret
def fnv(raw):
 n=14695981039346656037
 for c in raw:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def base():
 for a,n in [(game,0x60000),(magics,32*0x58),(commands,16*0x30),(abilities,32*0x30),(cmdlist,64),(cmdon,16)]:h.write(a,bytes(n))
 for off,ptr in [(0x343c0,magics),(0x343e8,commands),(0x34410,abilities),(0x34440,cmdlist),(0x34438,cmdon),(0x25338,game+0x21734),(0x25340,game+0x23534)]:h.w64(game+off,ptr)
 h.w32(game+0x343e0,32);h.w32(game+0x343e4,16);h.w32(game+0x34408,32)
for case in range(512):
 base();owner=case%2;side=rng.choice([0,1,2,3]);bag=case%2;mp=rng.choice([0,1,4,20,99]);status=rng.choice([0,1,8,0x20,0x40,0x80,0xc8]);cast=rng.getrandbits(32)
 own,alias,shared,abown,abalias,abshared=[rng.getrandbits(32) for _ in range(6)];known=(own if owner==0 else alias)|shared;native_field=case%3!=0;teleport=(case//2)%2;command=rng.randrange(16)
 fields=[owner,side,bag,mp,status,cast,own,alias,shared,abown,abalias,abshared,int(native_field),teleport,command]
 h.w8(member+0x30,owner);h.w8(member+0x32,side);h.w32(member+0x11c,mp);h.w32(member+0x120,status);h.w32(member+0x2b4,cast);h.w32(member+0x5c,own);h.w32(member+0x4c4+0x5c,alias);h.w32(member+0x9c,abown);h.w32(member+0x4c4+0x9c,abalias)
 h.w32(game+0x21730,bag);h.w32(game+0x21494+32*bag,shared);h.w32(game+0x214f4+16*bag,abshared);h.w32(game+0x175f8,3 if native_field else 4)
 innate=rng.randrange(5);slots=rng.randrange(7);inn=[rng.randrange(32) for _ in range(6)];eq=[rng.choice([-1,0,rng.randrange(1,32)]) for _ in range(6)]
 h.w16(member+0x2f4,innate);h.w16(member+0x302,slots)
 for i in range(6):h.w16(member+0x2f6+2*i,inn[i]);h.w16(member+0x304+2*i,eq[i])
 ab=[];cmd=[];spells=[]
 for i in range(32):
  cid=rng.randrange(16);on=rng.choice([0,1,0xffff]);hidden=rng.choice([0,0,4,8,12]);ab.extend([cid,on,hidden]);h.w8(abilities+i*0x30+0x16,cid);h.w16(abilities+i*0x30+0x18,on);h.w8(abilities+i*0x30+0x24,hidden)
 for i in range(16):
  cats=rng.choice([0,2,4,8,14,0x3fe,1<<rng.randrange(1,10)]);flags=rng.choice([0,1,3,5,7,15]);sm=rng.choice([0,1,2,3]);sort=rng.choice([0,1,2,3,255]);mode=rng.choice([0,4,0x2000,0x2004]);cmd.extend([cats,flags,sm,sort,mode]);p=commands+i*0x30;h.w32(p+0x20,cats);h.w8(p+0x2c,flags);h.w8(p+0x2a,sm);h.w8(p+0x2b,sort);h.w16(p+0x1e,mode)
 for i in range(32):
  cat=rng.randrange(1,10);level=rng.randrange(5);cost=rng.choice([0,1,4,20,100]);use=rng.randrange(2);smode=rng.choice([0,1,2]);mask=rng.choice([0,1,0x20,0x40,0x80]);special=rng.choice([0,0,1,7]);spells.extend([cat,level,cost,use,smode,mask,special]);p=magics+i*0x58;h.w8(p+0x10,cat);h.w8(p+0x11,level);h.w8(p+0x19,cost);h.w8(p+0x20,use);h.w8(p+0x3e,smode);h.w16(p+0x40,mask);h.w16(p+0x34,special)
 run('CreateMemberMenuCommandER',game,member);n=h.r32(game+0x34430);ids=[h.r32(cmdlist+4*i) for i in range(n)];enabled=list(h.read(cmdon,16))
 run('MakeList_MgcER',game,member,command,False);n2=h.r32(game+0x17654);columns=h.r32(game+0x17650)
 cells=[]
 for i in range(n2):cells.extend([h.r32(game+0x1766c+4*i),(h.r32(game+0x1856c+(i//32)*4)>>(i&31))&1,h.r16(game+0x1806c+2*i)])
 rows.append('L '+' '.join(map(str,[case,*fields,innate,slots,*inn,*eq,*ab,*cmd,*spells])))
 rows.append('l '+' '.join(map(str,[n,*ids,*enabled,n2,columns,*cells])))
for case in range(512):
 base();ids=[i if i==0 or rng.randrange(3) else -1 for i in range(8)];ids[7]=0 if case%5==0 else ids[7];caster=case%2;target=rng.randrange(8);all_=case%2;kind=rng.randrange(3);formula=case%8;src=rng.choice([0,2]);power=rng.choice([0,1,25,100]);factor=rng.choice([0,1,2,10]);special=case%4;smode=case%3;mask=rng.choice([0,1,0x40,0x80,0xff,0x10,0x2030,0x8000]);flags=rng.choice([0,32]);cost=rng.choice([0,1,4,20,99]);from_menu=(case//2)%2
 if case%32==0:ids[0]=-1;ids[1]=1;caster=0;formula=6
 if ids[caster]==-1:formula=6
 fields=[caster,target,all_,kind,formula,src,power,factor,special,smode,mask,flags,cost,from_menu]
 for off,value in [(0x38,caster),(0x30,target),(0x2b4,all_)]:h.w32(menu+off,value)
 for off,value in [(0x22,kind),(0x24,2),(0x28,formula),(0x26,src),(0x2a,power),(0x2c,factor),(0x34,special),(0x40,mask)]:h.w16(magics+0x58+off,value)
 h.w8(magics+0x58+0x3e,smode);h.w8(magics+0x58+0x42,flags);h.w8(magics+0x58+0x19,cost);members=[]
 for p in range(8):
  h.w32(game+0x21428+4*p,ids[p]);m=member+p*0x4c4;maxhp=rng.choice([1,15,16,38,9999]);maxmp=rng.choice([0,1,25,999]);values=[rng.choice([0,maxhp//2,maxhp]),rng.choice([0,maxmp//2,maxmp]),rng.choice([0,1,0x40,0x80,0xc1,0x10,0x8000]),maxhp,maxmp,rng.randrange(99),rng.choice([0,30,99,100,101,255]),rng.choice([0,30,99,100,101,255])];members+=values
  for off,value in zip([0x118,0x11c,0x120,0x1f0,0x1f4,0x114,0x208,0x204],values):(h.w8 if off==0x114 else h.w32)(m+off,value)
 draws=[rng.getrandbits(32) for _ in range(64)];used=h.rand_sequence(draws);sounds=[];refresh=[];models=[];result=run('UseMagicEib',menu,1,from_menu)&1
 rows.append('E '+' '.join(map(str,[case,*fields,*ids,*members,*draws])))
 rows.append('e '+' '.join(map(str,[result,len(used),fnv(h.read(member,8*0x4c4)),len(sounds),*[x for a in sounds for x in a],len(refresh),*refresh,len(models),*models])))
out=ROOT/'tests/fixtures/field_magic_arm.txt';out.write_bytes(('\n'.join(rows)+'\n').encode())
(ROOT/'reports/field-magic-arm.json').write_text(json.dumps(dict(binary=sha(binary),harness=sha(helper),fixture=sha(out),command_profiles=512,list_profiles=512,effect_profiles=512,native_invocations=executions,null_accesses=0,seams=['IsMagicLearn: explicit resolved personal/shared bitmap; production uses existing recursive resolver','IsTeleportEnabled: explicit field answer; production retains unowned Teleport refusal','memset: exact byte fill','Equipment refresh and model allocation/clock: recorded isolated services; production uses real owners','SE/SE2 ordered requests and raw GetRand sequence'],scope='Native command order/enables, spell list visible IDs/icons/selectable flags/columns, full eight-member cast images and ordered services. Not the full scratch/whole MenuFunc or GPU image.'),indent=2)+'\n',encoding='utf-8',newline='\n')
print('Native field Magic fixture',sha(out),executions)
