"""Native Change, script actor fields/flags/animation, and palette fade evidence."""
from pathlib import Path
import sys,hashlib,json,random,struct
ROOT=Path(__file__).resolve().parents[1];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness,ARG_REGS
from elftools.elf.elffile import ELFFile
h=ArmHarness(str(binary),native=('ResetActionER6BTLACT','ResetChrActionER6BTLACT','SetPlayerBasePosER6BTLACT','BSC_GetParamValue','BSC_SetParamValue','BSC_GetValue','BSC_SetValue','BSC_GetFlag','BSC_SetFlag','BSC_GetStatus','PaletteCtrlClass','FromRGBA','MATH_','MtxAnmCtrl10SetAnimeID','BSC_SetEffect','SetUseWeaponParam','BSC_SetPaletteNormal','GetBuffToWord','GetBuffToLong'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,obj,code,texture=[h.alloc(n) for n in (0x50000,0x8bc8,0x300,64,0x80)]
h.set_applet(game);actor=battle+0x1a8+3*0x840;palette=game+0x180
with binary.open('rb') as f:
 s=ELFFile(f).get_section_by_name('.dynsym').get_symbol_by_name('_ZN9GameClass10_color_tblE')[0]
 assert s['st_size']==108
 colors=list(struct.unpack('<27I',h.read(s['st_value'],108)))
inc=ROOT/'src/battle_script_colors.inc';actual=[int(x.strip().removesuffix('U'),16) for x in inc.read_text().replace('\n','').split(',')]
assert colors==actual
rows=['SERAPH_COMMAND_ACTIONS_ARM_V1'];rng=random.Random(20261023);counts={};calls=[];executions=0
def f32(n):return struct.unpack('<I',struct.pack('<f',n))[0]
def fnv(raw):
 n=14695981039346656037
 for c in raw:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def run(token,*args):
 global executions
 h.null_hits.clear();v=h.call(find(token),*args);executions+=1
 assert not h.null_hits,(token,h.null_hits)
 return v
def emit(tag,values):rows.append(tag+' '+' '.join(map(str,values)));counts[tag]=counts.get(tag,0)+1
def base():
 h.write(battle,bytes(0x8bc8));h.w32(battle+0x81c0,0);h.w32(battle+0x81dc,3);h.w8(actor,1);h.w32(actor+4,3)
def moved(a):
 assert a[0]==battle and a[1]==actor and a[2]==3 and a[3]==0
 calls.append('move');return 1
h.retval[find('MoveBasePosER6BTLACTib')]=moved
for i in range(192):
 base();h.w32(game+8,i%3);status=rng.choice([0,0x40,0x80,0x400,0x1000]);state=rng.choice([0,0x400,0x800,0x20000,0x100000]);row=rng.choice([0,1,3,0xffffffff]);side=i%2;mark=i%2
 h.w32(actor+0xa0,row);h.w32(actor+0x14,side);h.w32(actor+0xb4,status);h.w32(actor+0xb8,state);h.w32(actor+0x63c,777)
 h.w32(actor+0x508,4);h.w32(actor+0x608,0);h.w8(actor+0x504,1);h.w8(actor+0x506,mark);h.w32(battle+0x6ce8,mark)
 h.w32(battle+0x8134,1)
 for j in range(13):h.w32(battle+0x8138+4*j,3 if j==0 else -1)
 calls=[];result=run('ChrActionExecEv',battle)
 assert all('MoveBasePosER6BTLACTib' in n for n,_ in h.calls),h.calls
 emit('C',[i%3,status,state,row,side,mark,result&1,len(calls),fnv(h.read(battle,0x8bc8))])
for key in [*range(0x1000,0x1020),*range(0x2000,0x2020),*range(0x3000,0x3020),0x8000,0x8001,0x8002,0x8003,0x8004,0,0x4000,0xffff]:
 for selected in (-1,3,13):
  base();h.w32(battle+0x81dc,selected);initial=[rng.getrandbits(32) for _ in range(3)]+[rng.randrange(256) for _ in range(4)]
  for off,n in zip((0xb8,0xbc,0xc0,0x62f,0x630,0x631,0x15c),initial):(h.w32 if off<0x100 else h.w8)(actor+off,n)
  before=run('BSC_GetFlagEii',battle,1,key);value=int(key%2==0);run('BSC_SetFlagEiib',battle,1,key,value);after=run('BSC_GetFlagEii',battle,1,key)
  emit('F',[selected,key,*initial,value,before,after,fnv(h.read(actor,0x840))])
for key in range(200,244):
 for selected in (-1,3,13):
  base();h.w32(battle+0x81dc,selected);values=[rng.getrandbits(32) for _ in range(44)];value=rng.choice([0,1,0xffffffff,0x80000000,rng.getrandbits(32)])
  for j,n in enumerate(values):h.w32(actor+0x1b0+4*j,n)
  before=run('BSC_GetValueEii',battle,2,key);run('BSC_SetParamValueEii',battle,key,value);after=run('BSC_GetValueEii',battle,2,key)
  emit('P',[selected,key,value,*values,before&0xffffffff,after&0xffffffff,fnv(h.read(actor,0x840))])
wait_calls=0
def wait_anim(a):
 global wait_calls
 assert a[0]==battle and a[1]==actor
 wait_calls+=1;h.w32(obj+0xf4,9);h.w32(obj+0xf8,0);return 0
h.retval[find('SetChrWaitAnimER6BTLACT')]=wait_anim
for sequence in (0,1,3,9,13,20,254,255):
 for reverse in (0,1,2,255):
  base();h.write(obj,bytes(0x300));h.w64(actor+0x648,obj);h.w32(obj+0xf4,55);h.w32(obj+0xf8,f32(7.5));h.w32(obj+0x40,6)
  h.write(code,bytes([0,0x15,sequence,reverse,2,1,255]));h.w64(battle+0x81b8,code);h.w32(battle+0x81e0,1);wait_calls=0
  run('BattleScriptExecEv',battle)
  assert all(n==find('SetChrWaitAnimER6BTLACT') for n,_ in h.calls),h.calls
  emit('A',[sequence,reverse,h.r32(obj+0xf4),h.r32(obj+0xf8),h.r32(obj+0x40),wait_calls,h.r32(battle+0x81e0),h.r32(battle+0x7df4),h.r32(battle+0x7df8)])
effect_obj=h.alloc(0x100);target_obj=h.alloc(0x100)
def played(a):
 args=[h.uc.reg_read(r) for r in ARG_REGS[:8]]
 assert args[0]==battle and args[3]==obj and args[4] in (obj,target_obj)
 calls.append([args[1],args[2]&0xffffffff,3,3 if args[4]==obj else 5,*[n&0xffffffff for n in args[5:8]]])
 return effect_obj
h.retval[find('EffectPlayEiiP10MtxObjCtrl')]=played
for mode in range(3):
 for hit in range(2):
  for kind in range(7):
   base();h.write(effect_obj,bytes(0x100));h.w32(actor+0x14,1);h.w32(actor+0x174,-1);h.w64(actor+0x648,obj);h.w8(actor+0x83c,kind%2)
   h.w64(battle+0x1a8+5*0x840+0x648,target_obj);h.w32(battle+0x1a8+5*0x840+0xbc,0x10)
   h.w32(battle+0x81e8,3);h.w32(battle+0x81ec,5);h.w32(battle+0x7e9c,2);h.w64(battle+0x7ea0,actor);h.w64(battle+0x7ea8,battle+0x1a8+5*0x840)
   variant=kind*31;priority=[0,7,127,128,255][kind%5];entry=82 if kind%2 else -1
   h.write(code,bytes([0,0x1b,mode,hit,kind])+struct.pack('>h',entry)+bytes([variant,priority,0x1c,255]));h.w64(battle+0x81b8,code);h.w32(battle+0x81e0,1);calls=[]
   run('BattleScriptExecEv',battle)
   assert all('EffectPlayEiiP10MtxObjCtrl' in n for n,_ in h.calls),h.calls
   emit('E',[mode,hit,kind,entry,variant,priority,h.r32(battle+0x81e0),h.r32(battle+0x7df4),h.r32(effect_obj+0x2c),len(calls),*[n for c in calls for n in c]])
def normal(a):
 assert a[0]==battle
 calls.append((a[1]-battle-0x1a8)//0x840);return battle
h.retval[find('SetStatusPalER6BTLACT')]=normal
for party in range(6):
 for mode in range(6):
  base();h.w32(h.syms['g_ActivePartyCount'],party);h.w32(battle+0x7e9c,2);h.w64(battle+0x7ea0,actor);h.w64(battle+0x7ea8,battle+0x1a8+5*0x840)
  h.write(code,bytes([0,0x17,mode,2,1,255]));h.w64(battle+0x81b8,code);h.w32(battle+0x81e0,1);calls=[];run('BattleScriptExecEv',battle)
  assert all('SetStatusPalER6BTLACT' in n for n,_ in h.calls),h.calls
  emit('N',[party,mode,h.r32(battle+0x81e0),h.r32(battle+0x7df4),len(calls),*calls])
texture_id=14;h.retval['_Z10GetTexturei']=lambda a:texture if a[0]==texture_id else 0
for initial in (0,0x80000):
 for action in range(3):
  base();h.w32(actor+0xb8,initial);h.w32(battle+0x81d0,100)
  calc=lambda n:bytes([8,3,0,0,0,1,0,0,0,0,0,n])
  packet=bytes([0,7,1,0x10,0x13,action,9,2,1,0,8,0,0,1,0,0,15])+calc(7)+bytes([0])+calc(9)+bytes([0])
  h.write(code,packet);h.w64(battle+0x81b8,code);h.w32(battle+0x81e0,1);run('BattleScriptExecEv',battle);assert not h.calls,h.calls
  emit('H',[initial,action,h.r32(actor+0xb8),h.r32(battle+0x87d0)])
retail_script=ROOT.parent/'Android/proper_obb/bsc.dat'
assert sha(retail_script)=='2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1'
script=h.alloc(retail_script.stat().st_size);h.write(script,retail_script.read_bytes())
h.retval[find('BSC_SetPaletteFadeEiiiib')]=battle
h.retval[find('GetEnemyDataEi')]=obj # Raw keys200..243 do not dereference this lookup.
for flag in (0,1):
 for count in range(4):
  base();h.w32(actor+0x14,1);h.w32(actor+0x174,-1);h.w64(actor+0x648,obj);h.w32(actor+0x1fc,count);h.w32(actor+0x200,999);h.w32(actor+0xb8,flag*0x80000)
  h.w32(battle+0x81d0,4);h.w32(battle+0x81d8,3);h.w32(battle+0x81e8,3);h.w32(battle+0x81ec,3);h.w64(battle+0x81b8,script);h.w32(battle+0x81e0,144777);calls=[];passes=0
  while h.r32(battle+0x81c0,signed=True)>=0:
   run('BattleScriptExecEv',battle);passes+=1
   assert passes<32
   assert all(any(t in n for t in ('EffectPlayEiiP10MtxObjCtrl','SetStatusPalER6BTLACT','BSC_SetPaletteFadeEiiiib','InitATBWaitER6BTLACT','GetEnemyDataEi')) for n,_ in h.calls),h.calls
   h.w32(battle+0x7df4,0);h.w32(battle+0x7df8,0)
  emit('S',[flag,count,h.r32(actor+0x1fc),h.r32(actor+0x200),h.r32(actor+0xb8),sum(isinstance(c,list) for c in calls),passes])
graphics=h.alloc(0x500)
for mode in (1,2):
 h.write(graphics,bytes(0x500));calls=[]
 h.retval['glBlendFunc']=lambda a:calls.append(a[:2]) or 0
 run('SetBlendModeEi',graphics,mode)
 assert len(calls)==1 and all(n in ('glEnable','glBlendFunc','glAlphaFunc') for n,_ in h.calls),h.calls
 emit('B',[mode,*calls[0]])
for profile in range(32):
 h.write(palette,bytes(0x11000));h.write(texture,bytes(0x80));h.w32(texture+4,1);run('SetOriginalPaletteEi',palette,texture_id)
 rgba=colors[profile%len(colors)];strength=[0,128,255][profile%3];duration=[0,1,3,20][profile%4];reverse=profile%2;delay=(profile//2)%3;valid=profile%5!=0
 h.w32(texture+4,int(valid));run('SetPaletteEventEiiiiibi',palette,texture_id,1,rgba,strength,duration,reverse,delay)
 for tick in range(25):
  emit('V',[profile,tick,rgba,strength,duration,reverse,delay,int(valid),h.read(palette+texture_id*0x88,0x88).hex(),h.read(texture+0x14,0x24).hex()])
  run('PaletteExecEv',palette)
  assert all(n=='_Z10GetTexturei' for n,_ in h.calls),h.calls
out=ROOT/'tests/fixtures/command_actions_arm.txt';out.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest={'profiles':counts,'original_top_level_executions':executions,'binary_sha256':sha(binary),'source_sha256':sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),'harness_sha256':sha(helper),'exporter_sha256':sha(Path(__file__)),'fixture_sha256':sha(out),'color_table_sha256':sha(inc),'original_color_table_entries':len(colors),'focus_program_sha256':sha(retail_script),'null_hits':0,
 'seams':['MoveBasePos recorded as3,false in whole ChrActionExec profiles; model movement separately covered by original movement contract/live route','SetChrWaitAnim prescribed sequence9 only for255 sentinel; existing live handler independently integrated','EffectPlay records all eight arguments and returns a real allocated effect; existing EFD owner independently integrated','SetStatusPal records group routing; existing status-palette owner independently integrated','Complete Focus probes clear waits between original VM calls; palette/effect/ATB callees recorded, not simulated timing','Raw200..243 getters make an unused GetEnemyData lookup returning real allocated storage; no lookup data is dereferenced','GetTexture resolves exact selected texture']}
(ROOT/'reports/command-actions-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
