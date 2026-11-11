"""Original rise / descend queue commands 0x0c / 0x0d (actions 7 / 8) and their MoveCharaAction ticks; no helper stubs."""
from pathlib import Path
import hashlib,json,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p.parent/'Python/tools')]
try:
    import unicorn  # noqa: F401  (pip Unicorn on Linux)
except ImportError:
    sys.path.insert(0,str(p/'build/arm-oracle-deps'))
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest();assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('_ZN10FieldClass','MtxAnmCtrl4Exec','MtxAnmCtrl10SetAnimeID','MATH_')
h=ArmHarness(str(library),native=helpers,null_guard=True)
field,game,constants,types,layers,tiles,sheets,sheet,chip=[h.alloc(n) for n in (0x10000,0x60000,256,64,120,128,8,8,16)]
h.set_applet(game);h.w64(game+0x44c90,constants)
c=bytearray(256);c[0x32:0x35]=bytes([0,8,8]);c[0x37:0x3f]=bytes([12,10,8,6,4,3,2,1]);c[0x40]=5
c[0x42:0x49]=bytes([0,3,7,12,19,31,45]);c[0x4a:0x50]=bytes([8,16,24,32,40,48])
t=bytes([0,1,0,1,5,9,13,0,1,2,3]);h.write(types,t);rows=[]
for case in range(256):
    h.write(field,bytes(0x10000));h.w64(field+0xfbc8,types)
    h.w32(field+0xdc18,8);h.w32(field+0xdc1c,8);h.w32(field+0xdc38,3);h.w64(field+0xdc40,layers)
    for i in range(3):h.w8(layers+i*40,1);h.w64(layers+i*40+16,tiles)
    h.w64(field+0xdaf0,sheets);h.w64(sheets,sheet);h.w64(sheet,chip)
    slot=(0,6,63)[case%3];actor=field+0xc68+slot*200;ctrl=field+0x3e68+slot*0xf0
    a=[0]*50;a[0]=6;a[2]=case%3;a[3]=a[4]=4;a[5]=(-96,-33,-1,0,31,32,64,123)[case%8]
    a[6]=case%4;a[7]=2;a[11]=1;a[12]=(-2,-1,0,2,7)[case%5]
    a[16]=(-1,0,2,4,2147483647,-2147483648)[case%6];a[17]=19
    a[18]=(0x4c0a,0x4d02,0x4e02,0x4c12,0x4f0a,0x4c02)[case%6];a[20]=slot;a[21]=a[22]=144
    a[23]=a[24]=a[25]=case%4;a[26]=12;a[27]=3;a[29]=4;a[30]=3;a[38]=0x404
    a[40]=5;a[41]=case%8;a[42]=(case+1)%5;a[44]=1;a[46]=(case+3)%8
    lo,hi=(0,5)
    c[0x3f],c[0x40]=lo,hi;h.write(constants,c)
    command=0x0c+case%2;ticks=case//2%17
    h.write(actor,struct.pack('<50i',*a));h.w32(ctrl+0x84,2);h.write(ctrl+0x88,struct.pack('<f',7.25));h.write(ctrl+0x94,struct.pack('<f',1.5));h.w8(ctrl+0x1a,1)
    def run(symbol,*args):
        h.null_hits.clear();h.call(symbol,field,*args);assert not h.calls and not h.null_hits,(h.call_names(),h.null_hits)
    run('_ZN10FieldClass15SetCharaCommandEPiib',actor,command,0)
    for _ in range(ticks):run('_ZN10FieldClass15MoveCharaActionEPi',actor)
    out=struct.unpack('<50i',h.read(actor,200));seq=h.r32(ctrl+0x84,True)
    phase,=struct.unpack('<f',h.read(ctrl+0x88,4));rate,=struct.unpack('<f',h.read(ctrl+0x94,4))
    rows.append([command,ticks,lo,hi,*a,*out,seq,phase,rate])
payload=('SERAPH_ACTOR_FLY_ARM_V1\n'+' '.join(map(str,c))+'\n'+' '.join(map(str,t))+'\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(p/'tests/fixtures/field_actor_fly_arm.txt').write_bytes(payload)
(p/'reports/actor-fly-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=256,commands=[12,13],ticks='0..16',native_helpers=list(helpers),prescribed_services=[],scope='SetCharaCommand 0x0c / 0x0d (SetCharaAction actions 7 / 8) then 0..16 MoveCharaAction ticks: whole 50-word actor and animation controller, z from -96 to 123, speed words including the -1 / -2 sentinels, flag words with and without 0x100 / 0x200.'),indent=1)+'\n')
print('Exported 256 original rise / descend records')
