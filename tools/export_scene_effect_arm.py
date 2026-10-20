"""Execute the original scene-effect leaf and Etc wrapper with live work images."""
from pathlib import Path
import hashlib,itertools,json,random,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('GetSceneEffectActiveEv','IsSentenceActiveEv'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
scene=h.alloc(0x10000);cases=[]
for message,flags,sentences,fade,shake,oblique,zoom in itertools.product([0,1,-1],[0,8],[0,1],[0,4],[-1,0],[(5,5),(-1,0)],[(0,-1),(0,1)]):
    cases.append([message,flags,fade,shake,*oblique,*zoom,*([sentences]*16)])
for empty in range(16):
    states=[2]*16;states[empty]=0
    cases.append([0,8,0,-1,0,0,0,0,*states])
r=random.Random(20261020)
edge=[-2147483648,-2,-1,0,1,2,3,4,2147483647]
while len(cases)<512:
    cases.append([r.choice(edge),r.getrandbits(32),r.choice(edge),r.choice(edge),*[r.choice(edge) for _ in range(4)],*[r.choice(edge) for _ in range(16)]])
rows=[]
offsets=[0x340,0x34c,0x1c,0xda70,0xfa0c,0xfa10,0xfa20,0xfa24,*[0x5c0+i*0x48 for i in range(16)]]
for case,values in enumerate(cases):
    h.write(scene,bytes(0x10000))
    for offset,value in zip(offsets,values):h.w32(scene+offset,value)
    before=h.read(scene,0x10000);h.null_hits.clear()
    direct=h.call(find('GetSceneEffectActiveEv'),scene)&0xffffffff
    assert not h.calls and not h.null_hits,(case,h.calls,h.null_hits)
    wrapped=h.call(find('GetReferenceEtcEiii'),scene,r.choice(edge)&0xffffffff,4,4)&0xffffffff
    assert not h.calls and not h.null_hits,(case,h.calls,h.null_hits)
    assert before==h.read(scene,0x10000),(case,'query mutated scene')
    rows.append([*values,direct,wrapped])
fixture=ROOT/'tests/fixtures/field_scene_effect_arm.txt'
fixture.write_bytes(('SERAPH_SCENE_EFFECT_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),
    decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture='tests/fixtures/field_scene_effect_arm.txt',fixture_sha256=sha(fixture),
    cases=len(rows),original_executions=2*len(rows),prescribed_services=[],null_hits=0,mutated_scene_images=0,
    native_callees=['FieldClass::GetSceneEffectActive','FieldClass::IsSentenceActive'],scope='Exact scene-effect mask and GetReferenceEtc(_,4,4) wrapper only; unrelated Etc services remain pending.')
(ROOT/'reports/scene-effect-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'original scene-effect records, including all 16 single-empty sentence positions; zero stubs, mutations or NULL accesses.')
