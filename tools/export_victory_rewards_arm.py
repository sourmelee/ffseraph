"""Native Win case1, AddMoney, AP eligibility and victory animation reset."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn import UC_HOOK_MEM_WRITE
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('BattleScaduleWin','IsMemberAddApEnable','GameClass8AddMoney','SetAnimeID','MATH_'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,jobs=h.alloc(0x50000),h.alloc(0x8bc8),h.alloc(4*0x98)
members=[h.alloc(0x4c4) for _ in range(13)];objects=[h.alloc(0x180) for _ in range(13)]
h.set_applet(game);h.w64(game+0x4ddd0,jobs)
actor=lambda i:battle+0x1a8+i*0x840
def fnv(raw):
 n=14695981039346656037
 for c in raw:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def image():
 raw=bytearray(h.read(battle,0x8bc8))
 for slot in range(13):
  for off in [8,0x648]:raw[0x1a8+slot*0x840+off:0x1a8+slot*0x840+off+8]=(slot+1).to_bytes(8,'little')
 return fnv(raw)
poses=[]
def write_hook(uc,access,address,size,value,_):
 if address in [o+0xf4 for o in objects]:poses.append((objects.index(address-0xf4),value))
h.uc.hook_add(UC_HOOK_MEM_WRITE,write_hook)
rng=random.Random(20261021);rows=['SERAPH_VICTORY_REWARDS_ARM_V1'];edges=[-2147483648,-2147483647,-1000,-101,-100,-1,0,1,99,100,101,1000,2147483647];fades=0;pose_count=0;executions=0
def job_rows():
 h.write(jobs,bytes(4*0x98))
 for j in range(4):
  flags=rng.choice([0,1,3,128,255]);costs=[rng.choice([-32768,-1,0,1,50,32767]) for _ in range(20)]
  h.w8(jobs+j*0x98+0x91,flags)
  for level,cost in enumerate(costs):h.w16(jobs+j*0x98+0x2c+2*level,cost)
  rows.append('j '+' '.join(map(str,[j,flags,*costs])))
for case in range(512):
 h.write(battle,bytes(0x8bc8));h.w32(game+0x21730,case%2)
 cash=[rng.choice(edges+[99999998,99999999]),rng.choice(edges+[99999998,99999999])]
 for i,c in enumerate(cash):h.w32(game+0x21488+4*i,c)
 active=case%15-1;live=case%2;flags=rng.getrandbits(32);pending=rng.getrandbits(32);exp=rng.choice(edges+[36]);gil=rng.choice(edges+[8,99999999]);ap=rng.choice(edges+[4]);drops=case%3-1
 rows.append('V '+' '.join(map(str,[case,active,live,flags,pending,exp,gil,ap,drops,case%2,*cash])))
 h.w32(h.syms['g_ActivePartyCount'],active);h.w32(battle+0x6dfc,3);h.w32(battle+0x6e00,1);h.w32(battle+0x6e04,0x12345678);h.w32(battle+0x6e08,0x87654321);h.w8(battle+0x6e7b,live)
 for off,n in [(0x7dec,flags),(0x7df4,pending),(0x7e04,exp),(0x7e08,gil),(0x7e0c,ap),(0x7e2c,drops),(0xa8,0xabcdffe0)]:h.w32(battle+off,n)
 for off in range(0x7e18,0x7e2c,4):h.w32(battle+off,0xcafefeed)
 job_rows()
 for slot in range(13):
  present=rng.randrange(2);side=rng.choice([-1,0,0,1,2]);status=rng.choice([0,1,0x40,0x80,0xc0,0x400]);state=rng.choice([0,0,0x400,0x800,0xc00]);job=rng.randrange(4);level=rng.randrange(21);cap=rng.choice([0,1,19,20,21,127,128,255]);mods=[rng.choice(edges) for _ in range(5)];flip=rng.getrandbits(32)
  rows.append('a '+' '.join(map(str,[slot,present,side,status,state,job,level,cap,*mods,flip])))
  a=actor(slot);h.w8(a,present);h.w32(a+4,slot);h.w32(a+0x14,side);h.w32(a+0xb4,status);h.w32(a+0xb8,state);h.w64(a+8,members[slot]);h.w64(a+0x648,objects[slot])
  h.write(members[slot],bytes(0x4c4));h.w8(members[slot]+0x34,job);h.w8(members[slot]+0xc4+job,level);h.w8(members[slot]+0xd8+job,cap)
  for i,n in enumerate(mods):h.w32(members[slot]+0x160+4*i,n)
  h.write(objects[slot],bytes([0x5a])*0x180);h.w32(objects[slot]+0x40,flip);h.w32(objects[slot]+0xf4,99);h.write(objects[slot]+0xf8,struct.pack('<f',7.25))
 before_game=h.read(game,0x50000);before_members=[h.read(m,0x4c4) for m in members];before_jobs=h.read(jobs,4*0x98);before_objects=[h.read(o,0x180) for o in objects];poses=[]
 h.call(find('BattleScaduleWinEv'),battle);executions+=1
 assert not h.calls and not h.null_hits,(case,h.calls,h.null_hits)
 raw=bytearray(h.read(game,0x50000));raw[0x21488:0x21490]=before_game[0x21488:0x21490];assert raw==before_game
 assert [h.read(m,0x4c4) for m in members]==before_members and h.read(jobs,4*0x98)==before_jobs
 for slot,o in enumerate(objects):
  raw=bytearray(h.read(o,0x180))
  rows.append(f'o {slot} {h.r32(o+0x40)} {h.r32(o+0xf4,signed=True)} {h.r32(o+0xf8)}')
  for off in [0x40,0xf4,0xf8]:raw[off:off+4]=before_objects[slot][off:off+4]
  assert raw==before_objects[slot]
 for slot,seq in poses:rows.append(f'p {slot} {seq}');pose_count+=1
 fades+=h.r32(battle+0x6e00)==300
 rows.append(f'R {image()} {h.r32(game+0x21488,signed=True)} {h.r32(game+0x2148c,signed=True)}')
for case in range(512):
 rows.append(f'A {case}');job_rows();job=case%4;level=case%21;cap=rng.choice([0,1,19,20,21,127,128,255]);m=members[0]
 h.write(m,bytes(0x4c4));h.w8(m+0x34,job);h.w8(m+0xc4+job,level);h.w8(m+0xd8+job,cap);before=h.read(m,0x4c4)
 ret=h.call(find('IsMemberAddApEnableER13MEMBER_STATUS'),game,m);executions+=1
 assert not h.calls and not h.null_hits and before==h.read(m,0x4c4)
 rows.append(f'e {job} {level} {cap} {ret&1}')
fixture=ROOT/'tests/fixtures/victory_rewards_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),reward_cases=512,ap_cases=512,original_executions=executions,pose_writes=pose_count,no_reward_fades=fades,null_hits=0,prescribed_services=[],scope='Full native Win case1 with native AddMoney, IsMemberAddApEnable, SetAnimeID and MATH helpers. Whole normalized BC, both wallets, ordered animation writes and flip/clock projections; all other Game/member/job/object bytes asserted unchanged. Signed32 wrap, signed level/cap bytes, absent/KO/off-field/side rules, divisor/min1, AP gating and no-reward fade. AP levels0..20 only; negative job-image aliases excluded. No RNG or outcomes prescribed. EXP/AP distribution and result UI excluded.')
(ROOT/'reports/victory-rewards-arm.json').write_bytes((json.dumps(report,indent=2)+'\n').encode());print('Native calls',executions,'poses',pose_count,'no-reward fades',fades,'stubs',len(h.calls),'NULL',len(h.null_hits))
