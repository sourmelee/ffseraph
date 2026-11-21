"""Original actor palette selection; default verifies, --write never overwrites."""
from pathlib import Path
import argparse,hashlib,itertools,json,sys
ROOT=Path(__file__).resolve().parents[1]
BINARY=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
HARNESS=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(BINARY)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(HARNESS)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(HARNESS.parent),str(ROOT/'build/arm-oracle-deps')]
from arm_harness import ArmHarness
ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--write',action='store_true');args=ap.parse_args()
h=ArmHarness(str(BINARY),native=('SetPaletteChangeTarget','IndexToBit','IndexToOffset'),null_guard=True)
fn=next(n for n in h.fstarts.values() if 'FieldClass22SetPaletteChangeTargetEii' in n)
field=h.alloc(0x10000);rows=['SERAPH_FIELD_PALETTE_TARGET_ARM_V1']
for flags,image,kind in itertools.product((0,0x400,0x800,0xc00,0x4802,0x4c03,0xcc03,0xce03),(-1,0,3,63),(0,1)):
 h.write(field,bytes(0x10000))
 for i in range(64):h.w32(field+0xc68+200*i,-1);h.w32(field+0xc6c+200*i,-1)
 actor=field+0xc68+7*200;h.w32(actor,40);h.w32(actor+4,image);h.w32(actor+0x48,flags)
 before=h.read(field,0x10000);h.call(fn,field,kind,2 if kind==0 else 40)
 assert not h.calls and not h.null_hits
 after=h.read(field,0x10000)
 assert all(0xfaa0<=i<0xfb88 for i,(a,b) in enumerate(zip(before,after)) if a!=b)
 bits=[h.r32(field+0xfaa0+4*i) for i in range(2)]
 selected=int(image>=0 and bool(bits[image//32]&(1<<(image%32))))
 assert sum(x.bit_count() for x in bits)==selected
 rows.append(f'{flags} {image} {kind} {selected}')
text='\n'.join(rows)+'\n';fixture=ROOT/'tests/fixtures/field_palette_targets_arm_256.txt';manifest=ROOT/'reports/field-palette-targets-arm-256.json'
metadata=dict(profiles=len(rows)-1,original_binary_sha256=sha(BINARY),harness_sha256=sha(HARNESS),fixture_sha256=hashlib.sha256(text.encode()).hexdigest(),scope='Original SetPaletteChangeTarget for group/named actor targets, visibility/enabled flags and absent images or registry slots 0/3/63; no intercepted callees or unrelated field writes.')
if args.write:
 if fixture.exists() or manifest.exists():raise SystemExit('Refusing to replace frozen evidence')
 fixture.write_bytes(text.encode());manifest.write_text(json.dumps(metadata,indent=2)+'\n')
else:
 assert fixture.read_text()==text and json.loads(manifest.read_text())==metadata
print(len(rows)-1,'original actor palette target profiles matched')
