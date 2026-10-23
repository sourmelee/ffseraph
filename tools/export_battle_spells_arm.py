"""Original ARM64 spell costs, hit/heal math, poison clearing and list enables."""
from pathlib import Path
import sys,hashlib,json,random
ROOT=Path(__file__).resolve().parents[1];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('GameClass4RandEi','GetCharacterParam','CalcElementPoint','CalcRevisionDmg','GetMagicUseLostValue','MATH_'),null_guard=True)
find=lambda s:next(n for n in h.fstarts.values() if s in n)
game,battle,spell,lists,row=[h.alloc(n) for n in (0x50000,0x8bc8,0x58,0x6c0,0x18)]
h.set_applet(game);a=battle+0x1a8;t=a+5*0x840;member=game+0x1a180
h.retval[find('GetMgcDataEi')]=lambda args:spell
h.retval['memset']=lambda args:h.write(args[0],bytes([args[1]&255])*args[2]) or args[0]
rows=['SERAPH_BATTLE_SPELLS_ARM_V1'];counts={};executions=0;rng=random.Random(20261023)
def emit(tag,values):rows.append(tag+' '+' '.join(map(str,values)));counts[tag]=counts.get(tag,0)+1
def run(token,*args):
 global executions
 h.null_hits.clear();ret=h.s32(h.call(find(token),*args));executions+=1
 assert not h.null_hits,(token,h.null_hits)
 assert all(any(s in n for s in ('GetMgcData','GetRand','IsUseMagic','SetMessage','memset','IsMagicLearn')) for n,_ in h.calls),(token,h.calls)
 return ret
def base():
 h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.write(spell,bytes(0x58));h.write(lists,bytes(0x6c0))
 h.w8(a,1);h.w64(a+8,member);h.w32(a+0xa8,100);h.w32(a+0x150,100);h.w32(t+0x150,100);h.w32(t+0x14c,32)
 h.w32(a+0x46c,1);h.w32(a+0x468,1);h.w8(t,1);h.w32(t+4,5)
for i in range(320):
 base();values=[i%3,i%2,rng.randrange(5),rng.randrange(256),rng.choice([0,1,2,3,17]),rng.choice([-2147483648,-150,-100,-1,0,1,100,200,2147483647]),rng.randrange(-100,201),rng.choice([-100,0,100,2147483647])]
 present,side,typ,cost,cat,pct,reduce,catpct=values
 h.w8(a,present);h.w32(a+0x14,side);h.w8(spell+0x18,typ);h.w8(spell+0x19,cost);h.w8(spell+0x10,cat)
 for off,n in [(0x190,pct),(0x154,reduce),(0x194,catpct)]:h.w32(member+off,n)
 ret=run('GetMagicUseLostValue',battle,a,spell);emit('C',values+[ret])
for i in range(256):
 base();values=[i%2,(i//2)%2,rng.randrange(1,40),rng.randrange(100),rng.randrange(100),rng.randrange(100),rng.randrange(100),rng.randrange(100),rng.randrange(100),rng.choice([0,8,0x20,0x4000]),rng.choice([0,4,0x20,0x40,0x80]),rng.choice([0,0x100000]),rng.choice([0,1,4,8,0x10,0x20,0x100,0x400]),rng.randrange(8),rng.randrange(16),rng.randrange(16),rng.randrange(16),rng.randrange(16),rng.randrange(-100,101),rng.randrange(-100,101),rng.randrange(201),1+i%5,1+i%2,rng.getrandbits(32)]
 side,tside,lv,aint,amnd,tint,tmnd,md,ev,ast,tst,state,fl,el,weak,half,immune,absorb,catpct,rev,taken,n,formula,raw=values
 for addr,off,val in [(a,0x14,side),(t,0x14,tside),(a,0x28,lv),(a,0x44,aint),(a,0x48,amnd),(t,0x44,tint),(t,0x48,tmnd),(t,0x60,md),(t,0x64,ev),(a,0xb4,ast),(t,0xb4,tst),(t,0xb8,state),(t,0x70,weak),(t,0x74,half),(t,0x78,immune),(t,0x7c,absorb),(t,0x150,taken),(member,0x198,catpct),(member,0x188,rev)]:h.w32(addr+off,val)
 h.w8(spell+0x10,1);h.w8(spell+0x1a,100);h.w16(spell+0x28,formula);h.w16(spell+0x2a,20);h.w16(spell+0x24,2);h.w16(spell+0x42,fl);h.w8(spell+0x3d,el)
 h.w32(battle+0x7f08,n)
 for j in range(n):h.w64(battle+0x7f10+8*j,t)
 used=h.rand_sequence([raw]);hit=run('IsMagicHit',battle,a,t,False);emit('H',values+[hit,len(used)])
 used=h.rand_sequence([raw]);damage=run('CalcMagicDmgER',battle,a,t);emit('D',values+[damage,len(used),h.r32(a+0xb8),h.r32(a+0xc0),h.r32(t+0xbc)])
for i in range(64):
 base();status=rng.getrandbits(32);mask=i%4;h.w32(a+0xb4,status);h.w32(a+0xdc,mask);h.w32(a+0x1d8,991)
 run('ClsStatusER',battle,a);emit('P',[status,mask,h.r32(a+0xb4),h.r32(a+0x1d8)])
for i in range(256):
 base();status=rng.choice([0,8,0x20,0x28]);cat=rng.choice([1,2,17,19]);use=rng.choice([0,0x20,0x40,0x60]);typ=rng.randrange(5);mp=rng.randrange(12);cost=rng.randrange(12);castable=i%2;memo=(i//2)%2
 h.w64(battle+0x6e20,a);h.w64(battle+0x6e50,lists);h.w64(lists+0x1e8,row);h.w32(battle+0x6e18,2);h.w32(battle+0x6fc8,1);h.w32(battle+0x6fcc,1);h.w32(a+0xb4,status);h.w32(a+0xc0,memo<<30);h.w32(a+0x38,mp)
 h.w8(spell+0x10,cat);h.w8(spell+0x20,use);h.w8(spell+0x18,typ);h.w8(spell+0x19,cost);h.retval[find('IsUseMagicEii')]=lambda args:castable
 run('CheckBattleMenuSkillEv',battle);emit('E',[status,cat,use,typ,mp,cost,castable,memo,h.r8(battle+0x79cc)])
for i in range(128):
 base();commands=h.alloc(0x60);magics=h.alloc(32*0x58);h.w64(game+0x343e8,commands);h.w64(game+0x343c0,magics);h.w32(game+0x343e0,32)
 mode=rng.choice([0,4,0x2000,0x2004]);cats=rng.randrange(16)<<1;flags=rng.choice([0,8]);known=rng.getrandbits(32);castable=rng.getrandbits(32);memo=i%2
 categories=[rng.randrange(1,5) for _ in range(32)]
 h.w16(commands+0x30+0x1e,mode);h.w32(commands+0x30+0x20,cats);h.w8(commands+0x30+0x2c,flags);h.w32(member+0x2b4,castable)
 for k,cat in enumerate(categories):h.w8(magics+k*0x58+0x10,cat)
 h.retval[find('IsMagicLearnER13MEMBER_STATUSi')]=lambda args:(known>>args[2])&1
 result=run('MakeListToCommand',game,member,1,False,bool(memo));emit('N',[mode,cats,flags,known,castable,memo,*categories,result,*[h.r32(game+0x1766c+4*k) for k in range(result)]])
out=ROOT/'tests/fixtures/battle_spells_arm.txt';out.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest={'profiles':counts,'original_invocations':executions,'null_hits':0,'binary_sha256':sha(binary),'decompile_sha256':sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),'harness_sha256':sha(helper),'exporter_sha256':sha(Path(__file__)),'fixture_sha256':sha(out),'seams':['GetMgcData returns allocated spell record; IsUseMagic returns prescribed member knowledge for enable cases','Native Rand consumes prescribed raw GetRand; draw count checked','MakeListToCommand executes native category loops with prescribed IsMagicLearn bitmap; native list order/placeholders/padding and Memorandom/castable gates checked','Allocated list row; SetMessage intercepted, enable bytes checked; no widget/GPU parity claimed']}
(ROOT/'reports/battle-spells-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
