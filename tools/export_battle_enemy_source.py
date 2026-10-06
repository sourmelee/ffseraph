"""Freeze original enemy model/position branches; source projection, not ARM."""
from pathlib import Path
import hashlib
import itertools
import json

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'


def main():
    raw = (ROOT.parent/SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned original source changed')
    lines = raw.splitlines(keepends=True)
    functions = []
    for name in ('BattleClass::SetBtlEnemyParam(BTLACT&, int, int, int, int)',
                 'BattleClass::SetBtlEnemyModel(BTLACT&, int, int, bool)',
                 'MtxAnmCtrl::Initialize()', 'MtxAnmCtrl::CopyAnimeData(MtxAnmCtrl*)',
                 'MtxAnmCtrl::SetAnimeID(int)', 'BattleClass::SetBtlEquipParam(BTLACT&)',
                 'PaletteCtrlClass::ReadResourceImageForICP(char const*, int)'):
        first = next(i for i, line in enumerate(lines) if line.strip() == ('// '+name).encode())
        last = next(i for i in range(first+1, len(lines)) if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    rows = ['SERAPH_BATTLE_ENEMY_POSITION_SOURCE_V1']
    for width, height, x, y, flags, sub in itertools.product((32,35), (48,51),
            (-173,0,140), (-91,0,116), (0,1,2,3), (0,3)):
        # Literal source branch/SCVTF-FADD-FCVTZS projection. Small integer and
        # half-pixel values are exact float32; int() truncates negative centres.
        box = (32,48) if sub > 0 else (width,height)
        rows.append(' '.join(map(str, (width,height,x,y,flags,sub,*box,
            int(x+box[0]*0.5),int(y+box[1]*0.5),66 if flags&2 else 532,
            0 if flags&2 else 5,0 if flags&1 else 1,0 if flags&1 else 43,
            128 if flags&1 else 0,0x4000000 if flags&1 else 0,
            0x10000 if flags&2 else 0))))
    path = ROOT/'tests/fixtures/battle_enemy_position_source.txt'
    path.write_bytes(('\n'.join(rows)+'\n').encode())
    resources = []
    for name in ('fldchr20_0.png','mon66_0.png'):
        asset = ROOT.parent/'Android/proper_obb'/name
        resources.append(dict(source='Android/proper_obb/'+name, bytes=asset.stat().st_size,
            sha256=hashlib.sha256(asset.read_bytes()).hexdigest()))
    manifest = dict(source=SOURCE, sha256=PIN, functions=functions,
        projection=dict(source=path.relative_to(ROOT).as_posix(), cases=len(rows)-1,
            sha256=hashlib.sha256(path.read_bytes()).hexdigest(), evidence='Original-source branch/centre projection; not ARM execution'),
        new_retail_resources=resources, frozen_oracle_checkpoint='35d1207868f7ef3b072d0d529b5b08a56b4bdb96')
    (ROOT/'reports/battle-enemy-source-manifest.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
    print(f'Exported {len(rows)-1} source enemy cases, {len(functions)} function hashes and {len(resources)} retail asset pins.')


if __name__ == '__main__':
    main()
