"""Original actor initialization/appearance, with image/controller and RNG seams.

No effect7/72 research. Writes only FFSeraph fixtures/reports; FFOracle is imported
read-only. Every original run enables the release NULL guard.
"""
from pathlib import Path
import hashlib
import json
import random
import struct
import sys

project=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness

library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('CompressPosition','GetBuffToWordPci','SetCharaCommand',
    'CommandToMoveDir','CommandToFrequency','CommandToAlpha','CommandToSpeed','SetCharaAction',
    'SetCharaAppear','SetCharaHide','IsCharaFlags','GetEventID','GetCharaOfEventID','MATH_'),null_guard=True)
def symbol(fragment):
    names=[s for s in h.syms if s.startswith('_ZN10FieldClass') and fragment in s]
    assert len(names)==1,names
    return names[0]
INIT=symbol('9InitCharaEv');EVENT=symbol('20InitEventDataOfChara');APPEAR=symbol('14SetCharaAppear');HIDE=symbol('12SetCharaHide')
UPDATE=symbol('17UpdateEventAppearEib');LOAD=symbol('14LoadCharaImageEPiii');INDEX=symbol('14EventIDToIndex')
RAND='_ZN9GameClass4RandEi';ANIME='_ZN10MtxAnmCtrl10SetAnimeIDEi'
field=h.alloc(0x10000);game=h.alloc(0x60000);constants=h.alloc(0x100);types=h.alloc(128);event=h.alloc(64);table=h.alloc(8)
h.set_applet(game);h.w64(game+0x44c90,constants);h.w64(field+0xfbc8,types);h.w64(field+0xf3e0,table);h.w64(table,event)
c=bytearray(256);c[0x35]=3;c[0x41]=2;c[0x59]=16;c[0x49]=1;c[0x51]=4
c[0x42:0x4a]=bytes([0,3,7,12,19,31,45,61]);c[0x4a:0x50]=bytes([8,16,24,32,40,48])
t=bytes([0,2,0,1,5,9,13,0,1,2,3,0,17,21,25,29,3,2,1,0])
h.write(constants,c);h.write(types,t)
base=field+0xc68;rows=[];counts={};rng=random.Random(20260928);calls={}
def record(kind,values):
    rows.append([kind,*values]);counts[kind]=counts.get(kind,0)+1
def words(ptr):return list(struct.unpack('<50i',h.read(ptr,200)))
def put(ptr,w):h.write(ptr,struct.pack('<50i',*w))
def run(name,*args):
    h.null_hits.clear();h.call(name,field,*args)
    assert not h.null_hits,h.null_hits
    assert set(h.call_names())<={LOAD,INDEX,RAND,ANIME},h.call_names()
    for call in h.call_names():calls[call]=calls.get(call,0)+1
h.write(base,bytes(12800));run(INIT)
defaults=[words(base+i*200) for i in range(64)]
for i,w in enumerate(defaults):record('I',[i,*w])
for case in range(448):
    slot=case%64;ptr=base+slot*200
    for i in range(64):put(base+i*200,defaults[i]);h.w32(base+i*200,1000+i)
    a=defaults[slot][:]
    a[0]=100;a[1]=7;a[2:6]=[case%2,3,5,0];a[6]=a[24]=case%4;a[25]=3-case%4
    a[7]=rng.choice([0,1,8,19]);a[15]=case%4;a[16]=case%8;a[42]=case%8
    a[17]=11;a[18]=rng.choice([0x443,0x4c43,0x4d43,0x4e43,0x4c47,0x4c57])
    a[28]=81;a[29]=case%6;a[30]=case%10;a[33]=3;a[34]=9;a[38]=(case%2)<<20|5<<8|3
    a[39]=case%2;a[44]=rng.choice([0,1,5,17]);a[45]=rng.choice([0,2,23])
    animations=[];draws=[];loads=[]
    def anime(args):
        assert args[0]==field+0x3e68+slot*0xf0
        animations.append(h.s32(args[1]))
        # Explicit SetAnimeID seam resets phase; native SetCharaAction must
        # restore the old phase only when actor flag16 requests preservation.
        h.w32(args[0]+0x88,0)
        return 0
    def random_value(args):
        n=h.s32(args[1]);draws.append(n);assert n>=0
        return (case*7)%n if n else 0
    def load(args):
        assert args[1]==ptr;loads.extend([h.s32(args[2]),h.s32(args[3])]);h.w32(ptr+4,7);return 0
    h.retval[ANIME]=anime;h.retval[RAND]=random_value;h.retval[LOAD]=load;h.retval[INDEX]=lambda args: 12
    header=bytearray(63);header[:2]=(100).to_bytes(2,'big');header[2:4]=bytes([2,4]);header[6]=case%4
    header[40:47]=bytes([2,1,0,0,19,0,case%2]);header[51:61]=bytes([4,1,case%4,case%8,case%8,3,2,2,case%8,case%2])
    h.write(event,header)
    if case<128:
        kind='E';a[0]=-1
    elif case<256:kind='A'
    elif case<384:kind='H'
    else:kind='U';header[7]=case%3==0;h.write(event,header)
    put(ptr,a)
    ctrl=field+0x3e68+slot*0xf0
    h.w32(ctrl+0x84,51);h.w32(ctrl+0x88,52);h.w32(ctrl+0x94,0)
    if kind=='E':run(EVENT,event)
    elif kind=='A':run(APPEAR,ptr)
    elif kind=='H':run(HIDE,ptr)
    else:run(UPDATE,0,case%2)
    assert len(animations)<=1 and len(draws)<=1
    record(kind,[slot,case%2,*a,*header,*words(ptr),len(draws),draws[0] if draws else -1,
        len(animations),animations[0] if animations else -1,h.r32(ctrl+0x84),h.r32(ctrl+0x88),h.r32(ctrl+0x94)])
payload=('SERAPH_ACTOR_ARM_V1\n'+' '.join(map(str,c))+'\n'+' '.join(map(str,t))+'\n'+
    '\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode()
(project/'tests/fixtures/field_actor_arm.txt').write_bytes(payload)
report={'binary_sha256':digest,'seed':20260928,'cases':counts,'total':len(rows),
 'fixture_sha256':hashlib.sha256(payload).hexdigest(),'native_helpers':list(h.native),
 'prescribed_service_calls':calls,'null_guard':'enabled; all runs require zero low-address accesses',
 'scope':'Original InitChara, InitEventDataOfChara, appearance/hide and indexed UpdateEventAppear. Full 50-word actor state compared. Native command/action scalar and animation selection paths execute. Image assignment, event index, controller SetAnimeID (records sequence and resets phase) and bounded random result are explicit seams. No autonomous movement, renderer, global RNG stream or opening effect lifecycle.'}
(project/'reports/field-actors-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print('Exported',len(rows),'actor cases:',counts)
