"""Original graphics Flip matrices for the retail Boost takeoff orientation."""
from pathlib import Path
import hashlib,json,struct,sys
ROOT=Path(__file__).resolve().parents[1];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py';binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so';decompile=ROOT.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decompile)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_S0
h=ArmHarness(str(binary),native=('MtxGraphics3D','matrix44','CalcFlipMatrix'),null_guard=True)
symbol=next(n for n in h.fstarts.values()if n.startswith('_ZN13MtxGraphics3D')and 'FlipEi'in n)
rotate=next(n for n in h.fstarts.values()if n.startswith('_ZN13MtxGraphics3D')and 'RotateRadE'in n)
g=h.alloc(0x1000);rows=['SERAPH_BOOST_ORIENTATION_ARM_V1']
for angle in [0,20,90,180,270,360,-45]:
 for flip in range(8):
  h.write(g,bytes(0x1000));h.write(g+0x1c,struct.pack('<16f',*[int(i%5==0)for i in range(16)]));h.null_hits.clear();h.call(symbol,g,flip)
  assert not h.null_hits and all(n=='glLoadMatrixf'for n,_ in h.calls),(h.null_hits,h.calls)
  h.uc.reg_write(UC_ARM64_REG_S0,struct.unpack('<I',struct.pack('<f',angle*struct.unpack('<f',struct.pack('<f',0.017453292))[0]))[0]);h.call(rotate,g,0x318034)
  assert not h.null_hits and all(n=='glLoadMatrixf'for n,_ in h.calls),(h.null_hits,h.calls)
  matrix=struct.unpack('<16f',h.read(g+0x1c,64));rows.append(' '.join(map(str,[angle,flip,*[matrix[i]for i in(0,1,4,5)]])))
fixture=ROOT/'tests/fixtures/boost_orientation_arm.txt';fixture.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
manifest=dict(profiles=56,original_top_level_invocations=112,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(decompile),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original eight graphics Flip orientations composed with seven actor rotations. Only glLoadMatrixf is observed; original matrix multiplication/CalcFlipMatrix and retail sine lookup run unchanged. Boost uses orientation7 on its effects and borrowed actor. Geometry evidence, not GPU/filtering parity.')
(ROOT/'reports/boost-orientation-arm.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
