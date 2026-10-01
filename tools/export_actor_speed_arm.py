"""Original speed opcode and stationary elevated motor, without helper stubs."""
from pathlib import Path
import hashlib, json, struct, sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('GetCharaOfEventID','CalcCharaAnimeSpeed','MATH_','GetLayerOfPosition','UpdateCharaAnimeDir','MtxAnmCtrl4Exec','MtxAnmCtrl10SetAnimeID')
h=ArmHarness(str(library),native=helpers,null_guard=True)
field,game,packet,result,constants=h.alloc(0x10000),h.alloc(0x60000),h.alloc(32),h.alloc(80),h.alloc(512)
h.set_applet(game);h.w64(game+0x44c90,constants)
c=bytearray((i*13+7)%256 for i in range(512));c[11]=125
rows=[]
def run(symbol,*args):
    h.null_hits.clear();value=h.call(symbol,field,*args)
    assert not h.calls,h.call_names()
    assert not h.null_hits,h.null_hits
    return value
for case in range(128):
    h.write(field,bytes(0x10000))
    lo,hi=((0,8),(2,5),(6,3),(0,0))[case//32]
    c[0x32],c[0x34]=lo,hi;h.write(constants,c)
    target=125 if case%2 else 6
    speed=(0,1,3,7,12,127,128,129,143,144,200,239,240,254,255,255)[case//2%16]
    slot=7;actor=field+0xc68+slot*200
    for i in range(64):h.w32(field+0xc68+i*200,1000+i)
    before=[case*3+i-40 for i in range(50)];before[0]=target;before[20]=slot
    h.write(actor,struct.pack('<50i',*before));old=case*7-83;h.w32(game+0x169cc,old)
    h.write(packet,bytes((0x1f,target,speed)));h.write(result,bytes([0x5a])*80)
    full_before=h.read(field,0x10000)
    run('_ZN10FieldClass10MoveScriptEPcPi',packet,result)
    after=struct.unpack('<50i',h.read(actor,200));duration=h.r32(game+0x169cc,True)
    assert h.read(result,80)==bytes([0x5a])*80
    copy=bytearray(h.read(field,0x10000));offset=actor-field+48
    copy[offset:offset+4]=full_before[offset:offset+4];assert copy==full_before
    rows.append(' '.join(map(str,('S',lo,hi,target,speed,old,*before,*after,duration))))
# The motor fixture uses its own fixed constants/types and flat layer geometry.
c[0x32:0x35]=bytes([0,8,8]);c[0x37:0x3f]=bytes([12,10,8,6,4,3,2,1]);c[0x4a:0x50]=bytes([8,16,24,32,40,48]);h.write(constants,c)
t=bytes([0,1,0,1,5,9,13,0,1,2,3]);types=h.alloc(64);h.write(types,t)
layer,tiles,sheets,sheet,chip=h.alloc(40),h.alloc(128),h.alloc(8),h.alloc(8),h.alloc(16)
h.write(field,bytes(0x10000));h.w64(field+0xfbc8,types)
h.w32(field+0xdc18,8);h.w32(field+0xdc1c,8);h.w32(field+0xdc38,1);h.w64(field+0xdc40,layer)
h.w8(layer,1);h.w64(layer+16,tiles);h.w64(field+0xdaf0,sheets);h.w64(sheets,sheet);h.w64(sheet,chip)
actor=field+0xc68;ctrl=field+0x3e68
for case in range(64):
    a=[0]*50;a[0]=6;a[3]=case%8;a[4]=case//8;a[5]=(-96,32,64,123)[case%4]
    a[6]=case%4;a[11]=1;a[12]=2;a[16]=2;a[18]=(0x480a,0x4c03,0x4811,0x4c01)[case%4]
    a[21]=a[3]*32+16;a[22]=a[4]*32+16;a[23]=case%4;a[24]=(case+1)%4;a[25]=case%4
    a[17]=case%6;a[26]=4;a[29]=2;a[30]=(0,1,3,6,9)[case%5];a[38]=a[3]|a[4]<<8
    h.write(actor,struct.pack('<50i',*a));h.w32(ctrl+0x84,2);h.write(ctrl+0x88,struct.pack('<f',7.25));h.write(ctrl+0x94,struct.pack('<f',1.5));h.w8(ctrl+0x1a,case%2)
    active=run('_ZN10FieldClass15MoveCharaActionEPi',actor)&1
    after=struct.unpack('<50i',h.read(actor,200));seq=h.r32(ctrl+0x84,True)
    phase,=struct.unpack('<f',h.read(ctrl+0x88,4));rate,=struct.unpack('<f',h.read(ctrl+0x94,4))
    rows.append(' '.join(map(str,('Z',case%2,*a,active,*after,seq,phase,rate))))
# Speed input table uses the pre-motor pattern, except bounds supplied by each row.
speed_c=bytearray((i*13+7)%256 for i in range(512));speed_c[11]=125
payload=('SERAPH_ACTOR_SPEED_ARM_V1\n'+' '.join(map(str,speed_c))+'\n'+' '.join(map(str,c))+'\n'+' '.join(map(str,t))+'\n'+'\n'.join(rows)+'\n').encode()
(p/'tests/fixtures/field_actor_speed_arm.txt').write_bytes(payload)
(p/'reports/actor-speed-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=len(rows),native_helpers=helpers,prescribed_services=[],scope='128 original MoveScript 0x1f runs (unsigned byte speeds, player duration, inverted clamp bounds); 64 stationary elevated MoveCharaAction ticks. No stubs; clean NULL guards. Every actor word and relevant scalar clock compared. Excludes elevated walking/jumping and whole frames.'),indent=2)+'\n')
print('Exported',len(rows),'original speed/stationary elevation cases')
