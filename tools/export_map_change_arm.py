"""Original opcode41 request scheduling in an existing field host; no map load."""
from pathlib import Path
import hashlib, json, random, struct, sys
project=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness
library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('SetMapChange','ReadScriptVariableParamsOfShort','GetBuffToWord'),null_guard=True)
field=h.alloc(0x10000);game=h.alloc(0x60000);packet=h.alloc(32);result=h.alloc(80);h.set_applet(game)
modecheck=next(n for n in h.syms if 'GameClass9ModeCheck' in n)
h.retval[modecheck]=1
rng=random.Random(20260929);rows=[]
for i in range(256):
 mask=i%32;source=(i//32)%2;pending=(i//64)%2
 work=[rng.randrange(-2147483648,2147483648) for _ in range(16)]
 operands=[rng.randrange(16) if mask&(1<<j) else rng.choice([-32768,-1,0,1,101,32767,rng.randrange(-32768,32768)]) for j in range(5)]
 h.write(packet,bytes([0x41,mask])+struct.pack('>5h',*operands));h.write(result,bytes(80));h.write(field+0xe9ac,struct.pack('<16i',*work))
 h.w32(field+0xc18,0x20100);h.w32(field+0xc20,0x20100);h.w32(field+0xc2c,7)
 h.w8(field+0xfc21,source);h.w8(field+0xfc22,pending);h.null_hits.clear()
 h.call('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
 assert not h.null_hits,h.null_hits
 allowed={modecheck,'_ZN10FieldClass11GetModeNameEi','_ZN9GameClass8_sprintfEPKcz'}
 assert set(h.call_names())<=allowed,h.call_names()
 assert sum(n==modecheck for n in h.call_names())==1
 expected=[*struct.unpack('<6i',h.read(field+0xc50,24)),h.r32(field+0xc20),h.r32(field+0xc2c),h.r8(field+0xfc21),h.r8(field+0xfc22)]
 rows.append(' '.join(map(str,[mask,source,pending,*operands,*work,*expected])))
payload=('SERAPH_MAP_CHANGE_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(project/'tests/fixtures/field_map_change_arm.txt').write_bytes(payload)
(project/'reports/field-map-change-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=len(rows),seed=20260929,
 native_helpers=list(h.native),prescribed_services=['GameClass::ModeCheck(3) returns true (existing field host)','GetModeName and diagnostic logging'],
 scope='Original MoveScript0x41 request scheduling, direct/indirect operands, six load words, next mode/parameter and continuation flags. NULL guard enabled. Does not execute UpdateMode/InitInit/ModeInit/LoadMap or new-map actors.'),indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'map-change ARM cases')
