"""Native ScriptShake packet/setup/target masks and conditional wait outputs."""
from pathlib import Path
import sys,struct,hashlib,json
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
lib=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(lib.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('ScriptShake','GetBuffToWord','GetCharaOfEventID','IndexToOffset','IndexToBit')
h=ArmHarness(str(lib),native=helpers,null_guard=True)
f,g,packet,result=[h.alloc(n) for n in (0x10000,0x60000,300,80)];h.set_applet(g);rows=[]
for case in range(64):
 h.write(f,bytes(0x10000))
 for i in range(64):h.w32(f+0xc68+i*200,1000+i);h.w32(f+0xc68+i*200+80,i)
 for slot,eid in ((0,0),(17,6),(31,125),(32,255),(63,6)):h.w32(f+0xc68+slot*200,eid)
 before=[case*31+i for i in range(16)];before[3]=(0,-17,2147483646,-2147483648)[case%4]
 h.write(f+0xda70,struct.pack('<16i',*before))
 mode=(0,1,2,255)[case%4];wave=case//4%5;duration=(0,1,4,-1)[case//8%4]
 px=(0,-8,6,-32768)[case//4%4];py=(0,2,7,32767)[case//16]
 wait=(0,1,128,255)[case//16];flags=(0,1,7,255)[case//8%4]
 ids=((),(0,6,125,255,88),(6,6),(88,))[case%4]
 data=bytes((0x2c,mode,wave))+struct.pack('>h',duration)+bytes((case,))+struct.pack('>h',px)+bytes((255-case,))+struct.pack('>h',py)+bytes((wait,flags,len(ids)))+bytes(ids)
 h.write(packet,data);h.write(result,bytes(80));all_before=h.read(f,0x10000);h.null_hits.clear()
 h.call('_ZN10FieldClass10MoveScriptEPcPi',f,packet,result)
 assert not h.null_hits and not h.calls,(h.null_hits,h.call_names())
 after=struct.unpack('<16i',h.read(f+0xda70,64));out=struct.unpack('<20i',h.read(result,80))
 all_after=h.read(f,0x10000);assert all_after[:0xda70]==all_before[:0xda70] and all_after[0xdab0:]==all_before[0xdab0:]
 expected=[0]*20
 if after[12]==1:expected[11:17]=[1,14,0,1,0x20100,0]
 assert tuple(expected)==out,out
 rows.append(' '.join(map(str,(data.hex(),*before,*after,int(after[12]==1)))))
payload=('SERAPH_FIELD_SHAKE_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(p/'tests/fixtures/field_shake_setup_arm.txt').write_bytes(payload)
(p/'reports/field-shake-setup-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=64,native_helpers=list(helpers),prescribed_services=[],scope='Native MoveScript/ScriptShake packets, all16 shake words, actor target masks and all20 result words. Other field/actor memory unchanged. Phase/stale word15 retained, signed durations/periods, nonzero wait byte, zero-duration wait cancellation, duplicate/missing IDs. Clean NULL guard, no stubs.'),indent=2)+'\n')
print('Exported',len(rows),'native shake setup cases')
