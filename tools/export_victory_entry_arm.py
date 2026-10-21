"""Original CheckBattleEnd and BattleScaduleWin case0; synthetic native images."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_X5
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('CheckBattleEnd','EndBattleMenu','SetChrStatusNoDisp','BattleScaduleWin','MATH_'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,lists=h.alloc(0x50000),h.alloc(0x8bc8),h.alloc(6*0x120)
h.set_applet(game)
objects=[h.alloc(0x180) for _ in range(13)]
actor=lambda slot:battle+0x1a8+slot*0x840
s32=lambda n:struct.unpack('<i',struct.pack('<I',n&0xffffffff))[0]
def fnv(raw):
 n=14695981039346656037
 for c in raw:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def image():
 raw=bytearray(h.read(battle,0x8bc8))
 for off in [0x6e50,*[0x1a8+i*0x840+0x648 for i in range(13)]]:raw[off:off+8]=bytes(8)
 return fnv(raw)
rng=random.Random(20261021);rows=['SERAPH_VICTORY_ENTRY_ARM_V1'];calls=[];executions=0;totals={}
def release(args):
 assert args[0] in [lists+i*0x120 for i in range(6)]
 calls.append(('L',[(args[0]-lists)//0x120]));return 0
def bgm(args):
 assert args[0]==game+0xb0
 calls.append(('B',[s32(args[1]),args[2]]));return 0
def move(args):
 # MovePos does not read its this register; the original caller retains the
 # preceding return value there. Its BTLACT and all coordinate operands matter.
 assert args[1] in [actor(i) for i in range(13)]
 calls.append(('M',[(args[1]-actor(0))//0x840,s32(args[2]),s32(args[3]),s32(args[4]),s32(h.uc.reg_read(UC_ARM64_REG_X5))]));return 0
h.retval[find('JobsMenuListControl7Release')]=release
h.retval[find('SoundCtrlClass10ReserveBGM')]=bgm
h.retval[find('BattleClass7MovePos')]=move
for kind,count in [('E',512),('V',512)]:
 for case in range(count):
  h.write(battle,bytes(0x8bc8));calls=[];active=case%15-1
  h.w32(h.syms['g_ActivePartyCount'],active)
  phase=rng.choice([0,1,2,2,2,3,4]) if kind=='E' else 3
  menu=rng.randrange(2);flags=rng.getrandbits(32);live=rng.randrange(2);special=rng.choice([0,4,0xff]);battleflags=rng.choice([0,0x100,0x200]);wait=rng.choice([-2147483648,-1,0,1,9,10,11,2147483647]);pending=rng.getrandbits(32)
  values=[active,phase,menu,flags,live,special,battleflags,wait,pending]
  rows.append(kind+' '+str(case)+' '+' '.join(map(str,values)))
  for off,n in [(0x6dfc,phase),(0x6e00,0x87654321 if kind=='E' else 0),(0x6e04,0xfedcba98),(0x6e08,0x12345678),(0x6e14,0x4321),(0x6e28,17),(0x7dec,flags),(0x7dd4,special),(0x7de8,battleflags),(0x7df8,wait),(0x7df4,pending)]:h.w32(battle+off,n)
  h.w8(battle+0x6e0c,1);h.w8(battle+0x6e0d,menu);h.w8(battle+0x6e7b,live);h.w8(battle+0x7c4c,1);h.w64(battle+0x6e50,lists)
  # E profiles explicitly cover ongoing, victory, defeat, both absent and
  # non-party side values. Victory hides even absent/KO active party slots.
  mode=case%5
  for slot in range(13):
   present=rng.randrange(2);side=rng.choice([0,0,1,2,-1]);status=rng.choice([0,1,2,0x40,0x80,0xc0,0x400]);state=rng.choice([0,0,0x400,0x800,0xc00]);result=rng.getrandbits(32);x,y=rng.randrange(-500,900),rng.randrange(-100,500);display=rng.randrange(256);effect=rng.randrange(256)
   if kind=='E':
    side=0 if slot<5 else rng.choice([1,2,-1])
    if mode==0 and slot in [0,5]:present,status=1,0
    if mode==1 and side!=0:status|=0x80
    if mode==1 and slot==0:present,status=1,0
    if mode==2 and side==0:status|=0x40
    if mode==3:present=0
   n=[slot,present,side,status,state,result,x,y,display,effect];rows.append('a '+' '.join(map(str,n)))
   a=actor(slot)
   for off,v in [(4,slot),(0x14,side),(0xb4,status),(0xb8,state),(0xbc,result),(0x63c,x),(0x640,y)]:h.w32(a+off,v)
   h.w8(a,present);h.w8(a+0x834,display);h.w8(a+0x505,effect)
   h.write(objects[slot],bytes(0x180));h.write(objects[slot]+0x1c,struct.pack('<3f',-999,-998,-997));h.w64(a+0x648,objects[slot])
  ret=h.call(find('CheckBattleEndEv' if kind=='E' else 'BattleScaduleWinEv'),battle);executions+=1
  wanted=[find('JobsMenuListControl7Release'),find('SoundCtrlClass10ReserveBGM'),find('BattleClass7MovePos')]
  assert all(name in wanted for name,args in h.calls),(kind,case,h.calls)
  assert not h.null_hits,(kind,case,h.null_hits)
  if kind=='V':
   for slot in range(13):
    vals=struct.unpack('<3f',h.read(objects[slot]+0x1c,12));rows.append('H '+str(slot)+' '+' '.join(map(str,map(int,vals))))
  for tag,n in calls:rows.append(tag+' '+' '.join(map(str,n)));totals[tag]=totals.get(tag,0)+1
  rows.append(f'R {ret if kind=="E" else -1} {image()}')
fixture=ROOT/'tests/fixtures/victory_entry_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),check_end_cases=512,victory_entry_cases=512,original_executions=executions,null_hits=0,service_calls=totals,prescribed_services=['Empty menu-list release: record index; existing independently verified desktop list ownership','ReserveBGM: record original id/restart; existing sound reservation owner','MovePos: record actor, target x/y, duration and end-animation; unused this register excluded; existing original presentation movement owner'],scope='Full normalized BC image and original return for CheckBattleEnd/EndBattleMenu/SetChrStatusNoDisp with null status effect. BattleScaduleWin case0 full normalized BC plus original BGM/MovePos calls and object home coordinates. Object movement itself remains covered by existing frozen presentation vectors. No gameplay/RNG outcomes prescribed. Reward phases, nonnull status-effect release, defeat execution and result UI excluded.')
(ROOT/'reports/victory-entry-arm.json').write_bytes((json.dumps(report,indent=2)+'\n').encode())
print('Native executions',executions,'service trace counts',totals,'NULL hits',len(h.null_hits))
