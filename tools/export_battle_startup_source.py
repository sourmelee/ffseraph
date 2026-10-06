"""Pin InitBtl's tail and manager ownership using already frozen authority."""
from pathlib import Path
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
START_PIN = '4e9348443bd6583dc781572abf911aedc341d453691a6f0cf3d3e0e58b26f1de'
FUNCTIONS = (
    'BattleClass::InitBtl()',
    'BattleClass::BattleScene()',
    'GameClass::ReserveSoft(int, int)',
    'BattleClass::BattleSceneDraw(MtxGraphics3D*)',
    'SoundCtrlClass::ReserveBGM(int, bool)',
    'setMemoryListType(int)',
    'resetMemoryListType()',
    'MtxAnmCtrl::Exec()',
    'MtxAnmCtrl::Draw(MtxGraphics3D&)',
    'MtxAnmManager::Exec()',
    'MtxObjCtrl::Exec()',
    'MtxObjManager::Exec()',
    'MtxSpriteManager::SetObjctManager(MtxObjManager&)',
    'BattleClass::SetBtlPlayerParam(BTLACT&, int)',
    'BattleClass::SetBtlEnemyParam(BTLACT&, int, int, int, int)',
    'MtxObjCtrl::Release()',
    'BattleClass::ReleaseBtlEnemyParam()',
)


def main():
    raw = (ROOT.parent/SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned original decompile changed')
    lines = raw.splitlines(keepends=True)
    functions = []
    for name in FUNCTIONS:
        first = next(i for i, line in enumerate(lines)
                     if line.strip() == ('// '+name).encode('utf-8'))
        last = next(i for i in range(first+1, len(lines))
                    if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    snapshot = ROOT/'build/battle-appearance-0.13.0'
    name = 'ffd/battle/start.py'
    start = (snapshot/name).read_bytes()
    if hashlib.sha256(start).hexdigest() != START_PIN:
        raise ValueError('Previously frozen committed0.13.0 start.py changed')
    manifest = dict(source=SOURCE, sha256=PIN, functions=functions,
        frozen_oracle_checkpoint=COMMIT,
        source_snapshot=snapshot.relative_to(ROOT).as_posix(),
        files=[dict(source=name, bytes=len(start), sha256=START_PIN)],
        evidence='Original InitBtl tail/caller/manager source and previously frozen committed start spec; ownership byte18 is distinct from active byte19 and embedded model visibility; no new sibling intake or ARM/vector promotion')
    (ROOT/'reports/battle-startup-source-manifest.json').write_bytes(
        (json.dumps(manifest, indent=2)+'\n').encode('utf-8'))
    print('Pinned seventeen original startup/caller/manager/ownership function slices and verified existing committed0.13.0 start.py; no vector or expected output changes.')


if __name__ == '__main__':
    main()
