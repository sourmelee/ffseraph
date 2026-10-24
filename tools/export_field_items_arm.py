"""Original ARM item eligibility, list extents and complete persistent use effects.

Only refresh/model allocation, ordered sound requests and raw GetRand are seams.
Expected images and return values come from the original binary, never a PC model.
"""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('MenuClass10ItemEffect','MenuClass8UseMagic','MenuClass12IsItemSelect','MenuClass23CalcItemListSelectCount','GameClass11AddHitPoint','GameClass13AddMagicPoint','GameClass14AddMaxHitPoint','GameClass16AddMaxMagicPoint','GameClass23SetPartyMemberJobStatus','GameClass20GetPartyMemberIDList','GameClass16GetPartyMemberID','GameClass18GetPartyMemberData','GameClass10GetMgcData','GameClass11GetItemData','GameClass7AddItem','GameClass4Rand','GameClass20SetMemberEquipStatusEi','BattleClass19CalcTargetDivDamage','MATH_','ParamLimitAdjust'),null_guard=True)
find=lambda t:next(n for n in h.fstarts.values() if t in n)
game=h.alloc(0x60000);magic=h.alloc(0x58*2);menu=game+0x34460;h.set_applet(game)
item=game+0x25380+0x60;members=game+0x1a180;counts=game+0x21734;slots=game+0x23534
rng=random.Random(20261024);rows=['SERAPH_FIELD_ITEMS_ARM_V1'];executions=0;sounds=[];refresh=[];models=[]
def fnv(b):
 n=14695981039346656037
 for c in b:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def run(t,*args):
 global executions
 h.null_hits.clear();value=h.call(find(t),*args);executions+=1
 assert not h.null_hits,(t,h.null_hits)
 return value
def model(a):models.append(a[3]-11);return 0
def equip(a):refresh.append((0,(a[1]-members)//0x4c4));return 0
def job(a):refresh.append((1,(a[1]-members)//0x4c4));return 0
h.retval[find('SetMemberEquipStatusER')]=equip
h.retval[find('SetJobStatusER')]=job
h.retval[find('ReadPlayerJobModelER')]=model
h.retval[find('ReserveSEEi')]=lambda a:sounds.append((a[1],0)) or 0
h.retval[find('ReserveSE2Ei')]=lambda a:sounds.append((a[1],1)) or 0
save=0
h.retval[find('IsSaveEnabledEv')]=lambda a:save
allowed={find(t) for t in ['SetMemberEquipStatusER','SetJobStatusER','ReadPlayerJobModelER','ReserveSEEi','ReserveSE2Ei','IsSaveEnabledEv','MtxAnmCtrl10SetAnimeIDEi']}
h.retval[find('MtxAnmCtrl10SetAnimeIDEi')]=0
def check_calls():assert all(n in allowed or 'GetRand' in n for n,_ in h.calls),h.calls
def base():
 h.write(game,bytes(0x60000));h.write(magic,bytes(0xb0));h.w64(game+0x25338,counts);h.w64(game+0x25340,slots);h.w64(game+0x343c0,magic);h.w32(game+0x343e0,2);h.w32(game+0x21424,0)
for case in range(512):
 base();typ=rng.choice([0,1,14,15,16,23,24,25]);flags=rng.randrange(64);no=rng.randrange(2);sf=rng.randrange(2);save=rng.randrange(2)
 h.w32(slots,1);h.w8(item+0x10,typ);h.w16(item+0x20,flags);h.w8(game+0x42d01,no);h.w8(menu+0x1d,sf*4)
 ret=run('IsItemSelectEi',menu,0)&1;check_calls();rows.append('S '+' '.join(map(str,[typ,flags,no,sf,save,ret])))
for case in range(512):
 base();ids=[i if i==0 or rng.randrange(3) else -1 for i in range(8)];ids[7]=0 if case%5==0 else ids[7];target=rng.choice([-1,0,1,2,3,4,5,6,7,9]);all_=case%2;cat=[1,4,7,8][case%4];quantity=rng.choice([1,2,99]);uf=rng.choice([1,17,21]);bonus=rng.choice([-20,0,5,400]);spell=1 if case%13 else 0
 kind=rng.choice([0,1,2]);mode=2;formula=case%8;src=rng.choice([0,2]);power=rng.choice([0,1,25,100]);factor=rng.choice([0,1,2,10]);special=case%4;smode=case%3;mask=rng.choice([0,1,0x40,0x80,0xff,0x10,0x2030,0x8000]);mf=rng.choice([0,32])
 if case%32==0:ids[0]=-1;ids[1]=1;target=1;formula=6
 cfg=[target,all_,cat,quantity,uf,bonus,spell,kind,mode,formula,src,power,factor,special,smode,mask,mf]
 h.w32(menu+0x30,target);h.w32(menu+0x2b4,all_);h.w32(menu+0x38,0);h.w32(counts+4,quantity);h.w32(slots,1);h.w8(item+0x10,24);h.w8(item+0x18,cat);h.w16(item+0x20,uf);h.w16(item+0x38,bonus);h.w16(item+0x1c,spell)
 for off,val in [(0x22,kind),(0x24,mode),(0x28,formula),(0x26,src),(0x2a,power),(0x2c,factor),(0x34,special),(0x40,mask)]:h.w16(magic+0x58+off,val)
 h.w8(magic+0x58+0x3e,smode);h.w8(magic+0x58+0x42,mf)
 fields=[]
 for p in range(8):
  h.w32(game+0x21428+4*p,ids[p]);m=members+p*0x4c4;maxhp=rng.choice([1,15,16,38,9999]);maxmp=rng.choice([0,1,25,999]);hp=rng.choice([0,maxhp//2,maxhp]);mp=rng.choice([0,maxmp//2,maxmp]);status=rng.choice([0,1,0x40,0x80,0xc1,0x10,0x8000]);level=rng.randrange(99);mind=rng.choice([0,30,99,100,101,255]);int_=rng.choice([0,30,99,100,101,255]);hb=rng.randrange(50);mb=rng.randrange(50)
  values=[hp,mp,status,maxhp,maxmp,level,mind,int_,hb,mb];fields+=values
  for off,val in zip([0x118,0x11c,0x120,0x1f0,0x1f4,0x114,0x208,0x204,0x3c,0x3e],values):
   (h.w8 if off==0x114 else h.w16 if off in (0x3c,0x3e) else h.w32)(m+off,val)
 draws=[rng.getrandbits(32) for _ in range(64)];used=h.rand_sequence(draws);sounds=[];refresh=[];models=[]
 ret=run('ItemEffectEP',menu,item,target,1)&1;check_calls()
 rows.append('E '+' '.join(map(str,[case,*cfg,*ids,*fields,*draws])))
 rows.append('e '+' '.join(map(str,[ret,len(used),fnv(h.read(members,8*0x4c4)),fnv(h.read(counts,0xa00)),fnv(h.read(slots,0xa00)),len(sounds),*[x for a in sounds for x in a],len(refresh),*[x for a in refresh for x in a],len(models),*models])))
for case in range(128):
 base();last=rng.randrange(640);cursor=rng.randrange(640);h.w32(slots+last*4,1);h.w32(menu+0x28,cursor);run('CalcItemListSelectCountEv',menu);check_calls();rows.append('L '+' '.join(map(str,[last,cursor,h.r32(menu+0x28),h.r32(menu+0x2c8),h.r32(menu+0xbe8)])))
out=ROOT/'tests/fixtures/field_items_arm.txt';out.write_bytes(('\n'.join(rows)+'\n').encode())
(ROOT/'reports/field-items-arm.json').write_text(json.dumps({'binary':sha(binary),'harness':sha(helper),'fixture':sha(out),'eligibility_profiles':512,'effect_profiles':512,'list_profiles':128,'native_calls':executions,'null_accesses':0,'seams':['SetMemberEquipStatus callback: real chain tested separately','SetJobStatus callback: real chain tested separately','ReadPlayerJobModel allocation and SetAnimeID: model0 with explicit clock service; occupied positions checked','SE/SE2 ordered reservations','GetRand explicit raw words','IsSaveEnabled explicit field answer']},indent=2)+'\n',encoding='utf-8',newline='\n')
print('Native item fixture',sha(out),executions)
