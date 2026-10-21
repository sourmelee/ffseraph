"""Original poison/venom application and inert-other-status interval sequences."""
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
h=ArmHarness(str(binary),native=('AddStatus','CalcMyTimer','CheckChrStatusInterval','CheckMagicStatusInterval','SetMagicStatus','MATH_'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle=h.alloc(0x50000),h.alloc(0x8bc8);h.set_applet(game)
actor=lambda slot:battle+0x1a8+slot*0x840
s32=lambda n:struct.unpack('<i',struct.pack('<I',n&0xffffffff))[0]
def fnv(raw):
 value=14695981039346656037
 for c in raw:value=((value^c)*1099511628211)&0xffffffffffffffff
 return value
rng=random.Random(20261021)
rows=['SERAPH_POISON_ARM_V1'];executions=0;expired=0
edges=[-2147483648,-1,0,1,2,7,16,100,10000,2147483647]
def params(slot,interval=False):
 status=rng.choice([1,2,3,0x2001,0x2002,0x41,0x82]) if interval else rng.getrandbits(32)
 mask=0 if interval else slot%4
 state=rng.choice([0,0,0x4000000,0x400,0x800]) if interval else rng.choice([0,0x4000000])
 return [slot,int(not interval or rng.randrange(4)!=0),rng.randrange(2),status,mask,state,rng.choice([0,4]),rng.choice(edges),rng.choice(edges),rng.choice(edges),rng.randrange(1,10000),16,rng.choice(edges),rng.randrange(501),rng.randrange(501),rng.randrange(501),rng.randrange(2) if interval else 0,rng.randrange(2),rng.choice([0,32]),rng.getrandbits(32)]
def setup(values):
 slot,present,side,status,mask,state,act,spd,vit,mhp,hp,speed,timer,focus,spd_bonus,vit_bonus,auto,immunity,immunity95,result=values
 a=actor(slot);h.w8(a,present)
 for off,n in [(4,slot),(0x14,side),(0xb4,status),(0xe4,mask),(0xb8,state),(0xc0,act),(0x68,spd),(0x40,vit),(0x2c,mhp),(0x30,hp),(0x138,speed),(0x1d8,timer),(0x208,focus),(0x250,spd_bonus),(0x244,vit_bonus),(0x9c,auto),(0x98,immunity),(0xbc,result),(0x140,32),(0x144,32),(0x14c,32)]:h.w32(a+off,n)
 h.w8(a+0x95,immunity95)
 rows.append('a '+' '.join(map(str,values)))
def image():
 raw=bytearray(h.read(battle,0x8bc8))
 for off in [*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8)]:
  ptr=int.from_bytes(raw[off:off+8],'little')
  if battle+0x1a8<=ptr<battle+0x1a8+13*0x840 and (ptr-battle-0x1a8)%0x840==0:raw[off:off+8]=((ptr-battle-0x1a8)//0x840+1).to_bytes(8,'little')
 return fnv(raw)
def run(name,*args):
 global executions,expired
 ret=h.call(find(name),*args);executions+=1
 assert not h.calls and not h.null_hits,(h.calls,h.null_hits)
 return ret
for case in range(512):
 h.write(battle,bytes(0x8bc8));time,base=rng.choice(edges),rng.choice(edges);slot=case%13
 h.w32(battle+0x7de0,time);h.w32(battle+0x7e8c,base)
 rows.append(f'A {case} {slot} {time} {base}')
 values=params(slot);values[4]=case%4;setup(values)
 ret=run('AddStatusER6BTLACT',battle,actor(slot));rows.append(f'R -1 {ret} {image()}')
for case in range(256):
 h.write(battle,bytes(0x8bc8));time,base=rng.choice(edges),rng.choice(edges);owned=case%2;count=case%14
 h.w32(battle+0x7de0,time);h.w32(battle+0x7e8c,base);h.w8(battle+0x6e7c,owned);h.w16(battle+0x7db0,0x1010);h.w16(battle+0x7db4,0x2020)
 h.w32(battle+0x7e9c,count);h.w32(battle+0x7f08,count)
 for slot in range(13):
  h.w64(battle+0x7ea0+slot*8,actor((slot+3)%13));h.w64(battle+0x7f10+slot*8,actor(slot));h.w64(battle+0x7f80+slot*8,actor((slot+1)%13))
 rows.append(f'I {case} {time} {base} {owned} {count}')
 for slot in range(13):setup(params(slot,True))
 for frame in range(12):
  ret=run('CheckChrStatusIntervalEv',battle);expired+=bool(ret);rows.append(f'R {frame} {ret} {image()}')
fixture=ROOT/'tests/fixtures/poison_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),application_cases=512,interval_profiles=256,interval_frames=3072,queued_damage_frames=expired,original_executions=executions,null_hits=0,prescribed_services=[],scope='AddStatus masks0..3 and CheckChrStatusInterval with only poison/venom and optional Float auto status. Full normalized BC images, native CalcMyTimer, boosted SPD/VIT,32-bit wrap, skip rules, cover-aware resolved list, damage phase flags and script-owned application. Other periodic/timed/ailment owners excluded. No RNG prescribed or consumed.')
(ROOT/'reports/poison-arm.json').write_bytes((json.dumps(report,indent=2)+'\n').encode())
print('512 original poison/venom applications;3072 interval frames;',expired,'damage frames;',executions,'native calls;zero services/NULL hits')
