"""Original sound reservation and fresh SetMessage state; platform font/parser seam."""
from pathlib import Path
import hashlib,json,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness,STACK,STACK_SZ
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('GetBuffToWord','ReserveSE','InitMessageInfo','MATH_'),null_guard=True)
field,game,packet,result,constants,font=[h.alloc(n) for n in (0x10000,0x60000,16,80,512,64)]
cell=h.set_applet(game);h.w64(cell+8,font);h.w64(game+0x44c90,constants)
def symbol(fragment):
    found=[s for s in h.syms if fragment in s];assert len(found)==1,(fragment,found);return found[0]
rows=[]
for case in range(128):
    h.write(field,bytes(0x10000));h.write(game,bytes([0x3d])*0x60000)
    code=0x36 if case%4 else 0x38;mask=(0,1,127,255)[case%4];operand=case%32 if mask else case*31-400
    value=case*65531-700;h.w32(field+0xe9ac+(operand if mask else 0)*4,value)
    h.write(packet,bytes([code,mask])+struct.pack('>h',operand));h.write(result,bytes([0x5a])*80)
    old_field=h.read(field,0x10000);old_game=h.read(game,0x60000)
    h.null_hits.clear();h.call('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
    assert not h.calls and not h.null_hits,(h.call_names(),h.null_hits)
    assert h.read(field,0x10000)==old_field and h.read(result,80)==bytes([0x5a])*80
    new=bytearray(h.read(game,0x60000))
    for off,size in [(0xb0+0x14,4),(0xb0+8,4),(0xb0+1,1),(0xb0+0x1d,1)]:new[off:off+size]=old_game[off:off+size]
    assert new==old_game
    rows.append([code,mask,operand,value,h.r32(game+0xb0+0x14,True),h.r32(game+0xb0+8,True),h.r8(game+0xb0+1),h.r8(game+0xb0+0x1d)])
sound=('SERAPH_SOUND_EFFECT_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(p/'tests/fixtures/field_sound_effect_arm.txt').write_bytes(sound)
get=symbol('GetMessageDataEii');name=symbol('GetMessageNameDataEii');count=symbol('CalcStrLineCount');parse=symbol('CreateStrParseMessage')
h.retval[get]=h.alloc(16);h.retval[name]=h.alloc(16);h.retval['_Z7_MALLOCi']=lambda a:h.alloc(a[0]);rows=[];calls=set()
for case in range(64):
    h.write(field,bytes(0x10000));h.write(game,bytes(0x60000));h.w64(game+0x44c90,constants);h.w32(game+12,2)
    c=bytearray(512);c[0x6e]=(0,7)[case%2];c[0x70]=(1,2,3,4)[case%4];h.write(constants,c)
    n=case%9+1;strings=[h.alloc(16) for _ in range(n)]
    for i,s in enumerate(strings):h.write(s,('line'+str(i)+'\0').encode())
    h.retval[count]=n
    def parsed(a):
        assert a[4]>=0x20000000,'parser must receive an allocated line array'
        for i,s in enumerate(strings):h.w64(a[4]+i*8,s)
        return 0
    h.retval[parse]=parsed
    default=case//2%2;style=case%5;close=case*3-20;align=0x11;flags=(2,6,15)[case%3];show=case%2
    h.w64(STACK+STACK_SZ-0x1000,default);h.w64(STACK+STACK_SZ-0x1000+8,0)
    h.null_hits.clear();h.call('_ZN10FieldClass10SetMessageEiiiiiiibb',field,0,50,show,close,style,align,flags)
    assert not h.null_hits,h.null_hits
    calls.update(h.call_names());w=struct.unpack('<12i',h.read(field+0x340,48))
    assert h.r64(field+0x378)==h.retval[name]
    assert h.r64(field+0x370)>=0x20000000,'message must own an allocated line array'
    for i,s in enumerate(strings):assert h.r64(h.r64(field+0x370)+i*8)==s
    rows.append([c[0x6e],c[0x70],n,close,style,align,flags,default,show,*w])
setup=('SERAPH_MESSAGE_SETUP_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(p/'tests/fixtures/field_message_setup_arm.txt').write_bytes(setup)
(p/'reports/field-message-setup-arm.json').write_text(json.dumps(dict(binary_sha256=digest,sound_fixture_sha256=hashlib.sha256(sound).hexdigest(),message_fixture_sha256=hashlib.sha256(setup).hexdigest(),sound_cases=128,message_cases=64,sound_prescribed_services=[],message_prescribed_services=sorted(calls),scope='Sound MoveScript/ReserveSE native; all unrelated game/field/script-result memory preserved, no stubs. Fresh SetMessage and InitMessageInfo native; prescribed message lookup/font parsing/count/memory services, verifies original twelve scalar words, line/speaker ownership and default-style order. Append excluded explicitly. Clean NULL guards.'),indent=2)+'\n')
print('Exported128 native sound reservations and64 original message setups')
