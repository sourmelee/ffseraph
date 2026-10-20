"""Original flat CheckMovePass with world terrain metadata; frozen harness only."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('_ZN10FieldClass','GetBuffToWord','MATH_'),null_guard=True)
game,field,layer,tiles,slots,table,records=[h.alloc(n) for n in (0x50000,0x10000,40,50,16,24,48)]
h.set_applet(game)
h.w32(field+0xdc18,5);h.w32(field+0xdc1c,5);h.w32(field+0xdc38,1);h.w64(field+0xdc40,layer)
h.w8(layer,1);h.w64(layer+16,tiles);h.w64(field+0xdaf0,slots);h.w64(slots,table)
for i in range(3):h.w64(table+8*i,records+16*i)
base=field+0xc68
for i in range(64):h.w32(base+200*i,-1)
for off,v in [(0,125),(8,0),(12,2),(16,2),(0x48,0xc43),(0x78,1)]:h.w32(base+off,v)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
PASS=find('CheckMovePassEPiiiiii');r=random.Random(20261020);rows=[];outcomes={}
flags=[0,1,2,3,4,8,16,32,64,128,256,512,1024,1280,2048,4096,8192,0x40000,0x7ffffc]
for i in range(512):
    direction=i%4;dx,dy=[(0,-1),(0,1),(-1,0),(1,0)][direction]
    a,b=r.randrange(16),r.randrange(16);fa,fb=r.choice(flags),r.choice(flags);player=i%2
    cells=[0]*25;cells[12]=1;cells[(2+dy)*5+2+dx]=2;h.write(tiles,struct.pack('<25H',*cells))
    for j,(d,e) in enumerate([(15,0),(a,fa),(b,fb)]):h.w32(records+16*j+4,d);h.w32(records+16*j+8,e)
    h.w64(field+0x9a68,base+200*player);before=h.read(game,h._brk-game);h.null_hits.clear()
    result=h.s32(h.call(PASS,field,base,0,2,2,dx,dy))
    assert not h.calls and not h.null_hits,(i,h.calls,h.null_hits)
    assert before==h.read(game,h._brk-game),(i,'collision mutated heap')
    rows.append([direction,a,fa,b,fb,player,result]);outcomes[result]=outcomes.get(result,0)+1
assert set(outcomes)=={0,1},outcomes
fixture=ROOT/'tests/fixtures/field_world_pass_arm.txt'
fixture.write_bytes(('SERAPH_WORLD_PASS_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=str(fixture.relative_to(ROOT)).replace('\\','/'),fixture_sha256=sha(fixture),cases=512,original_executions=512,prescribed_services=[],null_hits=0,mutated_heap_images=0,outcomes=outcomes,scope='Flat cardinal collision with terrain metadata bits. No wrapping, attribute plane, layer transition, encounters or complete gameplay claim.')
(ROOT/'reports/world-pass-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print('512 original collision executions; zero stubs, NULL accesses or heap changes:',outcomes)
