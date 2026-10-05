"""Audit the frozen 0.1.55 battle-state inputs without updating older reports."""
from pathlib import Path
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]
WORKSPACE = ROOT.parent


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def main():
    previous = read(ROOT / 'reports/battle-handover-fixtures.json')
    checks = 0

    def verify(data, expected, label):
        nonlocal checks
        if hashlib.sha256(data).hexdigest() != expected:
            raise ValueError('Pinned input changed: ' + label)
        checks += 1

    manifests = ('field-runtime-0.13.0-manifest.json', 'field-money-source-manifest.json',
                 'field-screen-source-manifest.json', 'battle-core-contract-0.13.0-manifest.json',
                 'battle-handover-source-manifest.json', 'battle-state-source-manifest.json')
    for name in manifests:
        manifest = read(ROOT / 'reports' / name)
        for row in manifest['files']:
            path = ROOT / manifest['source_snapshot'] / row['source']
            # Only restore this milestone's three pinned model files. Never read
            # FFOracle working-tree bytes or silently refresh an existing file.
            if not path.exists() and name == 'battle-state-source-manifest.json':
                upstream = WORKSPACE / 'Python'
                raw = subprocess.check_output(['git', '-c', 'safe.directory=' + upstream.as_posix(),
                    '-C', str(upstream), 'show', manifest['commit'] + ':' + row['source']])
                if hashlib.sha256(raw).hexdigest() != row['sha256']:
                    raise ValueError('Committed recovery differs: ' + row['source'])
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(raw)
            verify(path.read_bytes(), row['sha256'], row['source'])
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
    upstream = WORKSPACE / 'Python'
    git = ['git', '-c', 'safe.directory=' + upstream.as_posix(), '-C', str(upstream)]
    current = previous
    routine = read(ROOT / previous['battle_effect']['source_snapshot'] / 'battle_oracle_vectors.json')
    current.update(version='0.1.55', imports=imports, existing_hash_checks=checks,
                   state_authority=read(ROOT / 'reports/battle-state-source-manifest.json'),
                   state_intake=dict(routine_inputs=len(routine['cases']), equipment_inputs=len(routine['equip']), loader_images=len(routine['loaders']),
                       gameplay_pass_count_changed=False, new_vector_families_imported=[]),
                   sibling_head_observed=subprocess.check_output(git + ['rev-parse', 'HEAD'], text=True).strip(),
                   sibling_status_observed=subprocess.check_output(git + ['status', '--porcelain'], text=True))
    (ROOT / 'reports/battle-state-fixtures.json').write_text(json.dumps(current, indent=2) + '\n', encoding='utf-8')
    print(f'Verified {checks} frozen source/asset hashes; all three transport manifests unchanged.')
    print('Battle state source manifest:', json.dumps(current['state_authority'], indent=2))
    print('Observed sibling HEAD:', current['sibling_head_observed'], '(excluded from intake)')
    print('Sibling status:', repr(current['sibling_status_observed']))


if __name__ == '__main__':
    main()
