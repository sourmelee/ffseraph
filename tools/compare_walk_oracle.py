"""Compare native scene PNGs to the existing FFOracle map compositor, read-only."""
from pathlib import Path
import sys
import hashlib
from PIL import Image, ImageChops

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root/'Python'))
from ffd.maps.android import parse_android_map_chunk, parse_android_map_engine
from ffd.files_io.extract_tab import ExtractTab

assets = root/'Android/proper_obb'
index = (assets/'mpkh0.dat').read_bytes()
cw, iw, sw, packs = index[4:8]
p = 8
chunk = None
for pack in range(packs):
    n = int.from_bytes(index[p:p+cw], 'big'); p += cw
    offset = 0
    for _ in range(n):
        mid = int.from_bytes(index[p:p+iw], 'big'); p += iw
        size = int.from_bytes(index[p:p+sw], 'big'); p += sw
        if mid == 501:
            chunk = (assets/f'mpk0_{pack}.dat').read_bytes()[offset:offset+size]
        offset += size
assert chunk is not None
metadata = parse_android_map_engine(chunk)
parsed = parse_android_map_chunk(chunk)
sheets = {i: Image.open(assets/f'mc{i}_0.png').convert('RGBA') for i in (19,20)}
assert (metadata['w'], metadata['h'], metadata['spawn_x'], metadata['spawn_y']) == (21,14,6,10)
assert (metadata['mc_id_slot0'],metadata['mc_id_slot1']) == (19,20)
# Raw map501 does not clamp its camera: GetScrollPosX/Y keep Sol centered.
cx, cy = -112, 144
reference = Image.new('RGBA',(640,384),(0,0,0,255))
outside = int.from_bytes(chunk[12:14], 'big', signed=True)
assert outside == 32
outside_chip = sheets[19].crop((0,64,32,96))
for y in range((-cy)%32-32,384,32):
    for x in range((-cx)%32-32,640,32):
        reference.alpha_composite(outside_chip,(x,y))
reference.alpha_composite(ExtractTab._render_android_map(None, parsed, sheets, 19,0,20,0),(-cx,-cy))
# Original ANM entry1 / sequence1: frame3 source(1,51,48,48), anchor(-24,-48).
# At this spawn the actor does not overlap the overhead plane.
actor = Image.open(assets/'fldchr13_0.png').convert('RGBA').crop((1,51,49,99))
reference.alpha_composite(actor,(208-24-cx,336+16-48-cy))
native = Image.open(root/'FFSeraph/build/diagnostics/field-walk-scene.png').convert('RGBA')
assert native.size == reference.size
diff = ImageChops.difference(native,reference)
pixels = diff.tobytes()
changed = sum(any(pixels[i:i+4]) for i in range(0,len(pixels),4))
print('FFOracle compositor + original ANM spawn comparison')
print(f'map501; 640x384 viewport at({cx},{cy}); Sol at(208,336), facing0/up')
print(f'Changed pixels: {changed} / {native.width*native.height}')
print('Native RGBA SHA256:',hashlib.sha256(native.tobytes()).hexdigest())
print('Reference RGBA SHA256:',hashlib.sha256(reference.tobytes()).hexdigest())
assert changed == 0
