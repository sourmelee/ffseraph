"""Verify original retail circle draw parameters; --write never replaces evidence."""
from pathlib import Path
import argparse, hashlib, json, random, struct, sys

ROOT = Path(__file__).resolve().parents[1]
AUTHORITY = ROOT.parent / 'Python'
sys.path[:0] = [str(ROOT/'build/arm-oracle-deps'), str(AUTHORITY/'tools'), str(AUTHORITY)]
import fieldview_oracle as F
from ffd.effects.archive import Archive
from ffd.effects.keyframe import to_rgba

ap = argparse.ArgumentParser(__doc__)
ap.add_argument('--write', action='store_true')
a = ap.parse_args()
binary = ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assets = ROOT.parent/'Android/proper_obb/btlefc_sp.dat'
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
assert sha(binary) == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
o = F.FieldViewOracle(str(binary)); archive = Archive(assets.read_bytes())
rows = ['SERAPH_FIELD_CIRCLE_ARM_V1']; profiles = 0
for entry in (51, 52, 58):
    raw, off = archive.record(6, entry)
    sections = struct.unpack_from('<24i', raw, off)
    end = sections[23] + 4 + 36 * struct.unpack_from('<i', raw, off+sections[23])[0]
    for frame in (0, 1, 8, 15, 29, 30, 31, 191):
        st = F.efc_state(random.Random(255))
        st.update(record=raw[off:off+end].hex(), view=[640, 384], base=[0, 0, 32, 48],
                  target=[0, 0, 32, 48], caps=[[0, 0], [0, 0]], frame=frame,
                  refs={}, pos=[0, 0, 0], flip=0, colour=0xffffffff, matrix=None)
        native, model = F.run(o, {'case': 'efcgl', 'state': st, 'args': {}})
        assert native == model, (entry, frame)
        fans = [x for x in native['gl'] if x[0]=='glDrawArrays' and x[1]==6]
        assert fans
        for index, call in enumerate(fans):
            colors = struct.unpack('<' + str(len(bytes.fromhex(call[4]['c']))//4)+'f', bytes.fromhex(call[4]['c']))
            vertices = struct.unpack('<' + str(len(bytes.fromhex(call[4]['v']))//4)+'f', bytes.fromhex(call[4]['v']))
            centre, rim = to_rgba(colors[:4]), to_rgba(colors[4:8])
            rows.append(f'{entry} {frame} {index} {vertices[3]:.9g} {centre} {rim} {call[3]-2}')
        profiles += 1
text = '\n'.join(rows)+'\n'
fixture = ROOT/'tests/fixtures/field_circle_arm_255.txt'
manifest = ROOT/'reports/field-circle-arm-255.json'
metadata = dict(profiles=profiles, fans=len(rows)-1, original_binary_sha256=sha(binary),
                effects_sha256=sha(assets), oracle_commit='52b77fd52e7ba1e5c389b61d50e22796eefc70f8',
                oracle_tool_sha256=sha(AUTHORITY/'tools/fieldview_oracle.py'),
                graphics_tool_sha256=sha(AUTHORITY/'tools/gl_oracle.py'),
                fixture_sha256=hashlib.sha256(text.encode()).hexdigest(),
                scope='Retail 6/51, 6/52, 6/58: native effect initialization, keyframe evaluation and draw to GL; first fan colour is centre, second rim. GL arrays, not GPU pixel parity.')
if a.write:
    if fixture.exists() or manifest.exists(): raise SystemExit('Refusing to replace frozen evidence')
    fixture.write_bytes(text.encode()); manifest.write_text(json.dumps(metadata, indent=2)+'\n')
else:
    assert fixture.read_text()==text
    assert json.loads(manifest.read_text())==metadata
print(profiles, 'native retail controller profiles,', len(rows)-1, 'circle fans match FFOracle')
