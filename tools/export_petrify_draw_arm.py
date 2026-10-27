"""Read-only original gradual Stone overhead animation projection."""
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
from unicorn.arm64_const import UC_ARM64_REG_X5,UC_ARM64_REG_X6,UC_ARM64_REG_X7
h=ArmHarness(str(binary),native=('MATH_','GameClass18DrawBtlStatusAnime'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,obj,graphics,data,ctrl,textures=[h.alloc(n) for n in (0x50000,0x8bc8,0x300,0x600,0x120,0x3c0,32)]
h.set_applet(game)
get='_Z10GetTexturei';draw=find('MtxAnmData4DrawER13MtxGraphics3DPP10MtxTextureiiR7vector3ii');color=find('GameClass8GetColorE')
rows=['SERAPH_PETRIFY_DRAW_ARM_V1'];draws=[];executions=0
f32=lambda f:struct.unpack('<I',struct.pack('<f',f))[0]
def capture(a):
    assert a[:3]==(data+0xd8,graphics,textures) or list(a[:3])==[data+0xd8,graphics,textures],a
    draws.append([a[3]&0xffffffff,a[4]&0xffffffff,*struct.unpack('<III',h.read(h.uc.reg_read(UC_ARM64_REG_X5),12)),h.uc.reg_read(UC_ARM64_REG_X6),h.uc.reg_read(UC_ARM64_REG_X7)&0xffffffff])
    return 0
h.retval[draw]=capture;h.retval[get]=lambda a:0
for i in range(192):
    h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.write(obj,bytes(0x300));draws.clear();h.calls.clear();h.null_hits.clear()
    h.w64(game+0x4de58,data);h.w64(game+0x4de50,ctrl);h.w64(ctrl+0x2f8,textures)
    slot=[0,1,5,12][i%4];a=battle+0x1a8+slot*0x840;sequence=[5,5][i//4%2]
    present=int(i%17!=0);status=0x1c0 if i%19==0 else 0x100;hidden=4 if i%13==0 else 0;visible=int(i%23!=0);busy=int(i%2==0);enabled=int(i%11!=0);active=int(i%29!=0)
    clock=[0,23,3456,0x7fffffff,0x80000000,0xfffffff0][i//8%6]
    x=320.25-i*2.5;y=196.75-i*0.75;ox=[0.,-3.25,5.5][i%3];oy=[-32.,-41.75,3.5][i%3];flip=i%4
    h.w32(battle,clock);h.w8(a,present);h.w32(a+4,slot);h.w32(a+0xb4,status);h.w8(a+0xb9,hidden);h.w8(a+0x504,busy);h.w8(a+0x505,enabled);h.w8(a+0x834,active);h.w32(a+0x838,sequence);h.w64(a+0x648,obj)
    h.w8(obj+0x8e,visible);h.w32(obj+0x40,flip)
    for off,value in ((0xb8,x),(0xbc,y),(0xc4,ox),(0xc8,oy)):h.w32(obj+off,f32(value))
    before=h.read(battle,0x8bc8);h.call(find('StatusDispDrawEP'),battle,graphics);executions+=1
    assert not h.null_hits and h.read(battle,0x8bc8)==before
    assert all(n in (get,draw,color) for n,_ in h.calls),h.calls
    rows.append('C '+' '.join(map(str,[i,slot,clock,present,status,hidden,visible,busy,enabled,active,sequence,*map(f32,(x,y,ox,oy)),flip,len(draws)])))
    for d in draws:rows.append('D '+' '.join(map(str,d)))
fixture=ROOT/'tests/fixtures/petrify_draw_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(original_top_level_invocations=executions,profiles=192,draws=sum(1 for r in rows if r.startswith('D ')),null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Read-only native StatusDispDraw through original GameClass DrawBtlStatusAnime. Full ordered MtxAnmData Draw sequence/tick/position/flip/color, unchanged battle image.',seams=['GetTexture returns NULL only for the independent Doom-number branch. Original GameClass wrapper executes; MtxAnmData Draw requests are recorded, not whole GPU parity.','Original sysanm entry3 data and borrowed texture-list pointers verified. Busy/idle, absent/KO/hidden, disabled status, signed clock overflow and fractional positions covered.'])
(ROOT/'reports/petrify-draw-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
