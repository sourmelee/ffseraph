"""Audit frozen loader inputs and capture native counts for checkpoint 0.1.56."""
from pathlib import Path
import hashlib
import json
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
WORKSPACE = ROOT.parent


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def main():
    previous = read(ROOT / 'reports/battle-state-fixtures.json')
    checks = 0

    def verify(data, expected, label):
        nonlocal checks
        if hashlib.sha256(data).hexdigest() != expected:
            raise ValueError('Pinned input changed: ' + label)
        checks += 1

    for name in ('field-runtime-0.13.0-manifest.json', 'field-money-source-manifest.json',
                 'field-screen-source-manifest.json', 'battle-core-contract-0.13.0-manifest.json',
                 'battle-handover-source-manifest.json', 'battle-state-source-manifest.json'):
        manifest = read(ROOT / 'reports' / name)
        for row in manifest['files']:
            verify((ROOT / manifest['source_snapshot'] / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['battle_effect']['fixtures']:
        verify((ROOT / previous['battle_effect']['source_snapshot'] / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['local_arm_fixtures']:
        verify((ROOT / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['retail_maps']:
        data = (WORKSPACE / 'Android/proper_obb' / ('mpk0_' + str(row['pack']) + '.dat')).read_bytes()
        verify(data[row['offset']:row['offset'] + row['bytes']], row['sha256'], 'Map' + str(row['map']))
    for key in ('retail_catalog', 'retail_names', 'retail_story_messages', 'retail_formation'):
        row = previous[key]
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['retail_encounter_resources']['files']:
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    imports = [read(ROOT / 'build' / directory / 'manifest.json')
               for directory in ('oracle', 'effect-oracle', 'event-oracle')]
    if imports != previous['imports']:
        raise ValueError('Frozen transport source hashes/inventory changed')
    source = read(ROOT / 'reports/battle-tables-source-manifest.json')
    raw = (WORKSPACE / source['source']).read_bytes()
    verify(raw, source['sha256'], source['source'])
    lines = raw.splitlines(keepends=True)
    for row in source['functions']:
        selected = b''.join(lines[row['first_line'] - 1:row['last_line']])
        verify(selected, row['sha256'], row['name'])
        if len(selected) != row['bytes']:
            raise ValueError('Source range width changed: ' + row['name'])
    battle = (ROOT / 'build/battle-tables-battle-inventory.log').read_text(encoding='utf-8-sig')
    field = (ROOT / 'build/battle-tables-field-inventory.log').read_text(encoding='utf-8-sig')
    native = re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented', battle)
    event = re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless', field)
    loader = re.search(r'(\d+) complete ARM loader records and (\d+) grouped container/retail cases, 0 failures',
                      (ROOT / 'build/battle-tables-contract-tests.log').read_text(encoding='utf-8-sig'))
    if not native or not event or not loader or int(native[2]) or int(event[2]):
        raise ValueError('Missing or failing native inventory output')
    upstream = WORKSPACE / 'Python'
    git = ['git', '-c', 'safe.directory=' + upstream.as_posix(), '-C', str(upstream)]
    previous.update(version='0.1.56', existing_hash_checks=checks,
                    loader_source_authority=source,
                    loader_execution=dict(records=int(loader[1]), separate_grouped_cases=int(loader[2]),
                        native_full_output=True, new_vector_families_imported=[]),
                    native_inventory=dict(battle=dict(zip(('passing', 'failed', 'pending'), map(int, native.groups()))),
                        field=dict(zip(('passing', 'failed', 'pending', 'transports'), map(int, event.groups())))),
                    sibling_head_observed=subprocess.check_output(git + ['rev-parse', 'HEAD'], text=True).strip(),
                    sibling_status_observed=subprocess.check_output(git + ['status', '--porcelain'], text=True))
    (ROOT / 'reports/battle-tables-fixtures.json').write_text(json.dumps(previous, indent=2) + '\n', encoding='utf-8')
    print(f'Verified {checks} frozen source/asset hashes; all three transport manifests unchanged.')
    print('Native inventory:', json.dumps(previous['native_inventory']))
    print('Observed sibling HEAD:', previous['sibling_head_observed'], '(excluded from intake)')
    print('Sibling status:', repr(previous['sibling_status_observed']))


if __name__ == '__main__':
    main()
