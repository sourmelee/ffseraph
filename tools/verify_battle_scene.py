"""Audit 0.1.61 without updating older evidence or reading moving expectations."""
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
    previous = read(ROOT / 'reports/battle-actors-fixtures.json')
    checks = 0

    def verify(raw, expected, label):
        nonlocal checks
        if hashlib.sha256(raw).hexdigest() != expected:
            raise ValueError('Pinned input changed: ' + label)
        checks += 1

    for name in ('field-runtime-0.13.0-manifest.json', 'field-money-source-manifest.json',
                 'field-screen-source-manifest.json', 'battle-core-contract-0.13.0-manifest.json',
                 'battle-handover-source-manifest.json', 'battle-state-source-manifest.json',
                 'battle-members-source-manifest.json', 'battle-actors-source-manifest.json'):
        manifest = read(ROOT / 'reports' / name)
        for row in manifest['files']:
            verify((ROOT / manifest['source_snapshot'] / row['source']).read_bytes(), row['sha256'], row['source'])
    projection = manifest['projection']
    verify((ROOT / projection['source']).read_bytes(), projection['sha256'], projection['source'])
    for row in previous['battle_effect']['fixtures']:
        verify((ROOT / previous['battle_effect']['source_snapshot'] / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['local_arm_fixtures']:
        verify((ROOT / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['retail_maps']:
        raw = (WORKSPACE / 'Android/proper_obb' / ('mpk0_' + str(row['pack']) + '.dat')).read_bytes()
        verify(raw[row['offset']:row['offset'] + row['bytes']], row['sha256'], 'Map ' + str(row['map']))
    for key in ('retail_catalog', 'retail_names', 'retail_story_messages', 'retail_formation'):
        row = previous[key]
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['retail_encounter_resources']['files']:
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    source = previous['loader_source_authority']
    raw = (WORKSPACE / source['source']).read_bytes()
    verify(raw, source['sha256'], source['source'])
    lines = raw.splitlines(keepends=True)
    scene = read(ROOT / 'reports/battle-scene-source-manifest.json')
    for authority in (source, previous['render_source_authority'], previous['presentation_source_authority'],
                      previous['member_source_authority'], previous['actor_source_authority'], scene):
        if authority['source'] != source['source'] or authority['sha256'] != source['sha256']:
            raise ValueError('Source authority differs from pinned decompile')
        for row in authority['functions']:
            verify(b''.join(lines[row['first_line'] - 1:row['last_line']]), row['sha256'], row['name'])
    for row in (previous['presentation_source_authority']['retail_version'], previous['member_source_authority']['retail_starting_data']):
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in scene['new_retail_resources']:
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    row = scene['projection']
    verify((ROOT / row['source']).read_bytes(), row['sha256'], row['source'])
    imports = [read(ROOT / 'build' / folder / 'manifest.json') for folder in ('oracle', 'effect-oracle', 'event-oracle')]
    if imports != previous['imports']:
        raise ValueError('Frozen transport source hashes/inventory changed')

    def log(name):
        return (ROOT / 'build' / ('battle-scene-' + name + '.log')).read_text(encoding='utf-8-sig')

    native = re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented', log('battle-inventory'))
    event = re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless', log('field-inventory'))
    if not native or not event:
        raise ValueError('Missing native inventory output')
    inventory = dict(battle=dict(zip(('passing', 'failed', 'pending'), map(int, native.groups()))),
        field=dict(zip(('passing', 'failed', 'pending', 'transports'), map(int, event.groups()))))
    if inventory != previous['native_inventory']:
        raise ValueError('Scene presentation milestone unexpectedly changed gameplay classifications')
    execution = re.search(r'(\d+) randomized complete-image source projections, (\d+) source stores, 0 failures', log('contract-tests'))
    if not execution or tuple(map(int, execution.groups())) != (row['randomized_images'], row['source_store_records']):
        raise ValueError('Source projection coverage differs')
    if '5 grouped source/ownership contracts, 0 failures' not in log('contract-tests'):
        raise ValueError('Missing focused owner contracts')
    if 'retained before BattleScene::InitBtl' not in log('lifecycle') or '68 map-lifecycle cases, 0 failures' not in log('lifecycle'):
        raise ValueError('Missing real opening scene completion proof')
    build = log('build')
    if '100% tests passed, 0 tests failed out of 46' not in build:
        raise ValueError('Full Release CTest run is not green')
    upstream = WORKSPACE / 'Python'
    git = ['git', '-c', 'safe.directory=' + upstream.as_posix(), '-C', str(upstream)]
    previous.update(version='0.1.61', existing_hash_checks=checks, scene_source_authority=scene,
        native_inventory=inventory, new_vector_families_imported=[],
        scene_execution=dict(source_images=int(execution[1]), source_stores=int(execution[2]),
            separate_grouped_contracts=5, live_BattleSceneInit_completed=True, whole_ARM_BattleSceneInit=False,
            InitBtl_executed=False, boundary='frame4274/Map300/game4 before BattleScene::InitBtl'),
        opening_executable_sha256=hashlib.sha256((ROOT / 'build/Release/ffseraph_narration.exe').read_bytes()).hexdigest(),
        sibling_head_observed=subprocess.check_output(git + ['rev-parse', 'HEAD'], text=True).strip(),
        sibling_status_observed=subprocess.check_output(git + ['status', '--porcelain'], text=True))
    (ROOT / 'reports/battle-scene-fixtures.json').write_bytes((json.dumps(previous, indent=2) + '\n').encode('utf-8'))
    print(f'Verified {checks} frozen source/asset hashes; all three transport manifests unchanged.')
    print('Native inventory:', json.dumps(inventory))
    print('Scene execution:', json.dumps(previous['scene_execution']))
    print('Opening executable SHA-256:', previous['opening_executable_sha256'])
    print('Observed sibling HEAD:', previous['sibling_head_observed'], '(excluded from intake)')
    print('Sibling status:', repr(previous['sibling_status_observed']))


if __name__ == '__main__':
    main()
