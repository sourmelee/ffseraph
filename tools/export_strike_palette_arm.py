"""Original target PAL_FX rotate/fade and complete palette frames for attack scripts."""
from pathlib import Path
import hashlib,itertools,json,sys
ROOT=Path(__file__).resolve().parents[1];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py';binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so';decompile=ROOT.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decompile)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('PaletteCtrlClass','FromRGBA','MATH_','BSC_SetPaletteFadeEiiiib'),null_guard=True);find=lambda s:next(n for n in h.fstarts.values()if s in n)
game,battle,obj,images,t0,t1=[h.alloc(n)for n in(0x50000,0x8bc8,0x300,16,0x80,0x80)];h.set_applet(game);palette=game+0x180;actor=battle+0x1a8+5*0x840;textures={14:t0,19:t1}
h.retval['_Z10GetTexturei']=lambda a:textures.get(h.s32(a[0]),0)
rows=['SERAPH_STRIKE_PALETTE_ARM_V1'];executions=0;states=0;profiles=0
def run(token,*args):
 global executions
 h.calls.clear();h.null_hits.clear();h.call(find(token),*args);executions+=1
 assert not h.null_hits,(token,h.null_hits)
 assert all(n=='_Z10GetTexturei'for n,_ in h.calls),(token,h.calls)
def actor_image():
 raw=bytearray(h.read(actor,0x840));raw[0x648:0x650]=(1).to_bytes(8,'little');return raw.hex()
for kind,count,valid,result in itertools.product((0,1),(0,1,2),range(4),(0,1,0x18,0x19)):
 profile=profiles;profiles+=1;color=0 if kind==0 else 17;rgba=0x00ff00ff if color==3 else 0xffff00ff
 # Read the actual packed color, including alpha, directly from the original symbol.
 rgba=h.r32(h.syms['_ZN9GameClass10_color_tblE']+4*color)
 h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));h.write(obj,bytes(0x300));h.write(images,bytes(16))
 h.w8(actor,1);h.w32(actor+4,5);h.w32(actor+0x14,1);h.w8(actor+0x628,1);h.w64(actor+0x648,obj);h.w32(actor+0xbc,result)
 for off,value in[(0x138,16),(0x140,32),(0x144,32),(0x14c,32)]:h.w32(actor+off,value)
 h.w32(battle+0x7e9c,1);h.w64(battle+0x7ea0,actor);h.w64(obj+0x98,images);h.w32(obj+0xa0,count)
 for n,(id,tex)in enumerate(textures.items()):
  h.write(tex,bytes(0x80));h.w32(tex+4,1);h.w32(tex+0x58,id);h.w64(images+8*n,tex);run('SetOriginalPaletteEi',palette,id);h.w32(tex+4,(valid>>n)&1)
 rows.append('C '+' '.join(map(str,(profile,kind,count,valid,result,color,rgba))))
 run('SetTargetPalRotateEi',battle,rgba)if kind else run('BSC_SetPaletteFadeEiiiib',battle,3,rgba,128,3,1);rows.append('A '+actor_image())
 for tick in range(25):
  for id,tex in textures.items():rows.append('P '+str(tick)+' '+str(id)+' '+h.read(palette+id*0x88,0x88).hex()+' '+h.read(tex+0x14,0x24).hex());states+=1
  run('PaletteExecEv',palette)
 run('SetStatusPalER6BTLACT',battle,actor);rows.append('R '+actor_image())
 for id,tex in textures.items():rows.append('Z '+str(id)+' '+h.read(palette+id*0x88,0x88).hex()+' '+h.read(tex+0x14,0x24).hex())
fixture=ROOT/'tests/fixtures/strike_palette_arm.txt';fixture.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest=dict(profiles=profiles,original_top_level_invocations=executions,complete_controller_texture_frames=states,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(decompile),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original Piercing target PAL_FX rotate color17 and Smash group event fade color0/128/3/reverse, hit-result eligibility, zero/one/two images, valid/invalid textures, complete25frames and neutral restoration.',seams=['Original-layout object/image lists; GetTexture resolves allocated textures14/19. Native palette setup, float arithmetic and all frames execute unchanged. Object pointer normalizes to handle1. No live or GPU parity claim.'])
(ROOT/'reports/strike-palette-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
