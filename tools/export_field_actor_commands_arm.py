"""Original MoveScript0x68 setup and actor-local queue ticks, not global scheduling."""
from pathlib import Path
import hashlib,json,random,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('_ZN10FieldClass','MtxAnmCtrl4Exec','MtxAnmCtrl10SetAnimeID','MATH_')
h=ArmHarness(str(library),native=helpers,null_guard=True)
field,game,packet,result,constants,types=[h.alloc(n) for n in (0x10000,0x60000,256,80,256,64)]
layer,tiles,sheets,sheet,chip=[h.alloc(n) for n in (40,128,8,8,16)]
h.set_applet(game);h.w64(game+0x44c90,constants)
c=bytearray(256);c[0x32:0x35]=bytes([0,8,8]);c[0x37:0x3f]=bytes([12,10,8,6,4,3,2,1]);c[0x40]=5
c[0x42:0x49]=bytes([0,3,7,12,19,31,45]);c[0x4a:0x50]=bytes([8,16,24,32,40,48])
t=bytes([0,1,0,1,5,9,13,0,1,2,3]);h.write(constants,c);h.write(types,t)
rng=random.Random(20261001);rows=[]
def run(name,*args):
    h.null_hits.clear();h.call(name,field,*args)
    assert not h.calls,h.call_names()
    assert not h.null_hits,h.null_hits
for case in range(128):
    h.write(field,bytes(0x10000));h.w64(field+0xfbc8,types)
    h.w32(field+0xdc18,8);h.w32(field+0xdc1c,8);h.w32(field+0xdc38,1);h.w64(field+0xdc40,layer)
    h.w8(layer,1);h.w64(layer+16,tiles);h.w64(field+0xdaf0,sheets);h.w64(sheets,sheet);h.w64(sheet,chip)
    for i in range(64):h.w32(field+0xc68+i*200,-1);h.w32(field+0xc68+i*200+80,i)
    slot=(0,7,63)[case%3];actor=field+0xc68+slot*200;ctrl=field+0x3e68+slot*0xf0
    a=[0]*50;a[0]=8;a[1]=3;a[3]=a[4]=4;a[6]=case%4;a[7]=2;a[11]=1
    a[12]=a[41]=a[46]=rng.choice([0,2,3]);a[15]=0;a[16]=2;a[17]=1
    a[18]=rng.choice([0x4c00,0x4d02,0x4e02,0x4c12]);a[19]=8;a[20]=slot;a[21]=a[22]=144
    a[23]=a[24]=a[25]=case%4;a[26]=12;a[28]=77;a[29]=4 if case%4==0 else 2
    a[30]=[1,2,3,6][case%4];a[33]=3;a[34]=6;a[38]=0x404;a[40]=5;a[42]=2;a[44]=1
    h.write(actor,struct.pack('<50i',*a));h.w64(field+0x9a68,field+0xc68)
    h.w32(ctrl+0x84,2);h.write(ctrl+0x88,struct.pack('<f',7.25));h.write(ctrl+0x94,struct.pack('<f',1.5));h.w8(ctrl+0x1a,1)
    h.write(field+0x7a68+slot*128,struct.pack('<32i',*range(100,132)))
    frequency=4 if case%3 else 2;flags=(case%4)| (4 if case%2 else 0);count=[1,2,14,32][case//4%4]
    commands=[case%4]*count;operand=7 if flags&4 else 8;h.w32(field+0xe9ac+operand*4,8)
    h.write(packet,bytes([0x68,operand,frequency,flags,count]+commands));h.write(result,bytes(80));h.w32(result+8,10)
    before_result=h.read(result,80)
    run('_ZN10FieldClass10MoveScriptEPcPi',packet,result)
    assert h.read(result,80)==before_result
    ticks=case%4
    for _ in range(ticks):run('_ZN10FieldClass14MoveCharaEventEPi',actor)
    out=struct.unpack('<50i',h.read(actor,200));queue=struct.unpack('<32i',h.read(field+0x7a68+slot*128,128))
    seq=h.r32(ctrl+0x84,True);phase,=struct.unpack('<f',h.read(ctrl+0x88,4));rate,=struct.unpack('<f',h.read(ctrl+0x94,4))
    # Store all input/output words, never a model-derived expected result.
    rows.append([frequency,flags,operand,count,*commands,ticks,*a,*out,*queue,seq,phase,rate])
payload=('SERAPH_ACTOR_COMMANDS_ARM_V1\n'+' '.join(map(str,c))+'\n'+' '.join(map(str,t))+'\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(p/'tests/fixtures/field_actor_commands_arm.txt').write_bytes(payload)
(p/'reports/actor-commands-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=len(rows),native_helpers=list(helpers),prescribed_services=[],scope='Native MoveScript0x68 followed by0..3 MoveCharaEvent ticks, including literal/work target, all 50 actor words, 32 command words and scalar animation controller. Replacement while state4, flags, frequency, queue lengths1/2/14/32. Noncollidable flat actors; no helper stubs, clean NULL guard. Queue completion/RNG and global frame/scheduler excluded.'),indent=2)+'\n')
print('Exported',len(rows),'original actor command setups')
