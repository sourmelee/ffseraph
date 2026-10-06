"""Freeze battle draw source and background projections, never ARM claims."""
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
    for name in ('BattleClass::BattleDraw(MtxGraphics3D*)',
                 'BattleClass::DrawBtlBg(MtxGraphics3D*)',
                 'MtxAnmCtrl::Draw(MtxGraphics3D&)',
                 'MtxAnmData::Draw(MtxGraphics3D&, MtxTexture**, int, int, vector3&, int, int)',
                 'MtxSpriteManager::Sort()',
                 'MtxSpriteManager::SetObjctManager(MtxObjManager&)',
                 'App::setScreenRatio(MtxGraphics3D&)',
                 'BattleClass::AppearBtlCharacter()',
                 'BattleClass::SetPlayerBasePos(BTLACT&)'):
        first = next(i for i, line in enumerate(lines) if line.strip() == ('// '+name).encode())
        last = next(i for i in range(first+1, len(lines)) if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    rows = ['SERAPH_BATTLE_BACKGROUND_SOURCE_V1']
    for width, height, phase, timer, shake in itertools.product((650,651), (398,399), (0,1), (0,5,10), ((0,0),(-3,2))):
        # Literal DrawBtlBg expressions. All these inputs/intermediates are
        # exactly representable in float32, including the half-pixel centers.
        scale = 1+max(0, min(.25, (10-timer)*.25/10)) if phase == 1 else 1
        alpha = min(255, timer*128//10+128) if phase == 1 else 255
        w, h = scale*(width+4), scale*height
        rows.append(' '.join(map(str, (width,height,phase,timer,*shake,
            int(shake[0]+(640-w)*.5),int(shake[1]+(384-h)*.5),w,h,0xffffff00|alpha))))
    path = ROOT/'tests/fixtures/battle_background_source.txt'
    path.write_bytes(('\n'.join(rows)+'\n').encode())
    asset = ROOT.parent/'Android/proper_obb/btlbg0_0.png'
    manifest = dict(source=SOURCE, sha256=PIN, functions=functions,
        projection=dict(source=path.relative_to(ROOT).as_posix(), cases=len(rows)-1,
            sha256=hashlib.sha256(path.read_bytes()).hexdigest(), evidence='Original-source geometry/color projection; not ARM execution'),
        new_retail_resources=[dict(source='Android/proper_obb/btlbg0_0.png', bytes=asset.stat().st_size,
            sha256=hashlib.sha256(asset.read_bytes()).hexdigest())],
        frozen_oracle_checkpoint='35d1207868f7ef3b072d0d529b5b08a56b4bdb96')
    (ROOT/'reports/battle-render-source-manifest.json').write_bytes((json.dumps(manifest,indent=2)+'\n').encode())
    print(f'Exported {len(rows)-1} source background cases, {len(functions)} function hashes and one retail background pin.')


if __name__ == '__main__':
    main()
