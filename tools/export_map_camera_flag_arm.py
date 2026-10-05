"""Native MoveScript map selectors6/8, with all other field words preserved."""
from pathlib import Path
import hashlib,json,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('GetBuffToWord','IsMapFlags')
h=ArmHarness(str(library),native=helpers,null_guard=True)
field,game,packet,result=[h.alloc(n) for n in (0x10000,0x60000,32,80)]
h.set_applet(game);rows=[]
for case in range(128):
    h.write(field,bytes(0x10000));h.write(field+0xc68,bytes([case])*64*200)
    flags=(0xdeadbeef^(case*0x21001))&0xffffffff
    mirror33=(case//16)%2;mirror34=(case//32)%2
    # Deliberate disagreement between unselected mirrors/raw bits is retained.
    selector=(0,0x40,0x100,0x140,0xfc00,0xfc40,0xfd00,0xfd40)[case%8]
    value=(0,0x200,0x1000,0x1200,0xffff,0x140,0x800,0x80)[case//8%8]
    h.w32(field+0xdc28,flags);h.w8(field+0xdc33,mirror33);h.w8(field+0xdc34,mirror34)
    h.w8(field+0xdc30,1);h.w8(field+0xdc31,1);h.w8(field+0xdc32,1);h.w8(field+0xdc35,1)
    before=h.read(field,0x10000);h.write(result,bytes([0x5a])*80)
    h.write(packet,bytes([0x64])+struct.pack('>HH',selector,value));h.null_hits.clear()
    h.call('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
    assert not h.calls and not h.null_hits,(h.call_names(),h.null_hits)
    assert h.read(result,80)==bytes([0x5a])*80
    after=bytearray(h.read(field,0x10000))
    for at,n in ((0xdc28,4),(0xdc33,2)):after[at:at+n]=before[at:at+n]
    assert after==before
    rows.append([selector,value,flags,mirror33,mirror34,h.r32(field+0xdc28),h.r8(field+0xdc33),h.r8(field+0xdc34)])
payload=('SERAPH_MAP_CAMERA_FLAG_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(p/'tests/fixtures/field_map_camera_flag_arm.txt').write_bytes(payload)
(p/'reports/map-camera-flag-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=128,native_helpers=list(helpers),prescribed_services=[],scope='Native MoveScript selectors6/8 (dc33/dc34) including combined packet, ignored high selector bits and inconsistent unselected mirrors. Full other field memory and script result unchanged, no stubs, clean NULL guards. Excludes other flag owners and whole frame/scheduler parity.'),indent=2)+'\n')
print('Exported128 original map-camera flag records')
