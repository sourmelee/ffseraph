"""Export source-derived scene reset writes; not an ARM-execution fixture.

The source parser preserves every direct BC store, memset, and the 32-row script
reset in BattleSceneInit after InitEffectWork and before persistent member work.
Native tests compare the entire randomized BattleClass image against these
writes. It deliberately excludes UI pointer addresses and actor/effect services.
"""
from pathlib import Path
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'


def export():
    raw = (ROOT.parent / SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Original source differs from the existing pinned decompile')
    lines = raw.splitlines(keepends=True)
    rows = ['SERAPH_BATTLE_SCENE_SOURCE_V1']
    store = re.compile(r'\*\(undefined([1248]) \*\)\(this \+ (0x[0-9a-f]+|[0-9]+)\) = (0x[0-9a-f]+|[0-9]+);')
    byte = re.compile(r'this\[(0x[0-9a-f]+)\] = \(BattleClass\)(0x[0-9a-f]+);')
    memory = re.compile(r'memset\(this \+ (0x[0-9a-f]+),(0x[0-9a-f]+|[0-9]+),(0x[0-9a-f]+)\);')
    row_store = re.compile(r'\*\(undefined([1248]) \*\)(pBVar17|\(pBVar17 \+ (-?(?:0x[0-9a-f]+|[0-9]+))\)) = (0x[0-9a-f]+|[0-9]+);')
    for line in lines[61441:61569]:
        text = line.decode('utf-8').strip()
        match = store.fullmatch(text)
        if match:
            width, at, value = match.groups()
            rows.append(f'word {int(at, 0):x} {width} {int(value, 0):x}')
        match = byte.fullmatch(text)
        if match:
            at, value = match.groups()
            rows.append(f'word {int(at, 0):x} 1 {int(value, 0):x}')
        match = memory.fullmatch(text)
        if match:
            at, value, size = match.groups()
            rows.append(f'fill {int(at, 0):x} {int(size, 0)} {int(value, 0):x}')
        if text == 'pBVar17 = this + 0x81e4;':
            stores = []
            for row_line in lines[61488:61505]:
                match = row_store.fullmatch(row_line.decode('utf-8').strip())
                if match:
                    width, _, relative, value = match.groups()
                    stores.append((int(width), int(relative or '0', 0), int(value, 0)))
            if len(stores) != 7:
                raise ValueError('Expected six u64 row spans and final u32 type sentinel')
            for row in range(32):
                for width, relative, value in stores:
                    rows.append(f'word {0x81e4 + row * 0x2c + relative:x} {width} {value:x}')
    if not any(row.startswith('word 158 ') for row in rows) or len(rows) < 300:
        raise ValueError('Incomplete source write projection')
    fixture = ROOT / 'tests/fixtures/battle_scene_source.txt'
    fixture.write_bytes(('\n'.join(rows) + '\n').encode('utf-8'))
    names = ['BattleClass::BattleSceneInit()', 'BattleClass::InitEffectWork(int)',
             'MtxTextureManager::InitReferenceWork(int, int)', 'MtxTexture::Release()',
             'MtxTexture::InitReferenceWork()', 'BufferControl::Load()', 'BufferControl::Get()',
             'BufferControl::Release()', 'GameClass::LoadMessageData()',
             'GameClass::GetSystemMessage(int)', 'MenuWidget::MenuWidget()',
             'MenuWidget::Initialize()', 'JobsMenuItemListControl::Initialize()',
             'JobsMenuButton::JobsMenuButton(int, int, int, char const*, int, int, int, int)']
    ranges = []
    for name in names:
        first = next(i for i, line in enumerate(lines) if line.strip() == ('// ' + name).encode('utf-8'))
        last = next(i for i in range(first + 1, len(lines)) if lines[i].rstrip(b'\r\n') == b'}')
        ranges.append(dict(name=name, first_line=first + 1, last_line=last + 1,
                           sha256=hashlib.sha256(b''.join(lines[first:last + 1])).hexdigest()))
    first, last = 128176, 128219
    ranges.append(dict(name='GameClass::init shared manager capacities (subrange)', first_line=first,
                       last_line=last, sha256=hashlib.sha256(b''.join(lines[first-1:last])).hexdigest()))
    first,last=135080,135090
    ranges.append(dict(name='InitGameData settings / command-memory default (subrange)', first_line=first,
                       last_line=last, sha256=hashlib.sha256(b''.join(lines[first-1:last])).hexdigest()))
    manifest = dict(source=SOURCE, sha256=PIN, functions=ranges,
                    projection=dict(source=fixture.relative_to(ROOT).as_posix(),
                                    sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(),
                                    source_store_records=len(rows)-1, randomized_images=32,
                                    evidence='Source projection, not ARM execution or whole SceneInit verification'),
                    new_retail_resources=[dict(source='Android/proper_obb/bsc.dat',
                        sha256=hashlib.sha256((ROOT.parent/'Android/proper_obb/bsc.dat').read_bytes()).hexdigest())])
    (ROOT/'reports/battle-scene-source-manifest.json').write_bytes((json.dumps(manifest, indent=2)+'\n').encode('utf-8'))
    print(f'Exported {len(rows)-1} original-source store records; 32 randomized native image comparisons, separate from ARM totals.')


if __name__ == '__main__':
    export()
