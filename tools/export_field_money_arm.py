"""Native MoveScript AddMoney packet, original wrap/clamp and selected wallet."""
from pathlib import Path
import hashlib,json,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
helpers=('GetBuffToLong','GameClass8AddMoney','MATH_')
h=ArmHarness(str(library),native=helpers,null_guard=True)
field,game,packet,result=h.alloc(0x10000),h.alloc(0x60000),h.alloc(16),h.alloc(80)
h.set_applet(game);rows=[]
for case in range(128):
    h.write(field,bytes([0x3d])*0x10000)
    side=case%2;mask=(0,1,127,255)[case//2%4]
    operand=(0,1,31,32,127,511)[case//8%6] if mask else (-2147483648,-1000,-1,0,300,99999999,2147483647)[case//8%7]
    value=(-2147483648,-1000,-1,0,300,99999999,2147483647)[case//7%7]
    before=[(0,1,99999998,99999999,2147483647,-2147483648)[case//3%6],case*731-97]
    h.write(game+0x21488,struct.pack('<2i',*before));h.w32(game+0x21730,side)
    if mask:h.w32(field+0xe9ac+operand*4,value)
    h.write(packet,bytes((7,mask))+struct.pack('>i',operand));h.write(result,bytes([0x5a])*80)
    old_field=h.read(field,0x10000);old_game=h.read(game,0x60000)
    h.null_hits.clear();h.call('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
    assert not h.calls and not h.null_hits,(h.call_names(),h.null_hits)
    assert h.read(result,80)==bytes([0x5a])*80 and h.read(field,0x10000)==old_field
    after=struct.unpack('<2i',h.read(game+0x21488,8));copy=bytearray(h.read(game,0x60000));at=0x21488+side*4;copy[at:at+4]=old_game[at:at+4];assert copy==old_game
    rows.append([side,mask,operand,value,*before,*after])
payload=('SERAPH_FIELD_MONEY_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(p/'tests/fixtures/field_money_arm.txt').write_bytes(payload)
(p/'reports/field-money-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=len(rows),native_helpers=helpers,prescribed_services=[],scope='Original MoveScript0x07 and native AddMoney/MATH helpers. Literal and any-nonzero indirect byte, work aliases through511, both wallets, signed wrap/clamp, unchanged field/result/unselected game words. No item/party/battle/shop execution claim.'),indent=2)+'\n')
print('Exported',len(rows),'native money packets')
