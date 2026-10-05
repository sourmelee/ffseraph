"""Verify frozen inputs and record the actual 0.1.54 encounter asset provenance."""
from pathlib import Path
import hashlib
import json
import struct
import subprocess

ROOT = Path(__file__).resolve().parents[1]
WORKSPACE = ROOT.parent
ASSETS = WORKSPACE / 'Android/proper_obb'
REPORT = ROOT / 'reports/battle-handover-fixtures.json'


def read(path):
    return json.loads(path.read_text(encoding='utf-8'))


def digest(data):
    return hashlib.sha256(data).hexdigest()


def main():
    previous = read(ROOT / 'reports/first-battle-fixtures.json')
    current = read(REPORT) if REPORT.exists() else None
    checks = 0

    def verify(data, expected, label):
        nonlocal checks
        if digest(data) != expected:
            raise ValueError('Pinned input changed: ' + label)
        checks += 1

    for name in ('field-runtime-0.13.0-manifest.json', 'field-money-source-manifest.json',
                 'field-screen-source-manifest.json', 'battle-core-contract-0.13.0-manifest.json'):
        manifest = read(ROOT / 'reports' / name)
        for row in manifest['files']:
            verify((ROOT / manifest['source_snapshot'] / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['battle_effect']['fixtures']:
        verify((ROOT / previous['battle_effect']['source_snapshot'] / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['local_arm_fixtures']:
        verify((ROOT / row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['retail_maps']:
        data = (ASSETS / ('mpk0_' + str(row['pack']) + '.dat')).read_bytes()
        verify(data[row['offset']:row['offset'] + row['bytes']], row['sha256'], 'Map' + str(row['map']))
    for key in ('retail_catalog', 'retail_names', 'retail_story_messages', 'retail_formation'):
        row = previous[key]
        verify((WORKSPACE / row['source']).read_bytes(), row['sha256'], row['source'])
    imports = [read(ROOT / 'build' / directory / 'manifest.json') for directory in ('oracle', 'effect-oracle', 'event-oracle')]
    assert imports[:2] == previous['imports'][:2]
    assert imports[2]['fixtures'][:-1] == previous['imports'][2]['fixtures']
    assert imports[2]['fixtures'][-1]['sha256'] == '4dd0385510249275cc59ebd026cc0843241304ee8ef6818c57f4c233ab2f0586'
    doc = ROOT / 'build/battle-core-contract-0.13.0/docs/formats/effects.md'
    verify(doc.read_bytes(), '3d240c48a72f3761d74c616a3ec7e3177473ff814b0bad7c03e23235398c2766', 'effects.md')
    spec = dict(commit=previous['field_commit'], source_snapshot='build/battle-core-contract-0.13.0',
                policy='Additional committed encounter presentation authority; existing eight-document manifest preserved.',
                files=[dict(source='docs/formats/effects.md', sha256=digest(doc.read_bytes()), bytes=doc.stat().st_size)])
    files = []
    for name in ('field_constant.dat', 'btlefc_sp.dat', 'btlanm_sp.dat', 'efcimg1_4_0'):
        path = ASSETS / name
        if not path.is_file():
            path = next((ASSETS / (name + ext) for ext in ('.dat', '.png') if (ASSETS / (name + ext)).is_file()))
        row = dict(source='Android/proper_obb/' + path.name, sha256=digest(path.read_bytes()), bytes=path.stat().st_size)
        if current:
            expected = next(r for r in current['retail_encounter_resources']['files'] if r['source'] == row['source'])
            verify(path.read_bytes(), expected['sha256'], row['source'])
        files.append(row)
    data = (ASSETS / 'btlefc_sp.dat').read_bytes()
    bank = struct.unpack_from('<I', data, 4 + 6 * 4)[0]
    begin = bank + struct.unpack_from('<I', data, bank + 4 + 45 * 4)[0]
    end = bank + struct.unpack_from('<I', data, bank + 4 + 46 * 4)[0]
    previous.update(version='0.1.54', imports=imports, verified=True, existing_hash_checks=checks)
    previous['field_native_inventory'] = dict(passed=920, failed=0, pending=3085, transports=17,
        passing_families=['message', 'screen', 'scene'], handover_complete_subset=dict(getref=60, encount=60), handover_pause_pending=60)
    previous['encounter_effect_spec'] = spec
    previous['retail_encounter_resources'] = dict(files=files,
        effect=dict(bank=6, entry=45, offset=begin, bytes=end-begin, sha256=digest(data[begin:end]), duration=32, layers=7),
        animation=dict(bank=3, entry=4, bindings=2, texture=[1,4,0]),
        native_scope='Native preparation/evaluation/pools; encounter drawing and event-layer composition remain presentation seams.')
    previous['retail_formation']['scope'] = 'Native pending-request formation load; no initialized battle actors or completed battle.'
    previous['retail_formation']['native_result'] = previous['retail_formation'].pop('model_inspection')
    previous['live_handover'] = dict(request_frame=4238, map=300, generation=9, event=257, block=11,
        payload=406, opcode=80, packet='5001000001000101000201000301000401000501000600',
        operands=[150,0,0,2,31,18,2], lost_return_variable=1, encounter_flags=10, start_flags=26,
        members=[0], effect_start=4239, effect_release=4273, end_frame=4274, game_mode=4,
        field_mode=0x40004, next_field_mode=0x40100, return_map=300, return_mode=3,
        boundary='Before native BattleSceneInit/InitBtl; no completed battle or field return')
    upstream = WORKSPACE / 'Python'
    cmd = ['git', '-c', 'safe.directory=' + upstream.as_posix(), '-C', str(upstream)]
    previous['sibling_head_observed'] = subprocess.check_output(cmd + ['rev-parse', 'HEAD'], text=True).strip()
    previous['sibling_status_observed'] = subprocess.check_output(cmd + ['status', '--porcelain'], text=True)
    REPORT.write_text(json.dumps(previous, indent=2) + '\n', encoding='utf-8')
    (ROOT / 'reports/battle-handover-source-manifest.json').write_text(json.dumps(spec, indent=2) + '\n', encoding='utf-8')
    print('Verified frozen source/asset hashes:', checks, '; previous fixtures/expectations unchanged.')
    print(json.dumps(dict(encounter_resources=files, added_authority=spec), indent=2))


if __name__ == '__main__':
    main()
