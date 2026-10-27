"""Original ARM Gradual Stone palette setup, complete frames and restoration.

This independent fixture never rewrites an inherited exporter or expected image.
"""
from pathlib import Path
import hashlib,itertools,json,sys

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
h=ArmHarness(str(binary),native=('PaletteCtrlClass','FromRGBA','MATH_'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,obj,images,t0,t1=[h.alloc(n) for n in (0x50000,0x8bc8,0x300,16,0x80,0x80)]
h.set_applet(game);palette=game+0x180;textures={14:t0,19:t1}
h.retval['_Z10GetTexturei']=lambda args:textures.get(h.s32(args[0]),0)
rows=['SERAPH_PETRIFY_PALETTE_ARM_V1'];executions=frames=profiles=resets=0
def run(token,*args):
    global executions
    h.null_hits.clear();value=h.call(find(token),*args);executions+=1
    assert not h.null_hits,(token,h.null_hits,h.calls)
    assert all(n=='_Z10GetTexturei' for n,_ in h.calls),(token,h.calls)
    return value
def actor_image(actor):
    out=bytearray(h.read(actor,0x840));out[0x648:0x650]=(1).to_bytes(8,'little');return out.hex()
for profile in range(112):
    profiles+=1;side=profile//7%2;state=(0,2,0x40,0x80)[profile//28];count=(0,1,2)[profile//3%3];valid=profile//5%4;slot=side*5;sprite=profile//14%2
    status=(0x100,0x108,0x300,0x900,0x1100,0x140,0x180)[profile%7];status|=0x2000 if profile%11==0 else 0;status|=0x10 if profile%13==0 else 0
    speed=(8,16,24)[profile%3];physical=(24,32)[profile//3%2];magical=(32,24)[profile//6%2];actor=battle+0x1a8+slot*0x840
    h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.write(obj,bytes(0x300));h.write(images,bytes(16))
    h.w32(actor+0xb4,status);h.w32(actor+0xb8,state);h.w8(actor,1);h.w32(actor+0x14,side);h.w8(actor+0x628,sprite);h.w8(actor+0x62a,1);h.w64(actor+0x648,obj);h.w32(actor+0x1f8,profile%20)
    for off,value in [(0x138,speed),(0x140,32),(0x144,physical),(0x14c,magical)]:h.w32(actor+off,value)
    h.w64(obj+0x98,images);h.w32(obj+0xa0,count)
    for n,(texture_id,texture) in enumerate(textures.items()):
        h.write(texture,bytes(0x80));h.w32(texture+4,1);h.w32(texture+0x58,texture_id);h.w64(images+8*n,texture)
        run('SetOriginalPaletteEi',palette,texture_id);h.w32(texture+4,(valid>>n)&1)
    rows.append('C '+' '.join(map(str,(profile,slot,speed,physical,magical,count,valid,sprite,state,status,profile%20))))
    run('SetStatusPalER6BTLACT',battle,actor);rows.append('A '+actor_image(actor))
    for tick in range(29):
        for texture_id,texture in textures.items():
            rows.append('P '+str(tick)+' '+str(texture_id)+' '+h.read(palette+texture_id*0x88,0x88).hex()+' '+h.read(texture+0x14,0x24).hex());frames+=1
        run('PaletteExecEv',palette)
    # Neutralization represents original status expiry followed by SetStatusPal.
    for off,value in [(0x138,16),(0x144,32),(0x14c,32)]:h.w32(actor+off,value)
    h.w32(actor+0xb8,0);h.w32(actor+0xb4,0)
    run('SetStatusPalER6BTLACT',battle,actor);rows.append('R '+actor_image(actor))
    for texture_id,texture in textures.items():
        rows.append('Z '+str(texture_id)+' '+h.read(palette+texture_id*0x88,0x88).hex()+' '+h.read(texture+0x14,0x24).hex());resets+=1
out=ROOT/'tests/fixtures/petrify_palette_arm.txt';out.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest=dict(original_top_level_invocations=executions,profiles=profiles,complete_controller_texture_frames=frames,restored_texture_states=resets,null_hits=0,
    binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(out),
    scope='Original SetStatusPal for basic party/enemy ailments, static enemy fade and owned timed status precedence, complete palette work, complete normalized actor images and controller/texture frames, neutral restoration.',
    seams=['GetTexture resolves allocated original image records14/19. Native palette setup, float conversion/interpolation, triangle reversal and flush execute unchanged.',
           'Actor object image lists are allocated in original layout. Native object pointer normalized to handle1 in complete actor images.',
           'No whole live battle, animation/widget or GPU parity claim. Missing textures, zero/one/two image lists, both actor partitions and priority combinations are explicit profiles.'])
(ROOT/'reports/petrify-palette-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(manifest,indent=2))
