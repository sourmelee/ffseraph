"""InitInit character-image slice, with surrounding lifecycle calls explicit seams."""
from pathlib import Path
import hashlib
import json
import struct
import sys

project=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness
library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('GetBuffToWord',),null_guard=True)
field=h.alloc(0x10000);game=h.alloc(0x60000);constants=h.alloc(256)
h.set_applet(game);h.w64(game+0x44c90,constants);h.w64(field+0xfbc0,constants)
dispose='_ZN16PaletteCtrlClass12DisposeImageEi'
allowed={dispose,'_ZN10FieldClass14ReleaseProcessEv','_ZN9GameClass8GetColorEiiii',
         *('_ZN10FieldClass'+str(len(name))+name+'Ev' for name in
           ['InitMiniMap','InitFar','InitBGLayerAnime','InitScrollInfo','InitScreenFilter',
            'InitSelectInfo','InitSentence','InitSentenceInfo','InitEffect','InitShakeInfo','LoadShadow'])}


def words(seed):
    out=[]
    for _ in range(64*50):
        seed^=(seed<<13)&0xffffffff;seed^=seed>>17;seed^=(seed<<5)&0xffffffff
        out.append(seed)
    return out


rows=[];observed=set()
for case in range(16):
    seed=20260930+case
    h.write(field+0xc68,struct.pack('<3200I',*words(seed)))
    # Registry keys and side words are checked independently: only keys change.
    registry=[v for i in range(64) for v in (100+i,i%4,1+i%5)]
    h.write(field+0x9a78,struct.pack('<192i',*registry))
    h.null_hits.clear();h.call('_ZN10FieldClass8InitInitEv',field)
    assert not h.null_hits,h.null_hits
    observed.update(h.call_names());assert set(h.call_names())<=allowed,h.call_names()
    calls=[args[1] for name,args in h.calls if name==dispose]
    assert calls==list(range(44,108)),calls
    after_registry=struct.unpack('<192i',h.read(field+0x9a78,768))
    assert all(after_registry[i*3]==-1 and after_registry[i*3+1:i*3+3]==tuple(registry[i*3+1:i*3+3]) for i in range(64))
    output=struct.unpack('<3200I',h.read(field+0xc68,12800))
    rows.append(' '.join(map(str,[seed,*calls,*output])))
payload=('SERAPH_MAP_IMAGES_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(project/'tests/fixtures/field_map_images_arm.txt').write_bytes(payload)
(project/'reports/field-map-images-arm.json').write_text(json.dumps(dict(
    binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=len(rows),
    actors_per_case=64,initial_seed=20260930,native_helpers=list(h.native),
    prescribed_service_calls=sorted(observed),null_guard=True,
    scope='InitInit inline character-image invalidation: full 50-word state for all64 '
          'actors, image registry keys and ordered palette disposal IDs44..107. '
          'ReleaseProcess, palette disposal and remaining InitInit subsystems are '
          'recorded no-op seams. No full teardown, effect reset, shadow load or map entry claim.'),indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'InitInit character-image cases')
