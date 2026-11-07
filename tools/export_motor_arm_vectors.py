"""Actor motor, destination and animation clock ARM contracts.

Pass --wrap-output PATH for the seam vectors. The flat export is separate.
"""
import argparse
from pathlib import Path
import hashlib,json,random,struct,sys
project=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--wrap-output',type=Path)
wrap_output=parser.parse_args().wrap_output
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness
library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('MoveCharaActionOfWalk','GetLayerOfPosition','UpdateCharaAnimeDir',
 'MtxAnmCtrl4Exec','MtxAnmCtrl10SetAnimeID','GetAfterPositionOfWalk','CompressPosition','CompressToCell',
 'CommandTo','SetCharaAction','CalcCharaAnimeSpeed','MATH_'),null_guard=True)
def sym(fragment):
    matches=[s for s in h.syms if s.startswith('_ZN10FieldClass') and s.endswith(fragment)]
    assert len(matches)==1,matches
    return matches[0]
MOTOR=sym('15MoveCharaActionEPi');AFTER=sym('16GetAfterPositionEPi');COMMAND=sym('15SetCharaCommandEPiib')
field=h.alloc(0x10000);game=h.alloc(0x60000);constants=h.alloc(256);types=h.alloc(64)
layer=h.alloc(40);tiles=h.alloc(128);sheets=h.alloc(8);sheet=h.alloc(8);chip=h.alloc(16)
h.set_applet(game);h.w64(game+0x44c90,constants);h.w64(field+0xfbc8,types)
h.w32(field+0xdc18,8);h.w32(field+0xdc1c,8);h.w32(field+0xdc38,1);h.w64(field+0xdc40,layer)
h.w8(layer,1);h.w64(layer+16,tiles);h.w64(field+0xdaf0,sheets);h.w64(sheets,sheet);h.w64(sheet,chip)
c=bytearray(256);c[0x32:0x35]=bytes([0,8,8]);c[0x37:0x3f]=bytes([12,10,8,6,4,3,2,1]);c[0x42:0x49]=bytes([0,3,7,12,19,31,45]);c[0x4a:0x50]=bytes([8,16,24,32,40,48])
t=bytes([0,1,0,1,5,9,13,0,1,2,3]);h.write(constants,c);h.write(types,t)
actor=field+0xc68;ctrl=field+0x3e68;rng=random.Random(20260928);rows=[]
def run(s,*args):
    h.null_hits.clear();result=h.call(s,field,*args)
    assert not h.calls,h.call_names()
    assert not h.null_hits,h.null_hits
    return result
if wrap_output:
    for direction,(x,y) in enumerate(((4,0),(4,7),(0,4),(7,4))):
        for size in (8,1):
            width,height=(8,size) if direction<2 else (size,8)
            h.w32(field+0xdc18,width);h.w32(field+0xdc1c,height)
            wrap_x,wrap_y=int(direction>=2),int(direction<2)
            h.w8(layer+3,wrap_x);h.w8(layer+4,wrap_y)
            a=[0]*50
            a[0],a[3],a[4],a[7]=125,x%width,y%height,2
            a[11],a[12],a[18],a[26],a[29],a[30]=1,3,0xc43,6,3,1
            a[21],a[22]=a[3]*32+16,a[4]*32+16
            a[38],a[40],a[41],a[42],a[44],a[46]=a[3]|a[4]<<8,5,4,3,1,3
            h.write(actor,struct.pack('<50i',*a));h.write(ctrl,bytes(0xf0))
            h.w32(ctrl+0x84,2);h.write(ctrl+0x94,struct.pack('<f',0.5));h.w8(ctrl+0x1a,1)
            run(COMMAND,actor,direction,0)
            for _ in range(6):
                before=struct.unpack('<50i',h.read(actor,200))
                seq=h.r32(ctrl+0x84,True)
                phase,=struct.unpack('<f',h.read(ctrl+0x88,4))
                rate,=struct.unpack('<f',h.read(ctrl+0x94,4))
                destination=run(AFTER,actor)
                active=run(MOTOR,actor)&1
                after=struct.unpack('<50i',h.read(actor,200))
                seq_out=h.r32(ctrl+0x84,True)
                phase_out,=struct.unpack('<f',h.read(ctrl+0x88,4))
                rate_out,=struct.unpack('<f',h.read(ctrl+0x94,4))
                rows.append([width,height,wrap_x,wrap_y,seq,phase,rate,*before,destination,active,*after,seq_out,phase_out,rate_out])
    payload=('SERAPH_MOTOR_WRAP_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
    wrap_output.write_bytes(payload)
    print('Exported',len(rows),'wrapped ARM motor ticks',hashlib.sha256(payload).hexdigest())
    sys.exit(0)
for case in range(576):
    a=[0]*50;a[0]=125;a[1]=0;a[3]=case%8;a[4]=(case//8)%8;a[6]=case%4;a[7]=2
    a[11]=1;a[12]=rng.choice([-2,-1,0,3,6]);a[15]=0;a[16]=2;a[17]=case%13
    a[18]=rng.choice([0xc43,0xc41,0xd43,0xe43,0xc53]);a[21]=a[3]*32+16;a[22]=a[4]*32+16
    a[23]=a[24]=case%4;a[25]=(case//4)%4;a[26]=rng.choice([0,1,2,3,6,9]);a[29]=3
    a[30]=[1,2,2,3,6,9][case%6];a[38]=a[3]|a[4]<<8;a[40]=5;a[41]=4;a[42]=3;a[44]=1;a[46]=3
    phase=rng.choice([0.0,0.5,7.25,100.0]);rate=rng.choice([0.5,1.0,1.5]);enabled=case%3!=0
    h.write(actor,struct.pack('<50i',*a));h.w32(ctrl+0x84,2);h.write(ctrl+0x88,struct.pack('<f',phase));h.write(ctrl+0x94,struct.pack('<f',rate));h.w8(ctrl+0x1a,enabled)
    command=-1 if case<384 else [0,1,2,3,16,17,18,19,144][case%9]
    if command>=0:run(COMMAND,actor,command,0)
    destination=run(AFTER,actor)
    active=run(MOTOR,actor)&1
    out=struct.unpack('<50i',h.read(actor,200));seq=h.r32(ctrl+0x84,True)
    phase_out,=struct.unpack('<f',h.read(ctrl+0x88,4));rate_out,=struct.unpack('<f',h.read(ctrl+0x94,4))
    rows.append([command,int(enabled),phase,rate,*a,destination,active,*out,seq,phase_out,rate_out])
payload=('SERAPH_MOTOR_ARM_V1\n'+' '.join(map(str,c))+'\n'+' '.join(map(str,t))+'\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(project/'tests/fixtures/field_motor_arm.txt').write_bytes(payload)
(project/'reports/field-motor-arm.json').write_text(json.dumps({'binary_sha256':digest,'cases':len(rows),'seed':20260928,
 'fixture_sha256':hashlib.sha256(payload).hexdigest(),'native_helpers':list(h.native),'prescribed_services':[],
 'scope':'Original GetAfterPosition + MoveCharaAction flat one-layer no-wrap geometry, including direction updates, real SetAnimeID/Exec scalar state, and 192 full keyboard command setups. No helper stubs; NULL guard required clean. Excludes jump, elevation, wrap, layer changes and full controller resource allocation.'},indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'original actor motor/animation cases without helper stubs')
