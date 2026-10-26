"""Original ARM Haste/Slow/Protect/Shell setters and interval lifecycle.

Expected complete battle-image hashes come only from the pinned shared object.
The whole interval profiles retain inert/Float/Poison work while adding factors.
"""
from pathlib import Path
import hashlib,json,struct,sys

ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
decompile=ROOT.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decompile)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3,UC_ARM64_REG_S4,UC_ARM64_REG_S5,UC_ARM64_REG_S6,UC_ARM64_REG_S7
h=ArmHarness(str(binary),native=('MATH_',),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,obj,texture,graphics=[h.alloc(n) for n in (0x50000,0x8bc8,0x300,0x60,0x600)];h.set_applet(game)
get='_Z10GetTexturei';draw=find('MtxGraphics3D11DrawImageExER10MtxTexture');color=find('GameClass8GetColorE')
rows=['SERAPH_CONTROL_DRAW_ARM_V1'];draws=[];executions=0
regs=(UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3,UC_ARM64_REG_S4,UC_ARM64_REG_S5,UC_ARM64_REG_S6,UC_ARM64_REG_S7)
def capture(a):
    assert a[1]==texture
    draws.append([h.uc.reg_read(x) for x in regs]+[a[2],a[3]&0xffffffff,a[4]])
    return 0
h.retval[draw]=capture
f32=lambda f:struct.unpack('<I',struct.pack('<f',f))[0]
for i in range(192):
    h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.write(obj,bytes(0x300));h.write(texture,bytes(0x60));draws.clear();h.calls.clear();h.null_hits.clear()
    slot=[0,1,5,12][i%4];a=battle+0x1a8+slot*0x840;side=int(slot>=5);flags=4 if i%3 else 0
    state=[1,3,0x41,0x81,0x400,0x401,0x801,0][i//4%8];present=int(i%17!=0);status=0xc0 if i%19==0 else 0;visible=int(i%23!=0);busy=int(i%13==0);available=int(i%29!=0)
    count=[0,1,9,10,17,99][i//5%6];x=320.25-i*2.5;y=196.75-i*0.75;width=[48.,63.,85.,96.][i%4];height=[64.,67.,41.,72.][i%4];offset=[0.,-3.25,5.5][i%3]
    h.w8(a,present);h.w32(a+4,slot);h.w32(a+0x14,side);h.w32(a+0xb4,status);h.w32(a+0xb8,state);h.w32(a+0x1f0,count);h.w8(a+0x504,busy);h.w64(a+0x648,obj);h.w32(battle+0x7de8,flags)
    h.w8(obj+0x8e,visible)
    for off,value in ((0xb0,width),(0xb4,height),(0xb8,x),(0xbc,y),(0xc8,offset)):h.w32(obj+off,f32(value))
    h.retval[get]=lambda args: texture if available and args[0]==2 else 0
    before=h.read(battle,0x8bc8);h.call(find('StatusDispDrawEP'),battle,graphics);executions+=1
    assert not h.null_hits and h.read(battle,0x8bc8)==before
    assert all(n in (get,draw,color) for n,_ in h.calls),h.calls
    rows.append('C '+' '.join(map(str,[i,slot,side,flags,state,present,status,visible,busy,available,count,*map(f32,(x,y,width,height,offset)),len(draws)])))
    for d in draws:rows.append('D '+' '.join(map(str,d)))
fixture=ROOT/'tests/fixtures/control_draw_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(original_top_level_invocations=executions,profiles=192,draws=sum(1 for r in rows if r.startswith('D ')),null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Read-only native StatusDispDraw Doom digits. Full ordered DrawImageEx float arguments, flip/color/priority and unchanged battle image.',seams=['GetTexture resolves borrowed number image2 or returns NULL. DrawImageEx is recorded; no whole GPU parity.','Ordinary overhead status animations disabled; party/enemy, reversal, absent/KO/hidden/busy, one/two digit and fractional/negative positions covered.'])
(ROOT/'reports/control-draw-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
