"""Native offset packets, actor lookup and resulting camera coordinates."""
from pathlib import Path
import hashlib,json,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('GetBuffToWord','GetCharaOfEventID','GetCharaOfLook','GetScrollPosX','GetScrollPosY','MATH_')
h=ArmHarness(str(library),native=helpers,null_guard=True)
field,game,packet,result,layer=[h.alloc(n) for n in (0x10000,0x60000,32,80,40)]
h.set_applet(game);rows=[]
for case in range(128):
    h.write(field,bytes(0x10000));h.write(layer,bytes(40))
    slot=(0,17,63)[case%3];target=(0,19,125,255)[case//3%4]
    for i in range(64):h.w32(field+0xc68+i*200,1000+i)
    actor=field+0xc68+slot*200
    a=[case*100+i for i in range(50)];a[0]=target;a[20]=slot;a[13]=case-70;a[14]=90-case;a[21]=2000+case*3;a[22]=1700+case*2
    h.write(actor,struct.pack('<50i',*a))
    if slot!=63:h.w32(field+0xc68+63*200,target) # Original first matching slot.
    h.w32(field+0x9d78,slot);h.w32(field+0xdc18,155);h.w32(field+0xdc1c,142)
    h.write(field+0xc,struct.pack('<2f',640,384));h.w64(field+0xdc40,layer)
    factors=(0,8,16,32);fx=factors[case//4%4];fy=factors[case//16%4]
    h.w32(layer+8,fx);h.w32(layer+12,fy);clamp=(case//32)%2;follow=(case//64)%2
    h.w8(field+0xdc32,clamp);h.w8(field+0xdc34,follow)
    opcode=(0x22,0x23)[case%2];offset=(-32768,-257,-1,0,16,255,32767,1024)[case//2%8]
    before=h.read(field,0x10000);h.write(result,bytes([0x5a])*80)
    h.write(packet,bytes([opcode,target])+struct.pack('>h',offset));h.null_hits.clear()
    h.call('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
    assert not h.calls and not h.null_hits,(h.call_names(),h.null_hits)
    assert h.read(result,80)==bytes([0x5a])*80
    after=bytearray(h.read(field,0x10000));at=0xc68+slot*200+(13 if opcode==0x22 else 14)*4
    after[at:at+4]=before[at:at+4];assert after==before
    out=struct.unpack('<50i',h.read(actor,200));camera=[];before_camera=h.read(field,0x10000)
    for symbol in ('_ZN10FieldClass13GetScrollPosXEi','_ZN10FieldClass13GetScrollPosYEi'):
        h.null_hits.clear();camera.append(h.s32(h.call(symbol,field,0)))
        assert not h.calls and not h.null_hits,(h.call_names(),h.null_hits)
        assert h.read(field,0x10000)==before_camera
    rows.append([opcode,target,slot,offset,clamp,follow,fx,fy,*a,*out,*camera])
payload=('SERAPH_ACTOR_OFFSET_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(p/'tests/fixtures/field_actor_offset_arm.txt').write_bytes(payload)
(p/'reports/actor-offset-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=128,camera_calls=256,native_helpers=list(helpers),prescribed_services=[],scope='Native MoveScript0x22/0x23 with unsigned IDs, signed16 offsets and first-slot lookup. All50 actor words, entire other field memory and script result preserved. Native GetScrollPosX/Y verify dc34 gates actor words13/14. No stubs, clean NULL guards; isolated camera viewport, not whole frame/scheduler parity.'),indent=2)+'\n')
print('Exported128 original offset/camera cases')
