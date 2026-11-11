"""Original ARM SetMagicStatus for the lowered factors (types 7, 9, 11) and whole interval passes with them active."""
from pathlib import Path
import hashlib,json,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
try:import unicorn  # a platform build already on the path wins over the bundled Windows one
except ImportError:sys.path[:0]=[str(ROOT/'build/arm-oracle-deps')]
sys.path[:0]=[str(helper.parent)];sys.path.append(str(ROOT/'build/arm-oracle-deps'))
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('MATH_','GameClass4RandEi','GetCharacterParam','SetMagicStatusER','CheckMagicStatusIntervalER','CalcMyTimer','CheckChrStatusInterval','ClearCommandER','ClsChrGuardER','CheckEquipFlag'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle=h.alloc(0x50000),h.alloc(0x8bc8)
h.set_applet(game);actor=lambda k:battle+0x1a8+k*0x840;slot=lambda p:(p-actor(0))//0x840
events=[]
h.retval[find('SetChrWaitAnimER')]=lambda a:events.append(slot(a[1])) or 0
for name in ('memcpy','memmove'):h.retval[name]=lambda a:h.write(a[0],h.read(a[1],a[2])) or a[0]
h.retval['memset']=lambda a:h.write(a[0],bytes([a[1]&255])*a[2]) or a[0]
rows=['SERAPH_FACTOR_DOWN_ARM_V1'];counts={};executions=0
def begin(kind,k,typ=0,duration=0):
 for p,n in ((game,0x50000),(battle,0x8bc8)):h.write(p,bytes(n))
 h.w32(h.syms['g_ActivePartyCount'],5);rows.append(f'C {kind} {k} {typ} {duration}');counts[kind]=counts.get(kind,0)+1
def bw(p,n,w=4):rows.append(f'B {p} {w} {int(n)}');getattr(h,'w'+str(w*8))(battle+p,n)
def aw(k,p,n,w=4):bw(0x1a8+k*0x840+p,n,w)
def fnv(data):
 n=14695981039346656037
 for x in data:n=((n^x)*1099511628211)&0xffffffffffffffff
 return n
def finish(kind,k,typ=0,duration=0):
 global executions
 raw=[0,9999,49,50,2147483647,1,10000,9998]*16;rows.append('R '+' '.join(map(str,raw)));used=h.rand_sequence(raw)
 events.clear();h.calls.clear();h.null_hits.clear()
 result=h.s32(h.call(find('SetMagicStatusER'),battle,actor(k),typ,duration&0xffffffff)) if kind=='S' else h.s32(h.call(find('CheckChrStatusIntervalEv'),battle))
 executions+=1
 assert not h.null_hits,(kind,counts,h.null_hits)
 assert all(any(t in n for t in ('GetRand','SetChrWaitAnim','memcpy','memmove','memset')) for n,_ in h.calls),(kind,h.calls)
 rows.append('E '+' '.join(map(str,[result&0xff if kind=='S' else result,len(used),fnv(h.read(battle,0x8bc8)),len(events),*events])))

TABLE={7:(0x140,0x1b8),9:(0x144,0x1bc),11:(0x14c,0x1c0)}
for typ,(field,timer) in TABLE.items():
 for i in range(96):
  k=[0,1,5,12][i%4];unit=[0,1,37,-1,0x7fffffff,-0x80000000,32768,100][i%8];duration=[0,1,6,15,-1,0x7fffffff][i//8%6]
  begin('S',k,typ,duration);bw(0x7de0,unit);aw(k,0,1,1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x98,(1<<typ) if i%7==0 else 0)
  aw(k,field,[8,16,24,32,40,-1,0x7fffffff,-0x80000000][(i//3)%8]);aw(k,timer,[-1,0,1,5,99,0x7fffffff,-0x80000000][i%7]);aw(k,0x1a4,0x12345678)
  finish('S',k,typ,duration)
for i in range(192):
 begin('N',1);bw(0x7de0,[1,90,32768][i%3])
 for k in (0,1,5,6):
  aw(k,0,int((i+k)%11!=0),1);aw(k,4,k);aw(k,0x14,int(k>=5));aw(k,0x2c,128);aw(k,0x30,80);aw(k,0x40,12);aw(k,0x68,20)
  aw(k,0x138,[16,8,24][(i+k)//4%3]);aw(k,0x140,[32,24,40][(i+k)%3]);aw(k,0x144,[40,32,24][(i+2*k)%3]);aw(k,0x14c,[32,40,24][(i//2+k)%3])
  aw(k,0xb4,[0,0x40,0x80][(i+k)//7%3]);aw(k,0xb9,4 if(i+k)%13==0 else 0,1)
  for n,off in enumerate((0x1b4,0x1b8,0x1bc,0x1c0)):aw(k,off,[-1,0,1,2,5,100][(i+k+n)//(n+2)%6])
 for j in range(4):finish('N',1)
fixture=ROOT/'tests/fixtures/factor_down_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(original_top_level_invocations=executions,profiles=counts,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),
 scope='SetMagicStatus types 7, 9 and 11 (attack, defence and magic defence lowered) and repeated whole CheckChrStatusInterval passes with every raised, neutral and lowered factor combination: results, RNG draws, whole battle images and ordered wait-animation requests.')
(ROOT/'reports/factor-down-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
