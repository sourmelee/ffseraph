"""Execute original camera routines using FFOracle's harness; export synthetic cases.

Test-only dependencies: pip install --target build/arm-oracle-deps unicorn pyelftools
No Android code/assets are copied to the fixture or linked into FFSeraph.
"""
from pathlib import Path
import hashlib
import json
import random
import struct
import sys

project = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(project/'build/arm-oracle-deps'))
sys.path.insert(0,str(project.parent/'Python/tools'))
from arm_harness import ArmHarness

library = project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest = hashlib.sha256(library.read_bytes()).hexdigest()
assert digest == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h = ArmHarness(str(library),native=('MATH_MIN','MATH_MAX','GetCharaOfLook','GetScrollPosX','GetScrollPosY'))
field = h.alloc(0x10000)
layer = h.alloc(0x28)
scroll = h.alloc(0x30)
h.w32(field+0xdc38,1)
h.w64(field+0xdc40,layer)
h.w64(field+0xdba8,scroll)
actor = field+0xc68
def install(cells,viewport,look,offset,factors,clamp,follow,shake=(0,0),shake_enabled=False):
    for axis in range(2):
        h.w32(field+0xdc18+axis*4,cells[axis])
        h.write(field+0xc+axis*4,struct.pack('<f',viewport[axis]))
        h.w32(actor+0x54+axis*4,look[axis])
        h.w32(actor+0x34+axis*4,offset[axis])
        h.w32(layer+8+axis*4,factors[axis])
        h.w32(field+0xda88+axis*4,shake[axis])
    h.w8(field+0xdc32,clamp)
    h.w8(field+0xdc34,follow)
    h.w8(field+0xda78,int(shake_enabled))
def call(name):
    symbol = next(s for s in h.syms if name in s and s.startswith('_ZN10FieldClass'))
    result = h.s32(h.call(symbol,field,0))
    assert not h.calls, ('Unexpected stub',name,h.calls)
    return result

rng=random.Random(20260927)
rows=[]
# Cover zero/fractional/full/parallax factors, odd viewports, small/exact/large maps,
# negative positions and optional character offsets. Every axis runs both X and Y.
for i in range(512):
    viewport=rng.choice([31,32,63,384,385,640,641,672])
    cells=rng.choice([1,3,12,14,20,21,30,60])
    factor=rng.choice([0,1,7,8,15,16,17,32,255])
    look=rng.choice([-641,-113,-1,0,16,208,336,640,cells*32-16,cells*32+33])
    offset=rng.choice([-65,-1,0,1,17,63])
    clamp,follow=rng.randrange(2),rng.randrange(2)
    install([cells]*2,[viewport]*2,[look]*2,[offset]*2,[factor]*2,clamp,follow)
    before=h.read(field,0x10000)
    x=call('13GetScrollPosXEi');y=call('13GetScrollPosYEi')
    assert x==y and h.read(field,0x10000)==before
    rows.append(['A',cells,viewport,look,offset,factor,clamp,follow,x])

for i in range(256):
    cells=[rng.choice([3,14,21,60]) for _ in range(2)]
    viewport=[rng.choice([384,640,641]) for _ in range(2)]
    look=[rng.randint(-600,1800) for _ in range(2)]
    offset=[rng.randint(-50,50) for _ in range(2)]
    factors=[rng.choice([0,8,16,32]) for _ in range(2)]
    clamp,follow,shake_enabled=[rng.randrange(2) for _ in range(3)]
    shake=[rng.randint(-15,15) for _ in range(2)]
    speeds=rng.choice([[0,0],[4096,0],[0,-2048],[-4097,8192],[1,-1]])
    old=[rng.randint(-1000,1000) for _ in range(4)]+speeds+[
        rng.choice([0,1,-1,cells[a]*131072-1]) for a in range(2)]+[rng.randint(-1000,1000) for _ in range(4)]
    install(cells,viewport,look,offset,factors,clamp,follow,shake,shake_enabled)
    h.write(scroll,struct.pack('<12i',*old))
    before=h.read(field,0x10000)
    call('10MoveScrollEv')
    new=list(struct.unpack('<12i',h.read(scroll,48)))
    assert h.read(field,0x10000)==before
    assert call('17GetCurrentScrollXEi')==new[10]
    assert call('17GetCurrentScrollYEi')==new[11]
    rows.append(['S',*cells,*viewport,*look,*offset,*factors,clamp,follow,shake_enabled,*shake,*old,*new])

destination=project/'tests/fixtures/field_camera_arm.txt'
destination.parent.mkdir(parents=True,exist_ok=True)
text='SERAPH_CAMERA_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n'
destination.write_bytes(text.encode('utf-8'))
report={
    'binary_sha256':digest,'seed':20260927,'axis_cases':512,'scroll_cases':256,
    'routine_calls':1792,'fixture_sha256':hashlib.sha256(text.encode()).hexdigest(),
    'native_helpers':list(h.native),'stubbed_calls':0,
    'scope':'GetScrollPosX/Y, MoveScroll, GetCurrentScrollX/Y; synthetic single-layer objects. Original code only in test tooling.'}
(project/'reports/field-camera-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print('Exported 768 synthetic camera cases from 1792 original ARM routine calls; zero stubbed calls.')
