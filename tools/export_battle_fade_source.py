"""Pin the existing original scene caller, fade and drawing evidence."""
from pathlib import Path
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
FUNCTIONS = (
    'BattleClass::BattleScene()',
    'BattleClass::BattleSceneDraw(MtxGraphics3D*)',
    'BattleClass::BattleDraw(MtxGraphics3D*)',
    'BattleClass::DrawEnemyParamWindow(MtxGraphics3D*)',
    'BattleClass::CalcEnemyGroup()',
    'GameClass::GetColor(int, int, int, int)',
    'GameClass::run(MtxGraphics3D*)',
    'GameClass::MainFunc()',
    'MtxAnmData::Draw(MtxGraphics3D&, MtxTexture**, int, int, vector3&, int, int)',
    'color4b::Mul(color4b const&)',
)


def main():
    raw = (ROOT.parent/SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned original decompile changed')
    lines = raw.splitlines(keepends=True)
    functions = []
    for name in FUNCTIONS:
        marker = ('// '+name).encode('utf-8')
        first = next(i for i, line in enumerate(lines) if line.strip() == marker)
        last = next(i for i in range(first+1, len(lines))
                    if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    manifest = dict(source=SOURCE, sha256=PIN, functions=functions,
        frozen_oracle_checkpoint=COMMIT,
        reused_model_authority='reports/battle-timing-source-manifest.json',
        files=[],
        evidence='Original scene caller/state1 color fade, drawing order and draw-side enemy-group source; reuse frozen0.13.0 gameplay authority without sibling intake; source-derived native contracts only, no new ARM vectors or full BattleDraw/HUD parity claim')
    (ROOT/'reports/battle-fade-source-manifest.json').write_bytes(
        (json.dumps(manifest, indent=2)+'\n').encode('utf-8'))
    print('Pinned ten original caller/fade/draw/group/color function slices; no new sibling intake, vectors or expected output changes.')


if __name__ == '__main__':
    main()
