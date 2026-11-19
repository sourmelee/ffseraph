"""Original MtxGraphics3D T/Flip/RotateRad geometry used by Gale's actor spin."""
from pathlib import Path
import hashlib,json,struct,sys
ROOT=Path(__file__).resolve().parents[1];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py';binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so';decompile=ROOT.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decompile)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3
h=ArmHarness(str(binary),native=('MtxGraphics3D','matrix44','CalcFlipMatrix'),null_guard=True)
find=lambda s:next(n for n in h.fstarts.values()if s in n and n.startswith('_ZN13MtxGraphics3D'))
assert struct.unpack('<3f',h.read(0x318034,12))==(0,0,1)
g=h.alloc(0x1000);calls=0;f32=lambda x:struct.unpack('<f',struct.pack('<f',x))[0]
def run(token,*args,fp=()):
 global calls
 for reg,v in zip((UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3),fp):h.uc.reg_write(reg,struct.unpack('<I',struct.pack('<f',v))[0])
 h.calls.clear();h.null_hits.clear();h.call(find(token),*args);calls+=1
 assert not h.null_hits,h.null_hits
 assert all(n=='glLoadMatrixf'for n,_ in h.calls),h.calls
angles=[0,20,40,60,80,100,120,140,160,180,200,220,240,260,280,300,320,340,360,90,-45,-360,720,0.125,-0.125,89.999,359.999]
angles+= [f32(f32(90)*f32(1-f32(i/14)))for i in range(15)]
rows=['SERAPH_ACTOR_ROTATION_ARM_V1'];profiles=0
for angle in angles:
 for facing in range(4):
  for anchor in ((400.,100.),(-32.5,383.25)):
   h.write(g,bytes(0x1000));h.write(g+0x1c,struct.pack('<16f',*[int(i%5==0)for i in range(16)]))
   run('TranslateE',g,fp=(*anchor,0));run('FlipEi',g,facing);run('RotateRadE',g,0x318034,fp=(f32(f32(angle)*f32(0.017453292)),))
   values=struct.unpack('<16f',h.read(g+0x1c,64));basis=[values[i]for i in (0,1,4,5,12,13)]
   run('TranslateE',g,fp=(-16,-48,0));values=struct.unpack('<16f',h.read(g+0x1c,64))
   rows.append(' '.join(map(str,[f32(angle),facing,*anchor,*basis,values[12],values[13]])));profiles+=1
fixture=ROOT/'tests/fixtures/actor_rotation_arm.txt';fixture.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')

scale_rows=['SERAPH_ACTOR_SCALE_ARM_V1'];scale_profiles=0
scale_cases=((2.0,1.0,1.0),(-2.0,1.0,1.0),(1.0,-1.0,1.0),(-1.5,0.5,1.0),(1.0,1.0,1.0))
for angle in (0.0,45.0,90.0,180.0):
 for facing in range(4):
  for scale in scale_cases:
   for anchor in ((400.0,100.0),(-32.5,383.25)):
    h.write(g,bytes(0x1000));h.write(g+0x1c,struct.pack('<16f',*[int(i%5==0)for i in range(16)]))
    run('TranslateE',g,fp=(*anchor,0.0))
    run('FlipEi',g,facing)
    run('RotateRadE',g,0x318034,fp=(f32(f32(angle)*f32(0.017453292)),))
    run('ScaleEffff',g,fp=scale+(1.0,))
    run('ScaleEffff',g,fp=(1.0,1.0,1.0,1.0))
    matrix=struct.unpack('<16f',h.read(g+0x1c,64))
    scale_rows.append(' '.join(map(str,[f32(angle),facing,*anchor,*scale,*matrix])))
    scale_profiles+=1
scale_fixture=ROOT/'tests/fixtures/actor_scale_arm.txt';scale_fixture.write_text('\n'.join(scale_rows)+'\n',encoding='utf-8',newline='\n')

manifest=dict(profiles=profiles,scale_profiles=scale_profiles,original_top_level_invocations=calls,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(decompile),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scale_fixture_sha256=sha(scale_fixture),sine_table_elf_offset='0x317480',axis_elf_offset='0x318034',axis=[0,0,1],scope='Unit-scale actor T/Flip/RotateRad and local sprite translation plus native presentation/embedded Scale composition. Four mirror facings, native scale 2/1/1, negative/nonuniform axes and identity. Original glLoadMatrixf matrices compare exactly; translated corner checks remain separate. Raster uses desktop pixel centers; no original GPU/filtering parity claim.',seams=['Original-layout graphics matrix with identity stack0. Only glLoadMatrixf is recorded; all matrix arithmetic and retail sine lookup execute unchanged. No runtime state mutation or newer Oracle adoption.'])
(ROOT/'reports/actor-rotation-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
