"""Original mode4 party-attacker fallback and enemy target screen ordering."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('SetAtkTargetBuf','SetTarget','CreateTargetIDList','QuickSort'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,objects,ids=[h.alloc(n) for n in (0x50000,0x8bc8,13*0x300,64)]
h.set_applet(game)
def memcpy(args):
 h.write(args[0],h.read(args[1],args[2]));return args[0]
h.retval['memcpy']=memcpy
f32=lambda x:int.from_bytes(struct.pack('<f',x),'little')
actor=lambda slot:battle+0x1a8+slot*0x840
fnv=lambda raw:hash_bytes(raw)
def hash_bytes(raw):
 value=14695981039346656037
 for byte in raw:value=((value^byte)*1099511628211)&0xffffffffffffffff
 return value
rng=random.Random(20261021)
rows=['SERAPH_TARGET_FALLBACK_ARM_V1']
for case in range(512):
 h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.write(objects,bytes(13*0x300));h.write(ids,b'\xff'*64)
 h.write(battle+0x7e90,b'\x5a'*(0x7fe8-0x7e90))
 h.w8(actor(0),1);h.w32(actor(0)+4,0)
 chosen=[-1,0,5,6,12][case%5]
 rows.append(f'A {case} {chosen}')
 for slot in range(5,13):
  present=rng.randrange(4)!=0;side=rng.choice([1,1,1,0,2]);status=rng.choice([0,0,0,0x40,0x80,0xc0]);flags=rng.choice([0,0x20400,0x800,0x2000000]);owned=rng.randrange(4)!=0
  x,y=(rng.randrange(-5000,5000),rng.randrange(-5000,5000)) if case%4 else (320,128)
  width,height=f32(rng.randrange(1,1025)*.25),f32(rng.randrange(1,1025)*.25)
  if slot==12:present,side,status,flags,owned=True,1,0,0,True
  a,o=actor(slot),objects+slot*0x300
  h.w8(a,present);h.w32(a+4,slot);h.w32(a+0x14,side);h.w32(a+0xb4,status);h.w32(a+0xb8,flags);h.w32(a+0x63c,x);h.w32(a+0x640,y);h.w64(a+0x648,o if owned else 0)
  h.w32(o+0x64,width);h.w32(o+0x68,height)
  rows.append('a '+' '.join(map(str,[slot,int(present),side,status,flags,x,y,width,height,int(owned)])))
 count=h.call(find('CreateTargetIDListEPiiiP6BTLACT'),battle,ids,4,4,0)
 assert all(name=="memcpy" for name,args in h.calls) and not h.null_hits,(h.calls,h.null_hits)
 keys=struct.unpack('<8q',h.read(game+0x185c0,64));order=[h.r32(ids+4*i) for i in range(count)]
 assert count>0 and len(set(keys[:count]))==count
 rows.append('L '+' '.join(map(str,[count,*order,*keys])))
 h.write(game+0x185c0,bytes(64))
 h.call(find('SetAtkTargetBufEiP6BTLACTS1_i'),battle,4,actor(0),actor(chosen) if chosen>=0 else 0,0)
 assert all(name=="memcpy" for name,args in h.calls) and not h.null_hits,(h.calls,h.null_hits)
 raw=bytearray(h.read(battle,0x8bc8))
 for slot in range(5,13):
  off=0x1a8+slot*0x840+0x648;ptr=int.from_bytes(raw[off:off+8],'little');raw[off:off+8]=(slot+1 if ptr else 0).to_bytes(8,'little')
 for off in [*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8)]:
  ptr=int.from_bytes(raw[off:off+8],'little')
  if battle+0x1a8<=ptr<battle+0x1a8+13*0x840 and (ptr-battle-0x1a8)%0x840==0:raw[off:off+8]=((ptr-battle-0x1a8)//0x840+1).to_bytes(8,'little')
 rows.append(f'T {hash_bytes(raw)}')
fixture=ROOT/'tests/fixtures/target_fallback_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),cases=512,original_top_level_executions=1024,null_hits=0,prescribed_services=[],library_services=['memcpy: exact source byte copy; no numeric result prescribed'],scope='CreateTargetIDList(4,4,null), native QuickSort and mode4 SetAtkTargetBuf with party attacker/flags0 and at least one real eligible enemy model. Exact signed packed screen keys, output order and whole normalized BC image. No RNG or missing-model random fallback prescribed.')
(ROOT/'reports/target-fallback-arm.json').write_bytes((json.dumps(report,indent=2)+'\n').encode())
print('512 original enemy orders/whole target-buffer images;1024 native calls;zero prescribed services/NULL hits')
