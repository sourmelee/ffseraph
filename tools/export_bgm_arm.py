"""Original field music scheduling and wait11; no sound decoding or mixer stubs."""
from pathlib import Path
import hashlib, json, random, struct, sys
project=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness
library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('BGMFadeSet','ReserveBGM','GetBuffToWord','UpdateWait'),null_guard=True)
field=h.alloc(0x10000);game=h.alloc(0x60000);packet=h.alloc(16);result=h.alloc(80);wait=h.alloc(16)
h.set_applet(game);sound=game+0xb0;rng=random.Random(20260929);rows=[]
def run(symbol,*args):
 h.null_hits.clear();r=h.call(symbol,*args)
 assert not h.null_hits,h.null_hits
 assert set(h.call_names()) <= {'_ZN9GameClass8_sprintfEPKcz'},h.call_names()
 return r
for i in range(256):
 mode=i;enabled=0 if i%3==0 else rng.randrange(1,256)
 ticks=[-32768,-1,0,1,2,24,32767,rng.randrange(-32768,32768)][i%8]
 prior=rng.randrange(-32768,32768)
 h.write(packet,bytes([0x34,mode,enabled])+struct.pack('>h',ticks));h.write(result,bytes(80))
 h.w32(sound+0x68,91);h.w32(sound+0x6c,33);h.w32(sound+0x70,prior)
 run('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
 values=[mode,enabled,ticks,prior,*struct.unpack('<3i',h.read(sound+0x68,12)),*struct.unpack('<3i',h.read(result+44,12))]
 rows.append('P '+' '.join(map(str,values)))
for i in range(64):
 playing=[0,1,-1,rng.randrange(-2147483648,2147483648)][i%4]
 h.w32(sound+0x54,playing);h.w8(sound,0);h.w32(sound+4,9);h.w32(sound+0x10,44);h.w8(sound+0x1c,1);h.w32(field+0xdc58,91)
 h.write(packet,b'\x37');h.write(result,bytes(80));run('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
 rows.append('S '+' '.join(map(str,[playing,h.r8(sound),h.r32(sound+4,True),h.r32(sound+0x10,True),h.r8(sound+0x1c),h.r32(field+0xdc58,True)])))
for i in range(96):
 ticks=[-32768,-1,0,1,2,24,32767,rng.randrange(-32768,32768)][i%8];count=[0,1,31,32][i%4]
 queue=[(12 if rng.randrange(4)==0 else 99,rng.randrange(-99,99)) for _ in range(count)]
 h.w32(field+0xf2cc,count)
 for j,q in enumerate(queue):h.write(field+0xf2d0+8*j,struct.pack('<2i',*q))
 h.write(wait,struct.pack('<3i',5,11,ticks))
 ret=run('_ZN10FieldClass8MoveWaitEPiS0_',field,wait,result)&1
 n=h.r32(field+0xf2cc);after=struct.unpack('<'+'i'*(n*2),h.read(field+0xf2d0,n*8))
 rows.append('W '+' '.join(map(str,[ticks,count,*[x for q in queue for x in q],ret,h.r32(wait+4,True),h.r32(wait+8,True),n,*after])))
payload=('SERAPH_BGM_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(project/'tests/fixtures/field_bgm_arm.txt').write_bytes(payload)
(project/'reports/field-bgm-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),
 cases=len(rows),seed=20260929,native_helpers=list(h.native),prescribed_services=['queue overflow logging returns zero'],
 scope='256 MoveScript0x34/BGMFadeSet packets,64 MoveScript0x37/ReserveBGM packets,96 MoveWait/UpdateWait type11 polls. NULL guard enabled; all other callees rejected. No sound mixer or fade-function clock is executed.'),indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'BGM ARM cases')
