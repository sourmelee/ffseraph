"""Pin original background/init source and a separate committed Opus review."""
from pathlib import Path
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
GAMEPLAY = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
REVIEW = 'b962eb16829c730d346c5604513eac674957430d'


def save(path, data):
    path.write_bytes((json.dumps(data, indent=2)+'\n').encode())


def main():
    raw = (ROOT.parent/SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned original decompile changed')
    lines = raw.splitlines(keepends=True)
    functions = []
    for name in ('BattleClass::InitBtl()', 'PaletteCtrlClass::DisposeImage(int)',
                 'PaletteCtrlClass::ReadResourceImageForICP(char const*, int)'):
        first = next(i for i, line in enumerate(lines) if line.strip() == ('// '+name).encode())
        last = next(i for i in range(first+1, len(lines)) if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    save(ROOT/'reports/battle-background-source-manifest.json', dict(source=SOURCE, sha256=PIN,
        functions=functions, frozen_oracle_checkpoint=GAMEPLAY,
        evidence='Original source plus existing pinned retail bsc/background bytes; grouped native tests, no new ARM vectors'))
    upstream = ROOT.parent/'Python'
    snapshot = ROOT/'build/fforacle-review-0.16.2'
    rows = []
    for name in ('ffd/__init__.py', 'CHANGELOG.md', 'docs/development/engine_notes_0_16.md',
                 'docs/development/ports.md', 'docs/development/contract_ffseraph_saves.md'):
        raw = subprocess.check_output(['git', '-c', 'safe.directory='+upstream.as_posix(),
            '-C', str(upstream), 'show', REVIEW+':'+name])
        target = snapshot/name;target.parent.mkdir(parents=True, exist_ok=True);target.write_bytes(raw)
        rows.append(dict(source=name, bytes=len(raw), sha256=hashlib.sha256(raw).hexdigest()))
    save(ROOT/'reports/fforacle-review-0.16.2-manifest.json', dict(version='0.16.2', commit=REVIEW,
        source_snapshot=snapshot.relative_to(ROOT).as_posix(), files=rows,
        policy='Review only. No new gameplay models/vectors/expectations consumed; battle milestone remains pinned to FFOracle0.13.0/35d1207.'))
    print('Frozen three original function slices and five committed review-only files. No fixture changes.')


if __name__ == '__main__':
    main()
