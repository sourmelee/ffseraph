"""Audit checkpoint0.1.58 without reading moving FFOracle fixture bytes."""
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
    previous = read(ROOT / 'reports/story-render-fixtures.json')
    checks = 0

    def verify(raw, expected, label):
        nonlocal checks
        if hashlib.sha256(raw).hexdigest() != expected:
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
        raw = (WORKSPACE / 'Android/proper_obb' / ('mpk0_' + str(row['pack']) + '.dat')).read_bytes()
        verify(raw[row['offset']:row['offset'] + row['bytes']], row['sha256'], 'Map' + str(row['map']))
    for key in ('retail_catalog', 'retail_names', 'retail_story_messages', 'retail_formation'):
        row = previous[key]
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['retail_encounter_resources']['files']:
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    source = previous['loader_source_authority']
    raw = (WORKSPACE / source['source']).read_bytes()
    verify(raw, source['sha256'], source['source'])
    lines = raw.splitlines(keepends=True)
    drawing = read(ROOT / 'reports/story-render-source-manifest.json')
    if drawing['source'] != source['source'] or drawing['sha256'] != source['sha256']:
        raise ValueError('Drawing source differs from previously pinned decompile')
    new = read(ROOT / 'reports/story-presentation-source-manifest.json')
    if new['source'] != source['source'] or new['sha256'] != source['sha256']:
        raise ValueError('Presentation source differs from pinned decompile')
    row = new['retail_version']
    verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in source['functions'] + drawing['functions'] + new['functions']:
        verify(b''.join(lines[row['first_line'] - 1:row['last_line']]), row['sha256'], row['name'])
    imports = [read(ROOT / 'build' / folder / 'manifest.json') for folder in ('oracle', 'effect-oracle', 'event-oracle')]
    if imports != previous['imports']:
        raise ValueError('Frozen transport source hashes/inventory changed')
    battle = (ROOT / 'build/story-presentation-battle-inventory.log').read_text(encoding='utf-8-sig')
    field = (ROOT / 'build/story-presentation-field-inventory.log').read_text(encoding='utf-8-sig')
    native = re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented', battle)
    event = re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless', field)
    if not native or not event or int(native[2]) or int(event[2]):
        raise ValueError('Missing or failing native inventory output')
    inventory = dict(battle=dict(zip(('passing', 'failed', 'pending'), map(int, native.groups()))),
                     field=dict(zip(('passing', 'failed', 'pending', 'transports'), map(int, event.groups()))))
    if inventory != previous['native_inventory']:
        raise ValueError('Presentation milestone changed gameplay conformance classification')
    upstream = WORKSPACE / 'Python'
    git = ['git', '-c', 'safe.directory=' + upstream.as_posix(), '-C', str(upstream)]
    previous.update(version='0.1.58', existing_hash_checks=checks, render_source_authority=drawing, presentation_source_authority=new,
                    native_inventory=inventory, new_vector_families_imported=[],
                    opening_executable_sha256=hashlib.sha256((ROOT / 'build/Release/ffseraph_narration.exe').read_bytes()).hexdigest(),
                    sibling_head_observed=subprocess.check_output(git + ['rev-parse', 'HEAD'], text=True).strip(),
                    sibling_status_observed=subprocess.check_output(git + ['status', '--porcelain'], text=True))
    (ROOT / 'reports/story-presentation-fixtures.json').write_text(json.dumps(previous, indent=2) + '\n', encoding='utf-8')
    print(f'Verified {checks} frozen source/asset hashes; all three transport manifests unchanged.')
    print('Native inventory unchanged:', json.dumps(inventory))
    print('Opening executable SHA-256:', previous['opening_executable_sha256'])
    print('Observed sibling HEAD:', previous['sibling_head_observed'], '(excluded from intake)')
    print('Sibling status:', repr(previous['sibling_status_observed']))


if __name__ == '__main__':
    main()
