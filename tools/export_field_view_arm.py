"""Native camera selection, immediate oblique and map option0x200 contracts."""
from pathlib import Path
import hashlib, json, struct, sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('GetCharaOfEventID','SetLookChara','GetBuffToWord','SetOblique','IsObliqueActive','IsMapFlags','MATH_')
h=ArmHarness(str(library),native=helpers,null_guard=True)
field,game,packet,result,constants=h.alloc(0x10000),h.alloc(0x60000),h.alloc(32),h.alloc(80),h.alloc(256)
h.set_applet(game);h.w64(game+0x44c90,constants)
rows=[]
def run(data,allowed):
    h.write(packet,data);h.write(result,bytes([0x5a])*80)
    before=h.read(field,0x10000);actors=h.read(field+0xc68,64*200)
    h.null_hits.clear();h.call('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
    assert not h.calls,h.call_names()
    assert not h.null_hits,h.null_hits
    assert h.read(field+0xc68,64*200)==actors
    assert h.read(result,80)==bytes([0x5a])*80
    after=bytearray(h.read(field,0x10000))
    for at,n in allowed:after[at:at+n]=before[at:at+n]
    assert after==before
for case in range(64):
    h.write(field,bytes(0x10000))
    mask=(0,1,0xfe,0xff)[case%4];operand=(0,8,125,255)[case//4%4]
    work=(-1,-17,255,8)[case//16];target=work if mask&1 else operand
    slot=-1 if case%7==0 else 5 if target==-1 else (0,17,63)[case%3]
    for i in range(64):h.w32(field+0xc68+i*200,1000+i);h.w32(field+0xc68+i*200+80,i)
    assigned=case*17-200;old=case-33
    if slot>=0:
        h.w32(field+0xc68+slot*200,target);h.w32(field+0xc68+slot*200+80,assigned)
        if slot in (5,17):h.w32(field+0xc68+63*200,target)
    h.w32(field+0xe9ac+operand*4,work);h.w32(field+0x9d78,old)
    run(bytes((0x1b,mask,operand)),[(0x9d78,4),(0xf46c,40)])
    rows.append(' '.join(map(str,('C',mask,operand,work,slot,assigned,old,h.r32(field+0x9d78,True)))))
for case in range(64):
    h.write(field,bytes(0x10000));angle=(0,40,70,90,127,128,200,255)[case%8]
    minimum=(0,20,90,200)[case//8%4];maximum=(90,255,60,30)[case//16]
    h.w8(constants+0x9a,minimum);h.w8(constants+0x9b,maximum)
    before=[case-17,case+3,-case,case*2,case+1];h.write(field+0xfa00,struct.pack('<5i',*before))
    wait=(0,1,128,255)[case%4]
    run(bytes((0x43,angle,0,0,wait)),[(0xfa00,20)])
    expected=struct.unpack('<5i',h.read(field+0xfa00,20))
    rows.append(' '.join(map(str,('O',angle,wait,minimum,maximum,*before,*expected))))
for case in range(64):
    h.write(field,bytes(0x10000));flags=(0xdeadbeef ^ (case*0x10001))&0xffffffff;mirror=case%2
    selector=(0,0x40,0xfc00,0xfc40)[case%4];value=(0,0x200,0xffff,0x40)[case//4%4]
    h.w32(field+0xdc28,flags);h.w8(field+0xdc33,mirror)
    run(bytes((0x64,))+struct.pack('>HH',selector,value),[(0xdc28,4),(0xdc33,1)])
    rows.append(' '.join(map(str,('M',selector,value,flags,mirror,h.r32(field+0xdc28),h.r8(field+0xdc33)))))
payload=('SERAPH_FIELD_VIEW_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(p/'tests/fixtures/field_view_arm.txt').write_bytes(payload)
(p/'reports/field-view-arm.json').write_text(json.dumps(dict(binary_sha256=digest,
 fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=len(rows),native_helpers=list(helpers),prescribed_services=[],
 scope='64 native camera target cases,64 zero-duration oblique cases,64 map option0x200 cases. All require clean NULL guards and no helper stubs. Other actor/field words and script wait result are unchanged except documented scratch/output. Excludes timed oblique, other map flags, camera frame tail and scheduler semantics.'),indent=2)+'\n')
print('Exported',len(rows),'field view ARM cases')
