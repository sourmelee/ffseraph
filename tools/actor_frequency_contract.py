"""Original command-family proof for the source-delegated actor frequency owner.

The portable contract's alpha label contradicts CommandToFrequency and the
original command dispatch. Capture synthetic full actor/controller states using
named original functions. Never alter Oracle/Smith or export retail packets.
"""
import itertools
import random
import struct
import sys
sys.dont_write_bytecode=True
from battle_capability_census import R,git,sha,write
ORACLE='10d02645de06db1880a7a95488c8aeeff42ece88'
BINARY='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'

def main():
    raw=git(R.parent/'Python','show',ORACLE+':tools/arm_harness.py')
    helper=R.parent/'Python/tools/arm_harness.py'
    assert helper.read_bytes().replace(b'\r\n',b'\n')==raw.replace(b'\r\n',b'\n')
    sys.path[:0]=[str(R/'build/arm-oracle-deps'),str(helper.parent)]
    from arm_harness import ArmHarness
    binary=R.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so';assert sha(binary.read_bytes())==BINARY
    h=ArmHarness(str(binary),native=('_ZN10FieldClass','MtxAnmCtrl10SetAnimeID','MtxAnmCtrl4Exec','MATH_'),null_guard=True)
    field,game,constants,types=[h.alloc(n) for n in [0x10000,0x60000,256,64]]
    layers,tiles,sheets,sheet,chip=[h.alloc(n) for n in [120,256,8,8,16]]
    h.set_applet(game);h.w64(game+0x44c90,constants)
    c=bytearray(256);c[0x32:0x35]=bytes([0,8,8]);c[0x37:0x3f]=bytes([12,10,8,6,4,3,2,1]);c[0x40]=5
    c[0x42:0x49]=bytes([0,3,7,12,19,31,45]);c[0x4a:0x50]=bytes([8,16,24,32,40,48]);c[0x57:0x5a]=bytes([0,5,3])
    t=bytes([0,1,0,1,5,9,13,0,1,2,3]);h.write(types,t)
    retail=(R.parent/'Android/proper_obb/field_constant.dat').read_bytes()
    profiles=[(0,5),(2,8),(255,0),(retail[0x3f],retail[0x40])]
    rows=['SERAPH_ACTOR_FREQUENCY_ARM_V1',' '.join(map(str,c)),' '.join(map(str,t))]
    rng=random.Random(20261105);counts={'O':0,'Q':0,'V':0,'H':0}
    def row(kind,values):rows.append(kind+' '+' '.join(map(str,values)));counts[kind]+=1
    frequency=next(s for s in h.syms if '18CommandToFrequencyEiii' in s)
    alpha=next(s for s in h.syms if '14CommandToAlphaEii' in s)
    audit=[]
    h.write(constants,c)
    for cmd in [*range(0x20,0x25),*range(0x2a,0x2e)]:
        f=h.s32(h.call(frequency,field,2,1,cmd));a=h.s32(h.call(alpha,field,2,cmd))
        row('H',[cmd,f,a]);audit.append(dict(command=cmd,frequency=f,alpha=a))
    # Full original command execution, all50 actor words and unchanged controller.
    edge=[-2147483648,-1,0,1,2,3,4,5,6,7,8,9,127,128,254,255,256,257,2147483646,2147483647]
    for case,(cmd,old,profile,variant) in enumerate(itertools.product(range(0x20,0x25),edge,range(4),range(4))):
        h.write(field,bytes(0x10000));h.w64(field+0xfbc8,types);c[0x3f],c[0x40]=profiles[profile];h.write(constants,c)
        slot=[0,7,31,63][variant];actor=field+0xc68+slot*200;ctrl=field+0x3e68+slot*0xf0
        a=[rng.randrange(20) for _ in range(50)]
        a[0]=8;a[2]=0;a[3]=a[4]=4;a[5]=[0,32,64,-1][variant];a[6]=variant;a[7]=7;a[11]=2
        a[12]=[-2,-1,2,7][variant];a[16]=old;a[17]=19;a[18]=[0x4c02,0x4d02,0x4c12,0x4e02][variant]
        a[20]=slot;a[21]=a[22]=144;a[23]=a[24]=a[25]=variant;a[26]=12;a[27]=3;a[29]=4;a[30]=variant
        a[33]=a[34]=0;a[38]=0x404;a[39]=0;a[40]=5;a[41]=2;a[42]=[0,1,-1,2147483647][variant];a[44]=1;a[46]=3
        h.write(actor,struct.pack('<50i',*a));h.w32(ctrl+0x84,2);h.write(ctrl+0x88,struct.pack('<f',7.25));h.write(ctrl+0x94,struct.pack('<f',1.5));h.w8(ctrl+0x1a,1)
        h.null_hits.clear();h.call('_ZN10FieldClass15SetCharaCommandEPiib',field,actor,cmd,0)
        assert not h.calls and not h.null_hits
        out=list(struct.unpack('<50i',h.read(actor,200)));assert out[27]==a[27] and out[30]==0
        row('O',[c[0x3f],c[0x40],cmd,*a,*out,h.r32(ctrl+0x84,True),h.r32(ctrl+0x88),h.r32(ctrl+0x94)])
    # Entire valid retail level domain, for the metadata-only sibling census.
    c[0x3f],c[0x40]=retail[0x3f],retail[0x40];h.write(constants,c)
    for old in range(c[0x40]):
      for base in range(c[0x40]):
       for cmd in range(0x20,0x25):
        value=h.s32(h.call(frequency,field,old,base,cmd));row('V',[old,base,cmd,value])
    # Coupled zero-action chains, including a prior airborne action and pause gates.
    for case in range(128):
        h.write(field,bytes(0x10000));h.w64(field+0xfbc8,types);h.write(constants,c)
        h.w32(field+0xdc18,8);h.w32(field+0xdc1c,8);h.w32(field+0xdc38,1);h.w64(field+0xdc40,layers)
        h.w8(layers,1);h.w64(layers+16,tiles);h.w64(field+0xdaf0,sheets);h.w64(sheets,sheet);h.w64(sheet,chip)
        h.w64(field+0x9a68,field+0xc68)
        slot=1;actor=field+0xc68+200;ctrl=field+0x3e68+0xf0
        q=[[0x20,0x21,0x22,0x24,0x10],[0x23,0x20,0x20,0x20,0x10],[0x21,0x21,0x24,0x10],[0x24,0x22,0x21,0x10]][case%4]
        a=[0]*50;a[0]=8;a[3]=a[4]=4;a[5]=0;a[7]=7;a[11]=2;a[12]=2;a[16]=case%c[0x40];a[18]=0x4c02
        a[20]=slot;a[21]=a[22]=144;a[23]=a[24]=a[25]=case%4;a[27]=3;a[28]=10;a[29]=4;a[30]=4 if case&4 else 0
        a[33]=0;a[34]=len(q);a[38]=0x404;a[39]=0;a[40]=5;a[41]=2;a[42]=(case+1)%c[0x40];a[46]=3
        h.write(actor,struct.pack('<50i',*a));h.write(field+0x7a68+128,struct.pack('<32i',*(q+[0]*(32-len(q)))))
        h.w32(ctrl+0x84,2);h.write(ctrl+0x88,struct.pack('<f',7.25));h.write(ctrl+0x94,struct.pack('<f',1.5));h.w8(ctrl+0x1a,1)
        h.null_hits.clear();h.call('_ZN10FieldClass14MoveCharaEventEPi',field,actor)
        assert not h.calls and not h.null_hits
        out=list(struct.unpack('<50i',h.read(actor,200)))
        row('Q',[len(q),*q,*a,*out,h.r32(ctrl+0x84,True),h.r32(ctrl+0x88),h.r32(ctrl+0x94)])
    target=R/'tests/fixtures/actor_frequency_arm_155.txt';target.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
    paths=['tools/arm_harness.py','docs/development/contract_ffseraph_event_vm.md','docs/formats/events.md','docs/formats/field_constant.md','ffd/field/chara_draw.py']
    write(R/'reports/actor-frequency-authority-155.json',dict(oracle_head=ORACLE,adoption='Source-delegated ordinary actor frequency command family; no global pin move',
        authority=[dict(path=p,commit=ORACLE,sha256=sha(git(R.parent/'Python','show',ORACLE+':'+p))) for p in paths],
        original_binary_sha256=BINARY,decoded_source=dict(path='../Decomp/Functions/libjniproxy_c.c',sha256=sha((R.parent/'Decomp/Functions/libjniproxy_c.c').read_bytes())),
        named_native_functions=['FieldClass::CommandToFrequency','FieldClass::CommandToAlpha','FieldClass::SetCharaCommand','FieldClass::MoveCharaEvent'],
        cases=counts,recorded_top_level_original_calls_per_export=counts['O']+counts['Q']+counts['V']+2*counts['H'],prior_audit_top_level_original_calls=30,
        fixture_sha256=sha(target.read_bytes()),retail_constants_sha256=sha(retail),retail_frequency_min=retail[0x3f],retail_frequency_levels=retail[0x40],
        documentation_contradiction=dict(path='docs/formats/events.md',line=48,claim='0x20..0x24 alpha / 0x2a..0x2d animation frequency',
            observed='0x20..0x24 movement frequency; 0x2a..0x2d alpha; original source and named native calls agree',synthetic_cross_checks=audit,
            original_behavior_uncertain=False,oracle_modified=False),null_hits=0,prescribed_services=[],controller_initial=dict(sequence=2,phase=7.25,rate=1.5,enabled=True),
        scope='Mode0 queued commands; complete50-word direct states, one MoveCharaEvent pass/chain, controller scalars and retail scalar-domain matrix',
        limits=['No whole-scene admission from a property-subsequence pass','Queue completion RNG and other command families remain separate'],genuine_re_blockers=[]))
    print(counts)

if __name__=='__main__':main()
