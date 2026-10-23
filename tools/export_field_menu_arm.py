"""Pinned original menu keyboard selection, party navigation and packed layouts."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_X5,UC_ARM64_REG_X6
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('MenuSelectFunc','GetNextMemberPos','GetPartyMemberID','GetLayoutDataParam','GetUserMemberString','GetLvParam','StatusFunc','SelectMember','GetMemberNum','CalcViewAtc'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,menu,layout=[h.alloc(n) for n in [0x50000,0xc70,0x2000]]
h.set_applet(game)
raw=(ROOT.parent/'Android/proper_obb/layout.dat').read_bytes()
assert sha(ROOT.parent/'Android/proper_obb/layout.dat')=='3164765b9f35208a134142cdafb0da81083bd36ff97846d68479205202789cd8'
h.write(layout,raw)
# GetLayoutDataParam reads GameClass's actual layout data pointer.
source=(ROOT.parent/'Decomp/Functions/libjniproxy_c.c').read_text(errors='replace')
assert sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c')=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
h.w64(game+0x4de60,layout)
def fnv(raw):
 n=14695981039346656037
 for b in raw:n=((n^b)*1099511628211)&0xffffffffffffffff
 return n
def menu_hash():
 raw=bytearray(h.read(menu,0xc70))
 for off in [0,4,8,0x18]:raw[off:off+4]=bytes(4)
 return fnv(raw)
rows=['SERAPH_FIELD_MENU_ARM_V1'];rng=random.Random(20261023)
keys=[0,0x100000,0x400000,0x20000,0x80000,0x10000,0x40000,0x100000|0x400000]
sound=[];trigger=repeat=0
h.retval[find('KeyTriggerEi')]=lambda a:bool(trigger&a[1])
h.retval[find('KeyRepeatEi')]=lambda a:bool(repeat&a[1])
h.retval[find('ReserveSEEi')]=lambda a:sound.append(a[1]) or 0
allowed={find('KeyTriggerEi'),find('KeyRepeatEi'),find('ReserveSEEi'),find('ReserveSoftEii'),find('ResetWidgetEbb')}
for case in range(256):
 ids=[rng.choice([-1,i]) for i in range(8)];ids[0]=0
 for i,id in enumerate(ids):h.w32(game+0x21428+i*4,id)
 h.w32(game+0x21424,0);h.write(menu,bytes(0xc70));focus=case%2;selected=5;slot=rng.choice([i for i,id in enumerate(ids) if id!=-1]);trigger=keys[(case//2)%len(keys)];repeat=trigger;mask=0xffffffff if case%3 else 0xffffffbf
 for off,value in [(0x1c,mask),(0x20,selected),(0x38,slot),(0x40,focus)]:h.w32(menu+off,value)
 sound=[];result=h.call(find('MenuSelectFuncEv'),menu)
 assert not h.null_hits,h.null_hits
 assert all(n in allowed for n,_ in h.calls),h.calls
 rows.append('M '+' '.join(map(str,[case,focus,selected,slot,mask,trigger,repeat,*ids,result,len(sound),*sound])))
 rows.append('m '+' '.join(str(h.r32(menu+off)) for off in [0x14,0x20,0x38,0x40])+' '+str(menu_hash()))
refresh=[]
h.retval[find('SetMemberEquipStatusEi')]=lambda a:refresh.append(a[1]) or 0
h.retval[find('CalcPlayerIconTapIndexEv')]=-1
status_allowed=allowed|{find(token) for token in ['MoveSlideEv','SetMemberEquipStatusEi','CalcPlayerIconTapIndexEv','ChangeCurrentMemberEi']}
for case in range(256):
 ids=[rng.choice([-1,i]) for i in range(8)];ids[0]=0
 for i,id in enumerate(ids):h.w32(game+0x21428+i*4,id)
 for i in range(8):
  m=game+0x1a180+0x4c4*i;h.write(m,bytes(0x4c4));h.w8(m+0x114,i)
  for j in range(13):h.w32(m+0x1f0+4*j,100*i+j)
 h.w32(h.syms['g_ActivePartyCount'],5)
 h.write(menu,bytes(0xc70));slot=rng.choice([i for i,id in enumerate(ids) if id!=-1]);page=case%2;trigger=keys[case%len(keys)];repeat=[0,0x82,0x208][case%3]
 h.w32(menu+0x10,6);h.w32(menu+0x14,6);h.w32(menu+0x38,slot);h.w32(menu+0x3ec,page)
 sound=[];refresh=[];h.call(find('StatusFuncEv'),menu)
 assert not h.null_hits and all(n in status_allowed for n,_ in h.calls),h.calls
 rows.append('S '+' '.join(map(str,[case,slot,page,trigger,repeat,*ids,len(sound),*sound,len(refresh),*refresh])))
 rows.append('s '+' '.join(str(h.r32(menu+off)) for off in [0x14,0x38,0x3ec,*range(0x308,0x370,4)])+' '+str(menu_hash()))
for case in range(256):
 ids=[rng.choice([-1,i]) for i in range(8)];start=rng.randrange(-1,9);direction=rng.choice([-1,1])
 for i,id in enumerate(ids):h.w32(game+0x21428+i*4,id)
 result=h.call(find('GetNextMemberPosEii'),game,start,direction)
 assert not h.calls and not h.null_hits
 rows.append('N '+' '.join(map(str,[start,direction,*ids,result])))
for id in range(int.from_bytes(raw[:2],"big")):
 values=[h.call(find('GetLayoutDataParamEii'),game,id,param)&0xffffffff for param in [0,1,2,3,6,7,8]]
 assert not h.calls and not h.null_hits
 rows.append('L '+' '.join(map(str,[id,*values])))
# Native GetUserMemberString: only the final numeric formatter is a service seam.
member,jobdata,levels,messages,buffer=[h.alloc(n) for n in [0x4c4,0x98,2+99*9,0x1000,256]]
h.w64(game+0x4e040,member);h.w64(game+0x4ddd0,jobdata);h.w64(game+0x213f8,levels);h.w64(game+0x4de00,messages)
strings={}
def string(value):
 if value not in strings:
  strings[value]=h.alloc(len(value)+1);h.write(strings[value],value.encode()+b'\0')
 return strings[value]
for i in range(256):h.w64(messages+8*i,string('MSG'+str(i)))
def formatter(a):
 value=a[2]&0xffffffff
 if value&0x80000000:value-=0x100000000
 h.write(buffer,str(value).encode()+b'\0');return buffer
sprintf=find('_sprintf')
h.retval[sprintf]=formatter
for i in range(99):h.write(levels+7+9*i,struct.pack('>i',i*i*100))
for case in range(256):
 h.write(member,bytes(0x4c4));h.write(jobdata,bytes(0x98));h.w64(jobdata,string('JOB'));h.write(member,b'NAME\0')
 flags=case%2;level=rng.choice([-1,0,1,50,97,98]);jl=rng.choice([0,1,10,19,20]);cap=20;ap=rng.randrange(100)
 h.w8(member+0x114,level);h.w8(member+0xc4,jl);h.w8(member+0xd8,cap);h.w16(member+0xec,ap);h.w8(jobdata+0x91,flags)
 for i in range(20):h.w16(jobdata+0x2c+2*i,100+i)
 numbers=[rng.choice([0,1,100,9999,0x7fffffff,0x80000000,0xffffffff]) for _ in range(18)]
 offsets=[0x38,0x118,0x11c,0xc0,*range(0x1f0,0x224,4),0x224]
 for off,n in zip(offsets,numbers):h.w32(member+off,n)
 rows.append('U '+' '.join(map(str,[case,flags,level,jl,cap,ap,*numbers])))
 for kind in [0,1,2,3,4,5,6,7,8,9,15,16,*range(19,34),35]:
  before=h.read(member,0x4c4)
  ptr=h.call(find('GetUserMemberStringEi'),game,kind)
  assert h.read(member,0x4c4)==before
  value=h.read(ptr,128).split(b'\0')[0].decode()
  assert not h.null_hits and all(n==sprintf for n,_ in h.calls),h.calls
  rows.append('u '+str(kind)+' '+json.dumps(value))
controller,data,textures,gfx=[h.alloc(n) for n in [0xf0,0x48,32,0x600]]
h.w64(game+0x4de50,controller);h.w64(game+0x4de58,data);h.w64(controller+0x28,textures)
icons=[]
def draw_icon(a):
 x,y,z=struct.unpack('<3f',h.read(a[4],12));assert h.uc.reg_read(UC_ARM64_REG_X5)==9 and h.uc.reg_read(UC_ARM64_REG_X6)==0
 icons.append((a[3],int(x),int(y)));return 0
uv_names={n for n in h.fstarts.values() if 'MtxAnmData10DrawUVData' in n}
for name in uv_names:h.retval[name]=draw_icon
for case in range(256):
 mask=rng.getrandbits(32);x=rng.randrange(-300,641);y=rng.randrange(-100,385);icons=[]
 h.call(find('DrawEquipIcon'),game,gfx,mask,x,y)
 assert not h.null_hits and all(n in uv_names for n,_ in h.calls),h.calls
 rows.append('I '+' '.join(map(str,[mask,x,y,len(icons),*[value for icon in icons for value in icon]])))
out=ROOT/'tests/fixtures/field_menu_arm.txt' ;out.write_bytes(('\n'.join(rows)+'\n').encode())
(ROOT/'reports/field-menu-arm.json').write_text(json.dumps({'binary':sha(binary),'harness':sha(helper),'source':sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),'layout':sha(ROOT.parent/'Android/proper_obb/layout.dat'),'equipment_icon_cases':256,'status_cases':256,'menu_cases':256,'party_cases':256,'layout_cases':467,'member_cases':256,'fixture':sha(out),'seams':['KeyTrigger/KeyRepeat PC abstract input','ReserveSoft and ResetWidget Android UI','ReserveSE ordered service requests','SetMemberEquipStatus callback (existing native-verified equipment/passive chain)','MoveSlide and touch widgets disabled for keyboard input','Final numeric _sprintf formatter'],'native':['MenuSelectFunc','GetNextMemberPos','GetPartyMemberID/List','StatusFunc','SelectMember','CalcViewAtc','GetLayoutDataParam','GetUserMemberString','GetLvParam','DrawEquipIcon']},indent=2)+'\n',encoding='utf-8',newline='\n')
print('Exported native menu/party/layout/member-text cases',sha(out))
