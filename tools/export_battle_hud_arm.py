"""Pinned native party/target/status/gauge and enemy panel drawing traces."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness,ARG_REGS
from unicorn.arm64_const import UC_ARM64_REG_S0,UC_ARM64_REG_S1
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
source=ROOT.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(source)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
h=ArmHarness(str(binary),native=('DrawPlayerParamWindow','DrawPlayerMagicStatusIcon','DrawPlayerErrorStatus2Msg','DrawEnemyParamWindow','CalcEnemyGroup','MATH_'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,gfx,buffer=[h.alloc(n) for n in (0x50000,0x8bc8,0x600,256)]
h.set_applet(game)
strings={}
def string(s):
 if s not in strings:
  strings[s]=h.alloc(len(s)+1);h.write(strings[s],s.encode()+b'\0')
 return strings[s]
def cstr(p):return h.read(p,128).split(b'\0')[0].decode()
def signed(n):return (n&0xffffffff) if (n&0xffffffff)<0x80000000 else (n&0xffffffff)-0x100000000
def regs():return [h.uc.reg_read(r) for r in ARG_REGS]
def real(r):return struct.unpack('<f',struct.pack('<I',h.uc.reg_read(r)))[0]
color=0xffffffff;events=[];allowed=set()
def bind(token,fn):
 for n in h.fstarts.values():
  if token in n:h.retval[n]=fn;allowed.add(n)
def emit(kind,rect,value=0,flags=0,text='',ink=None):
 events.append([kind,*rect,value,flags,color if ink is None else ink,text]);return 0
def window(a):
 r=regs();return emit(0,list(map(signed,r[2:6])),ink=0xffffffff)
def border(a):
 r=regs();return emit(1,list(map(signed,r[2:6])),signed(r[7]),ink=0xffffffff)
def set_color(a):
 global color
 color=(a[2] if a[1]==gfx else a[1])&0xffffffff;return 0
def draw_string(a):
 r=regs();i=2 if a[1]==gfx else 1
 return emit(2,[signed(r[i+1]),signed(r[i+2]),0,0],flags=signed(r[i+3]),text=cstr(r[i]))
def draw_icon(a):
 return emit(3,[int(real(UC_ARM64_REG_S0)),int(real(UC_ARM64_REG_S1)),0,0],signed(a[2]),9,ink=0xffffffff)
def draw_fill(a):
 r=regs();i=2 if a[1]==gfx else 1
 return emit(4,list(map(signed,r[i:i+4])))
def format_number(a):
 h.write(buffer,str(signed(a[2])).encode()+b'\0');return buffer
bind('GetColorEiiii',lambda a:((a[1]&255)<<24)|((a[2]&255)<<16)|((a[3]&255)<<8)|(a[4]&255))
bind('SetColorE',set_color);bind('DrawWindowE',window);bind('DrawBorderWindowE',border)
bind('DrawStringE',draw_string);bind('DrawIconE',draw_icon);bind('FillRectE',draw_fill)
bind('GetSystemMessageEi',lambda a:string('MSG'+str(a[1])))
bind('_sprintf',format_number)
# GetIconRect seam uses real sysanm.dat UV rectangles, checked against its hash.
anm=ROOT.parent/'Android/proper_obb/sysanm.dat';raw=anm.read_bytes()
base=struct.unpack_from('<I',raw,4)[0];frames=struct.unpack_from('<I',raw,base+4)[0]
rects={id:struct.unpack_from('<5H',raw,base+frames+10*id)[1:] for id in (0x88,0x89)}
def icon_rect(a):
 r=regs()
 for ptr,n in zip(r[2:6],rects[a[1]]):h.w32(ptr,n)
 return 0
bind('GetIconRectEi',icon_rect)
bind('CheckEnemyPositionEv',lambda a:0)
records={}
def enemy(a):
 id=signed(a[1])
 if id not in records:records[id]=h.alloc(0x50);h.w64(records[id],string('ENEMY'+str(id)))
 return records[id]
bind('GetEnemyDataEi',enemy)
bind('DrawValueStringE',lambda a:emit(2,[signed(a[2]),signed(a[3]),0,0],flags=signed(a[4]),text=str(signed(a[1]))))
offsets=[0,4,0x10,0x2c,0x30,0x38,0xb4,0xb8,0xbc,0x138,0x140,0x144,0x14c,0x1b0,0x1b4,0x1b8,0x1bc,0x1c0,0x1cc,0x1e0,0x220,0x224,0x408,0x40c,0x410,0x414]
rows=['SERAPH_BATTLE_HUD_ARM_V1'];rng=random.Random(20261023);profiles=0;calls=0
for mode in (0,1,2):
 for case in range(160):
  h.write(battle,bytes(0x8bc8));count=case%5+1;selected=rng.randrange(count);active=case%3!=0;clock=case%2;threshold=16;language=1+case%2
  h.w32(h.syms['g_ActivePartyCount'],count);h.w32(game+0xc,language)
  h.w8(battle+0x6e0d,active);h.w64(battle+0x6e20,battle+0x1a8+0x840*selected)
  h.w32(battle+0x7dbc,clock);h.w32(battle+0x7de0,threshold)
  for slot in range(8):h.write(game+0x1a180+slot*0x4c4,('NAME'+str(slot)).encode()+b'\0')
  values=[]
  for slot in range(count if mode<2 else 8):
   a=battle+0x1a8+0x840*(slot if mode<2 else slot+5)
   nums=[int(case%7!=0 or slot!=0),slot,slot,999,37+slot,12, rng.getrandbits(16),rng.getrandbits(24),rng.choice([0,0x80000,0x100000,0x200000,0x300000]),rng.choice([8,16,24]),rng.choice([16,32,48]),rng.choice([16,32,48]),rng.choice([16,32,48]),*[rng.choice([0,15,16,17,100]) for _ in range(5)],rng.choice([-4,0,1,3,4,8]),rng.choice([0,15,16,17]),rng.choice([0,1]),rng.getrandbits(8),rng.choice([-1,0,1,599,600,1200]),rng.choice([0,600]),rng.choice([0,5,10,20]),rng.choice([-1,0,10])]
   if mode==1 and case<32:nums[6]=1<<case;nums[7]=0
   elif mode==1 and case<64:nums[6]=0;nums[7]=1<<(case-32)
   if mode==2:nums[2]=rng.choice([1,2,3,4,5,6,7]);nums[7]=rng.choice([0,0x10000])
   values+=nums
   for off,n in zip(offsets,nums):h.w32(a+off,n)
  before=h.read(battle,0x8bc8);events=[];color=0xffffffff
  target=find('DrawEnemyParamWindowE' if mode==2 else 'DrawPlayerParamWindowTargetModeE' if mode else 'DrawPlayerParamWindowE')
  h.null_hits.clear();h.call(target,battle,gfx)
  assert not h.null_hits,h.null_hits
  assert all(n in allowed for n,_ in h.calls),[(n,a) for n,a in h.calls if n not in allowed]
  if mode<2:assert before==h.read(battle,0x8bc8),'Drawing changed the actor/BC image'
  rows.append('P '+' '.join(map(str,[mode,count,selected,int(active),clock,threshold,language,*values])))
  for event in events:rows.append('D '+' '.join(map(str,event[:-1]))+' '+json.dumps(event[-1]))
  rows.append('E');profiles+=1;calls+=len(h.calls)
error_icons=[]
for bit in range(32):
 h.write(battle,bytes(0x8bc8));h.w32(battle+0x1a8+0xb4,1<<bit);events=[]
 h.call(find('DrawPlayerErrorStatusIconE'),battle,gfx,battle+0x1a8,374,280)
 for event in events:error_icons.append([1<<bit,event[5],event[1]])
out=ROOT/'tests/fixtures/battle_hud_arm.txt';out.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest={'routine_profiles':profiles,'draw_commands':sum(r.startswith('D ') for r in rows),'recorded_callee_calls':calls,
 'original_binary_sha256':sha(binary),'original_source_sha256':sha(source),'harness_sha256':sha(helper),
 'sysanm_sha256':sha(anm),'native_routines':['DrawPlayerParamWindow','DrawPlayerParamWindowTargetMode','DrawPlayerMagicStatusIcon','DrawPlayerErrorStatus2Msg','DrawEnemyParamWindow','CalcEnemyGroup'],
 'seams':['font/string raster','DrawWindow/DrawBorderWindow desktop skin','GetIconRect supplied actual UVs','numeric formatter','GetSystemMessage/GetEnemyData text','CheckEnemyPosition (only its unrelated row writes)'],
 'fixture_sha256':sha(out),'gauge_rectangles':rects,
 'error_status_icons':error_icons}
(ROOT/'reports/battle-hud-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(manifest,indent=2))
