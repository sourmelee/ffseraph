"""Freeze source evidence for the ordered InitBtl prefix, never whole ARM InitBtl."""
from pathlib import Path
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'


def main():
    raw = (ROOT.parent / SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned decompile changed')
    lines = raw.splitlines(keepends=True)
    names = ['BattleClass::InitBtl()', 'BattleClass::InitBtlPlayerParam()',
             'BattleClass::SetBtlPlayerParam(BTLACT&, int)',
             'BattleClass::SetBtlPlayerAbility(BTLACT&)',
             'GameClass::CreateMemberSelectAbilityList(MEMBER_STATUS&, bool)',
             'GameClass::SetJobStatus(MEMBER_STATUS&, bool)']
    functions = []
    for name in names:
        first = next(i for i, line in enumerate(lines) if line.strip() == ('// ' + name).encode())
        last = next(i for i in range(first + 1, len(lines)) if lines[i].rstrip(b'\r\n') == b'}')
        functions.append(dict(name=name, first_line=first+1, last_line=last+1,
            sha256=hashlib.sha256(b''.join(lines[first:last+1])).hexdigest()))
    first = functions[0]['first_line'] - 1
    end = next(i for i in range(first, len(lines)) if lines[i].strip() == b'InitBtlPlayerParam(this);')
    pattern = re.compile(r'\*\(undefined([1248]) \*\)\(this \+ (0x[0-9a-f]+)\) = (0x[0-9a-f]+|[0-9]+);')
    rows = ['SERAPH_BATTLE_INIT_SOURCE_V1']
    for line in lines[first:end]:
        match = pattern.fullmatch(line.decode().strip())
        if match:
            width, offset, value = match.groups()
            rows.append(f'{int(offset, 0):x} {width} {int(value, 0):x}')
    if len(rows) != 22 or not rows[1].startswith('7dbc '):
        raise ValueError('Unexpected InitBtl direct-store prefix')
    fixture = ROOT/'tests/fixtures/battle_init_source.txt'
    fixture.write_bytes(('\n'.join(rows)+'\n').encode())
    manifest = dict(source=SOURCE, sha256=PIN, functions=functions,
        projection=dict(source=fixture.relative_to(ROOT).as_posix(),
            sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(), source_store_records=len(rows)-1,
            evidence='Direct source stores before InitBtlPlayerParam; actor reset separately verified; not ARM whole InitBtl'),
        frozen_oracle_checkpoint='35d1207868f7ef3b072d0d529b5b08a56b4bdb96')
    (ROOT/'reports/battle-init-source-manifest.json').write_bytes((json.dumps(manifest, indent=2)+'\n').encode())
    print(f'Exported {len(rows)-1} direct InitBtl prefix stores and {len(functions)} original function hashes.')


if __name__ == '__main__':
    main()
