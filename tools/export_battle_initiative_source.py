"""Freeze the committed executable spec and original InitBtlStatus/caller source."""
from pathlib import Path
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
SPEC_PIN = 'eed03c2703a934ed61c776132ceae231d1ec2f4aa24029d00232d2f6c160b6d1'


def save(path, value):
    path.write_bytes((json.dumps(value, indent=2)+'\n').encode())


def main():
    upstream = ROOT.parent/'Python'
    spec = subprocess.check_output(['git', '-c', 'safe.directory='+upstream.as_posix(),
        '-C', str(upstream), 'show', COMMIT+':ffd/battle/escape.py'])
    if hashlib.sha256(spec).hexdigest() != SPEC_PIN:
        raise ValueError('Committed executable spec differs from pinned intake')
    snapshot = ROOT/'build/battle-initiative-0.13.0'
    target = snapshot/'ffd/battle/escape.py'
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(spec)
    save(ROOT/'reports/battle-initiative-0.13.0-manifest.json', dict(version='0.13.0', commit=COMMIT,
        source_snapshot=snapshot.relative_to(ROOT).as_posix(),
        policy='Committed executable spec only; existing fixture bytes unchanged, moving sibling excluded.',
        files=[dict(source='ffd/battle/escape.py', bytes=len(spec), sha256=SPEC_PIN)]))
    raw = (ROOT.parent/SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned original source changed')
    lines = raw.splitlines(keepends=True)
    functions = []
    for name in ('BattleClass::InitBtlStatus()', 'BattleClass::InitBtl()'):
        first = next(i for i, line in enumerate(lines) if line.strip() == ('// '+name).encode())
        last = next(i for i in range(first+1, len(lines)) if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    save(ROOT/'reports/battle-initiative-source-manifest.json', dict(source=SOURCE, sha256=PIN,
        functions=functions, frozen_oracle_checkpoint=COMMIT,
        evidence='Original-source authority and existing nine isolated ARM init-driver outputs; no new vector projection'))
    print('Frozen committed initiative spec and two original function hashes; no changed fixture outputs.')


if __name__ == '__main__':
    main()
