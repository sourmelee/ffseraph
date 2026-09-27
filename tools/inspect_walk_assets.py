"""Read-only provenance probe for the isolated field walking fixture."""
from pathlib import Path
import struct
import json

root = Path(__file__).resolve().parents[2]
assets = root / 'Android/proper_obb'
index = (assets / 'mpkh0.dat').read_bytes()
cw, iw, sw, packs = index[4:8]
pos = 8
maps = {}
for pack in range(packs):
    n = int.from_bytes(index[pos:pos+cw], 'big', signed=True); pos += cw
    off = 0
    for _ in range(n):
        mid = int.from_bytes(index[pos:pos+iw], 'big', signed=True); pos += iw
        size = int.from_bytes(index[pos:pos+sw], 'big', signed=True); pos += sw
        maps[mid] = (pack, off, size)
        off += size
for mid in (501, 101):
    pack, off, size = maps[mid]
    b = (assets / f'mpk0_{pack}.dat').read_bytes()[off:off+size]
    w, h = struct.unpack_from('>hh', b, 8)
    headers = [list(b[26+i*7:33+i*7]) for i in range(b[25])]
    pos = 26+7*len(headers)
    planes = []
    for head in headers:
        if not head[0]:
            planes.append({}); continue
        tiles = struct.unpack_from('<'+'H'*(w*h), b, pos); pos += 2*w*h
        attrs = []
        for flag in (head[2], head[1]):
            attrs.append(sorted(set(b[pos:pos+w*h])) if flag else [])
            if flag: pos += w*h
        planes.append({'tiles': sorted(set(tiles)), 'attributes': attrs})
        if mid == 501: print('tile256 cells', [(i%w,i//w) for i,t in enumerate(tiles) if t==256])
    capk = (assets/'capk.dat').read_bytes()
    attributes = {}
    for slot, mc in enumerate((b[pos+6], b[pos+8])):
        if mc == 255: continue
        sec = struct.unpack_from('<I', capk, 4+mc*4)[0]
        used = {t & 255 for p in planes for t in p.get('tiles', []) if t >> 8 == slot}
        attributes[mc] = {i:[int.from_bytes(capk[sec+2+i*7:sec+6+i*7], 'big'),
                             int.from_bytes(capk[sec+6+i*7:sec+9+i*7], 'big')] for i in sorted(used)}
    print(json.dumps({'map': mid, 'dimensions': [w,h], 'headers':headers,
        'spawn': list(b[pos:pos+6]), 'tail': list(b[pos+6:pos+25]), 'planes':planes}))
    print('used effects', sorted({v[1] for tiles in attributes.values() for v in tiles.values()}))
    print('animated', {mc:{i:v for i,v in tiles.items() if v[0]&256} for mc,tiles in attributes.items()})
print('constant', (assets/'field_constant.dat').read_bytes()[0x32:0x5b].hex(' '))
chara = (assets/'chara_set.dat').read_bytes()
print('chara_set', len(chara), chara[:140].hex(' '))
boot = (assets/'boot_data.dat').read_bytes()
begin, end = struct.unpack_from('<II', boot, 0x38)
print('anime type table', boot[begin:end].hex(' '))
blob = (root/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so').read_bytes()
def va_read(va, size):
    phoff = struct.unpack_from('<Q', blob, 32)[0]
    entsize, count = struct.unpack_from('<HH', blob, 54)
    for i in range(count):
        p = phoff+i*entsize
        if struct.unpack_from('<I', blob, p)[0] != 1: continue
        off, base = struct.unpack_from('<QQ', blob, p+8)
        n = struct.unpack_from('<Q', blob, p+32)[0]
        if base <= va and va+size <= base+n: return blob[off+va-base:off+va-base+size]
    raise ValueError('VA not mapped')
for va, n in ((0x318954,19),(0x318900,16),(0x318d18,10)):
    print(hex(va), struct.unpack('<'+'i'*n,va_read(va,n*4)))
