"""Freeze timing/row authority at the existing gameplay pin, never sibling HEAD."""
from pathlib import Path
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'


def main():
    raw = (ROOT.parent/SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned original decompile changed')
    lines = raw.splitlines(keepends=True)
    functions = []
    for name in ('BattleClass::CheckEnemyPosition()', 'BattleClass::SetStartATB()',
                 'BattleClass::InitBaseTimer()', 'BattleClass::InitATBWait(BTLACT&)',
                 'BattleClass::CalcMyTimer(BTLACT&)'):
        first = next(i for i, line in enumerate(lines) if line.strip() == ('// '+name).encode())
        last = next(i for i in range(first+1, len(lines)) if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    upstream = ROOT.parent/'Python'
    snapshot = ROOT/'build/battle-timing-0.13.0'
    files = []
    for name in ('ffd/battle/scheduler.py', 'ffd/battle/status.py', 'ffd/battle/action.py'):
        raw = subprocess.check_output(['git', '-c', 'safe.directory='+upstream.as_posix(),
            '-C', str(upstream), 'show', COMMIT+':'+name])
        target = snapshot/name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(raw)
        files.append(dict(source=name, bytes=len(raw), sha256=hashlib.sha256(raw).hexdigest()))
    manifest = dict(source=SOURCE, sha256=PIN, functions=functions,
        frozen_oracle_checkpoint=COMMIT, source_snapshot=snapshot.relative_to(ROOT).as_posix(), files=files,
        evidence='Original source/committed specs plus 38 existing isolated ARM timing vectors; row cases separately source-derived; all 150 whole actions pending')
    (ROOT/'reports/battle-timing-source-manifest.json').write_bytes((json.dumps(manifest, indent=2)+'\n').encode())
    print('Pinned five original timing/row functions and three committed0.13.0 models; no expected output changes.')


if __name__ == '__main__':
    main()
