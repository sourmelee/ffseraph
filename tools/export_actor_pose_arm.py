"""Native actor pose/flag commands and SetNextCharaCommand zero-action chains."""
from pathlib import Path
import hashlib,json,random,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('_ZN10FieldClass','MtxAnmCtrl10SetAnimeID','MtxAnmCtrl4Exec','MATH_')
h=ArmHarness(str(library),native=helpers,null_guard=True)
field,game,constants,types=[h.alloc(n) for n in (0x10000,0x60000,256,64)]
layers,tiles,sheets,sheet,chip=[h.alloc(n) for n in (120,256,8,8,16)]
h.set_applet(game);h.w64(game+0x44c90,constants)
c=bytearray(256);c[0x32:0x35]=bytes([0,8,8]);c[0x37:0x3f]=bytes([12,10,8,6,4,3,2,1]);c[0x40]=5
c[0x42:0x49]=bytes([0,3,7,12,19,31,45]);c[0x4a:0x50]=bytes([8,16,24,32,40,48])
t=bytes([0,1,0,1,5,9,13,0,1,2,3]);h.write(constants,c);h.write(types,t)
rng=random.Random(20261005);rows=[]
for case in range(320):
    h.write(field,bytes(0x10000));h.w64(field+0xfbc8,types)
    h.w32(field+0xdc18,8);h.w32(field+0xdc1c,8);h.w32(field+0xdc38,3);h.w64(field+0xdc40,layers)
    for i in range(3):h.w8(layers+i*40,1);h.w64(layers+i*40+16,tiles)
    h.w64(field+0xdaf0,sheets);h.w64(sheets,sheet);h.w64(sheet,chip)
    slot=(0,7,63)[case%3];actor=field+0xc68+slot*200;ctrl=field+0x3e68+slot*0xf0
    a=[rng.randint(0,19) for _ in range(50)]
    a[0]=2;a[2]=case%3;a[3]=a[4]=4;a[5]=(-64,-1,0,64)[case%4]
    a[6]=case%4;a[7]=rng.choice([1,7,15]);a[11]=case%6
    a[12]=rng.choice([-2,-1,0,2,7]);a[16]=case%5;a[17]=19
    a[18]=rng.choice([0x4c00,0x4d02,0x4e02,0x4c12,0x4f12]);a[20]=slot
    a[21]=a[22]=144;a[23]=a[24]=a[25]=case%4;a[26]=12;a[27]=case%4
    a[29]=4;a[30]=3;a[33]=0;a[34]=0;a[38]=0x404;a[39]=0;a[40]=5
    a[41]=case%8;a[42]=(case+1)%5;a[44]=1;a[46]=(case+3)%8
    h.write(actor,struct.pack('<50i',*a));h.w64(field+0x9a68,field+0xc68)
    h.w32(ctrl+0x84,2);h.write(ctrl+0x88,struct.pack('<f',7.25));h.write(ctrl+0x94,struct.pack('<f',1.5));h.w8(ctrl+0x1a,1)
    if case<256:
        queue=[([0x40,0x41,0x42,0x43,0x44]+list(range(0x80,0x8e)))[case%19]]
        symbol='_ZN10FieldClass15SetCharaCommandEPiib';args=[actor,queue[0],0]
    else:
        queue=([0x86,0x83,0x42,0x87,0x10],[0x86,0x87,0x82],[0x83,0x86,0x42],[0x86,0x87,0x80,0x81])[case%4]
        a[34]=len(queue);h.w32(actor+34*4,len(queue));h.write(field+0x7a68+slot*128,struct.pack('<32i',*(queue+[0]*(32-len(queue)))))
        symbol='_ZN10FieldClass14MoveCharaEventEPi';args=[actor]
    h.null_hits.clear();h.call(symbol,field,*args)
    assert not h.calls,h.call_names()
    assert not h.null_hits,h.null_hits
    out=struct.unpack('<50i',h.read(actor,200));seq=h.r32(ctrl+0x84,True)
    phase,=struct.unpack('<f',h.read(ctrl+0x88,4));rate,=struct.unpack('<f',h.read(ctrl+0x94,4))
    rows.append([int(case>=256),len(queue),*queue,*a,*out,seq,phase,rate])
payload=('SERAPH_ACTOR_POSE_ARM_V1\n'+' '.join(map(str,c))+'\n'+' '.join(map(str,t))+'\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(p/'tests/fixtures/field_actor_pose_arm.txt').write_bytes(payload)
(p/'reports/actor-pose-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=len(rows),native_helpers=list(helpers),prescribed_services=[],scope='256 native SetCharaCommand pose/flag records and64 MoveCharaEvent ticks executing SetNextCharaCommand chains. Full50 actor words and sequence/phase/rate; no helper stubs, clean NULL guard. No collision, queue completion/RNG or whole-frame claim.'),indent=2)+'\n')
print('Exported',len(rows),'original actor pose/flag records')
