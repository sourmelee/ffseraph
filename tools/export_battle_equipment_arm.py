"""Original ARM64 equipment predicates, ordered swaps and pre-widget battle lists."""
from pathlib import Path
import sys,hashlib,json,random
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('MenuClass7IsEquip','MenuClass11IsPartEquip','MenuClass10IsBothHand','GameClass7AddItem','MATH_'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,jobs,lists=[h.alloc(n) for n in (0x50000,0x8bc8,0x98,0x6c0)]
h.set_applet(game);member=game+0x1a180;actor=battle+0x1a8;menu=game+0x34460
h.retval[find('GetJobDataEi')]=lambda a:jobs
h.retval['memset']=lambda a:h.write(a[0],bytes([a[1]&255])*a[2]) or a[0]
rows=['SERAPH_BATTLE_EQUIPMENT_ARM_V1'];counts={};executions=0;rng=random.Random(20261023)
def fnv(raw):
 n=14695981039346656037
 for c in raw:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def emit(tag,values):rows.append(tag+' '+' '.join(map(str,values)));counts[tag]=counts.get(tag,0)+1
def run(token,*args):
 global executions
 h.null_hits.clear();v=h.call(find(token),*args);executions+=1
 assert not h.null_hits,(token,h.null_hits)
 return v
def base(values):
 # part, chosen id, equip class, passive flags, locks, types, two hand ids,
 # then four (type, hand flags, job mask) item records.
 part,iid,cls,pas,locks,types,s0,s1,*items=values
 h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.write(jobs,bytes(0x98));h.write(lists,bytes(0x6c0))
 h.w64(game+0x25338,game+0x21734);h.w64(game+0x25340,game+0x23534)
 h.w8(jobs+0x1c,cls);h.w8(member+0x12c,pas);h.w32(member+0x58,locks);h.w32(member+0x128,types)
 h.w16(member+0x4e,s0);h.w16(member+0x50,s1)
 for k in range(4):
  it=game+0x25380+(k+1)*0x60;t,f,j=items[3*k:3*k+3];h.w8(it+0x10,t);h.w16(it+0x26,f);h.w32(it+0x5c,j)
 h.w64(battle+0x6e20,actor);h.w64(actor+8,member);h.w64(battle+0x6e50,lists)
def profile(i):
 vals=[rng.randrange(-1,6),rng.randrange(-1,6),rng.choice([0,1,2,30,31]),rng.randrange(8),rng.choice([0,0,0,1,2,4,31]),rng.choice([0,0x7fffff,0xffffffff,rng.getrandbits(24)]),rng.randrange(5),rng.randrange(5)]
 for k in range(4):vals.extend([rng.choice([0,1,2,8,14,15,16,17,19,20,22,23,24,25]),rng.randrange(8),rng.choice([0,0,2,4,0x80000000,rng.getrandbits(32)])])
 return vals
for i in range(1000):
 vals=profile(i);base(vals);part,iid=vals[:2]
 ret=run('MenuClass7IsEquipEiiib',menu,iid,part,0,i%2)&1
 # Part / BothHand's original valid caller range is the five actual parts.
 pp=part if 0<=part<5 else 0
 pr=run('MenuClass11IsPartEquipEii',menu,pp,0)&1;br=run('MenuClass10IsBothHandEii',menu,pp,0)&1
 emit('P',[*vals,i%2,ret,pp,pr,br])
for i in range(360):
 vals=profile(i);vals[0]=rng.randrange(5);vals[1]=rng.randrange(1,5);vals[2]=0;vals[3]=rng.choice([0,2,4,6]);vals[4]=rng.choice([0,0,0,1,2]);vals[5]=0xffffffff
 # Bias toward useful swaps and both failure stages, while retaining invalid types.
 vals[8:]=[1,rng.randrange(8),0,16,0,0,2,4,0,1,rng.randrange(8),0]
 base(vals);qty=[rng.choice([0,1,98,99]) for _ in range(4)]
 for k,q in enumerate(qty):h.w32(game+0x21734+4*(k+1),q);h.w32(game+0x23534+4*k,k+1 if q else 0)
 ret=run('MenuClass5EquipEiii',menu,vals[1],vals[0],0)&1
 assert all(any(t in n for t in ('GetJobDataEi','_sprintf')) for n,_ in h.calls),h.calls
 emit('S',[*vals,*qty,ret,h.r32(menu+0x2b4),fnv(h.read(member,0x4c4)),fnv(h.read(game+0x21734,0xa00)),fnv(h.read(game+0x23534,0xa00))])
class WidgetBoundary(Exception):pass
def stop(a):raise WidgetBoundary()
h.retval[find('MenuWidget8FinalizeEv')]=stop
for i in range(100):
 vals=profile(i);vals[0]=i%2;vals[1]=1;vals[2]=0;vals[5]=0xffffffff;vals[8:]=[1,4,0,16,0,0,2,5,0,23,0,0]
 base(vals);qty=[rng.choice([0,1,98,99]) for _ in range(4)]
 for k,q in enumerate(qty):h.w32(game+0x21734+4*(k+1),q);h.w32(game+0x23534+4*k,k+1 if q else 0)
 h.null_hits.clear()
 try:h.call(find('StartBattleMenuEquipChangeEib'),battle,vals[0]);raise AssertionError('Expected widget seam')
 except WidgetBoundary:pass
 assert not h.null_hits,h.null_hits
 executions+=1
 # Complete the independently native enable pass, with a real empty widget owner.
 run('CheckBattleMenuSkillEv',battle)
 n=h.r32(battle+0x6fc8)
 emit('L',[*vals,*qty,h.r32(battle+0x6e18),n,*[h.r32(battle+0x6fcc+4*k,signed=True) for k in range(n)],*[h.r8(battle+0x79cc+k) for k in range(n)]])
out=ROOT/'tests/fixtures/battle_equipment_arm.txt';out.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest={'profiles':counts,'original_invocations':executions,'null_hits':0,'binary_sha256':sha(binary),'source_sha256':sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),'harness_sha256':sha(helper),'exporter_sha256':sha(Path(__file__)),'fixture_sha256':sha(out),'seams':['GetJobData resolves the allocated job record; debug prints recorded','StartBattleMenuEquipChange executes through candidate construction, stops at first MenuWidget::Finalize; CheckBattleMenuSkill runs independently with allocated empty widget rows','No widget allocation or GPU equivalence claimed']}
(ROOT/'reports/battle-equipment-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
