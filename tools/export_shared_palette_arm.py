"""Original ARM shared target palette rotation, complete frames and reset.

Expected controller/texture bytes come only from the pinned native shared object.
No prior exporter, fixture or expected output is rewritten.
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
from elftools.elf.elffile import ELFFile

h=ArmHarness(str(binary),native=('PaletteCtrlClass','FromRGBA','MATH_'),null_guard=True)
find=lambda token:next(name for name in h.fstarts.values() if token in name)
game,battle,obj,images,texture0,texture1,graphics=[h.alloc(n) for n in (0x50000,0x8bc8,0x300,16,0x80,0x80,0x500)]
h.set_applet(game);palette=game+0x180
with binary.open('rb') as f:
    symbol=ELFFile(f).get_section_by_name('.dynsym').get_symbol_by_name('_ZN9GameClass10_color_tblE')[0]
    assert symbol['st_size']==108
    colors=struct.unpack('<27I',h.read(symbol['st_value'],108))
assert colors==tuple(int(x.strip().removesuffix('U'),16) for x in (ROOT/'src/battle_script_colors.inc').read_text().replace('\n','').split(','))
textures={14:texture0,19:texture1}
h.retval['_Z10GetTexturei']=lambda args:textures.get(h.s32(args[0]),0)
rows=['SERAPH_SHARED_PALETTE_ARM_V1'];executions=0;frames=0
def run(token,*args):
    global executions
    h.null_hits.clear();value=h.call(find(token),*args);executions+=1
    assert not h.null_hits,(token,h.null_hits,h.calls)
    assert all(name=='_Z10GetTexturei' for name,_ in h.calls),(token,h.calls)
    return value
for profile in range(54):
    slot=profile%2*5;actor=battle+0x1a8+slot*0x840
    count=0 if profile%13==0 else 1+profile%2
    color=profile%27;delay=0;valid=profile%4
    h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.write(obj,bytes(0x300));h.write(images,bytes(16))
    h.w64(actor+0x648,obj);h.w64(obj+0x98,images);h.w32(obj+0xa0,count)
    for n,(texture_id,texture) in enumerate(textures.items()):
        h.write(texture,bytes(0x80));h.w32(texture+4,1);h.w32(texture+0x58,texture_id);h.w64(images+8*n,texture)
        run('SetOriginalPaletteEi',palette,texture_id);h.w32(texture+4,(valid>>n)&1)
    mask=(0x101,0x19,0x100,2,0)[profile%5];h.w32(actor+0xbc,mask);h.w32(battle+0x7e9c,1);h.w64(battle+0x7ea0,actor)
    rows.append('C '+' '.join(map(str,(profile,slot,count,color,delay,valid,mask))))
    run('SetTargetPalRotateEi',battle,colors[color])
    for tick in range(29):
        for texture_id,texture in textures.items():
            rows.append('P '+' '.join(map(str,(tick,texture_id,h.r8(actor+0x62a))))+' '+h.read(palette+texture_id*0x88,0x88).hex()+' '+h.read(texture+0x14,0x24).hex())
            frames+=1
        run('PaletteExecEv',palette)
    # Exact reset semantics after the active effect owns the texture.
    for texture_id,texture in textures.items():
        run('ResetPaletteEventEi',palette,texture_id);run('SetOriginalPaletteEi',palette,texture_id)
        rows.append('Z '+str(texture_id)+' '+h.read(palette+texture_id*0x88,0x88).hex()+' '+h.read(texture+0x14,0x24).hex())

out=ROOT/'tests/fixtures/shared_palette_arm.txt';out.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest=dict(original_top_level_invocations=executions,profiles=54,complete_controller_texture_states=frames,post_effect_reset_states=108,null_hits=0,
    binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(out),color_table_sha256=sha(ROOT/'src/battle_script_colors.inc'),
    scope='Native SetTargetPalRotate, CreatePaletteFade, SetPaletteEvent(mode2), PaletteExec and reset, complete controller/texture words and actor62a;54 profiles with27 original colors, zero/one/two textures, both actor partitions, missing textures and eligible/missed/empty result masks.',
    seams=['GetTexture resolves exact allocated texture IDs14/19. Native float conversion, event setup, interpolation, delay and loop reversal execute unchanged.','Live MtxObj image lists are allocated in original layout; no whole animation/widget/GPU parity claim.','Background tint composition is applied at the original DrawBtlBg ScreenEffectDraw layer; existing ScreenEffectDraw numeric/color contracts are reused.'])
(ROOT/'reports/shared-palette-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(manifest,indent=2))
