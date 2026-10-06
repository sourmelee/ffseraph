"""Audit battle art preparation without changing the retained live boundary."""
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
    previous = read(ROOT/'reports/battle-enemy-fixtures.json')
    checks = 0

    def verify(raw, expected, label):
        nonlocal checks
        if hashlib.sha256(raw).hexdigest() != expected:
            raise ValueError('Pinned input changed: '+label)
        checks += 1

    for name in ('field-runtime-0.13.0-manifest.json', 'field-money-source-manifest.json',
                 'field-screen-source-manifest.json', 'battle-core-contract-0.13.0-manifest.json',
                 'battle-handover-source-manifest.json', 'battle-state-source-manifest.json',
                 'battle-members-source-manifest.json', 'battle-actors-source-manifest.json'):
        manifest = read(ROOT/'reports'/name)
        for row in manifest['files']:
            verify((ROOT/manifest['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])
    row = manifest['projection']
    verify((ROOT/row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['battle_effect']['fixtures']:
        verify((ROOT/previous['battle_effect']['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['local_arm_fixtures']:
        verify((ROOT/row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['retail_maps']:
        raw = (WORKSPACE/'Android/proper_obb'/('mpk0_'+str(row['pack'])+'.dat')).read_bytes()
        verify(raw[row['offset']:row['offset']+row['bytes']], row['sha256'], 'Map '+str(row['map']))
    for key in ('retail_catalog', 'retail_names', 'retail_story_messages', 'retail_formation'):
        row = previous[key]
        verify((WORKSPACE/row['source']).read_bytes(), row['sha256'], row['source'])
    for row in previous['retail_encounter_resources']['files']:
        verify((WORKSPACE/row['source']).read_bytes(), row['sha256'], row['source'])
    source = previous['loader_source_authority']
    raw = (WORKSPACE/source['source']).read_bytes()
    verify(raw, source['sha256'], source['source'])
    lines = raw.splitlines(keepends=True)
    enemy = read(ROOT/'reports/battle-enemy-source-manifest.json')
    render = read(ROOT/'reports/battle-render-source-manifest.json')
    authorities = (source, previous['render_source_authority'], previous['presentation_source_authority'],
                   previous['member_source_authority'], previous['actor_source_authority'],
                   previous['scene_source_authority'], previous['init_source_authority'],
                   previous['player_source_authority'], enemy, render)
    for authority in authorities:
        if authority['source'] != source['source'] or authority['sha256'] != source['sha256']:
            raise ValueError('Source authority differs from pinned decompile')
        for row in authority['functions']:
            verify(b''.join(lines[row['first_line']-1:row['last_line']]), row['sha256'], row['name'])
    for row in (previous['presentation_source_authority']['retail_version'], previous['member_source_authority']['retail_starting_data']):
        verify((WORKSPACE/row['source']).read_bytes(), row['sha256'], row['source'])
    for authority in (previous['scene_source_authority'], previous['player_source_authority'], enemy, render):
        for row in authority['new_retail_resources']:
            verify((WORKSPACE/row['source']).read_bytes(), row['sha256'], row['source'])
    for authority in (previous['scene_source_authority'], previous['init_source_authority'], previous['player_source_authority'], enemy, render):
        row = authority['projection']
        verify((ROOT/row['source']).read_bytes(), row['sha256'], row['source'])
    imports = [read(ROOT/'build'/folder/'manifest.json') for folder in ('oracle', 'effect-oracle', 'event-oracle')]
    if imports != previous['imports']:
        raise ValueError('Frozen transport source hashes/inventory changed')

    def log(name):
        return (ROOT/'build'/('battle-render-'+name+'.log')).read_text(encoding='utf-8-sig')

    native = re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented', log('battle-inventory'))
    event = re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless', log('field-inventory'))
    if not native or not event:
        raise ValueError('Missing native inventory output')
    inventory = dict(battle=dict(zip(('passing', 'failed', 'pending'), map(int, native.groups()))),
        field=dict(zip(('passing', 'failed', 'pending', 'transports'), map(int, event.groups()))))
    if inventory != previous['native_inventory']:
        raise ValueError('Measured gameplay inventory changed during rendering milestone')
    if 'action: 0 pass, 0 fail, 150 not implemented' not in log('battle-inventory'):
        raise ValueError('Whole action inventory changed')
    for text in ('48 source-derived background geometry/color cases, 0 failures; not ARM cases',
                 '3 grouped raster/controller/live rendering contracts, 0 failures; no new ARM conformance cases',
                 'LIVE_BATTLE_RENDER frame4274/Map300 before InitBtlStatus',
                 '288 source-derived enemy model/centre/flag cases, 0 failures; not ARM cases',
                 '2 grouped retail/guard enemy contracts, 0 failures; no new ARM conformance cases',
                 '256 source-derived appearance branches, 0 failures; not ARM cases',
                 '3 grouped model/palette/retail contracts, 0 failures; no new ARM conformance cases',
                 '6 complete-image InitBtl source/timing comparisons; 21 extracted stores',
                 '30 complete ARM btlability actors/pools/RNG/member images; 2 grouped edge/retail contracts, 0 failures'):
        if text not in log('contract-tests'):
            raise ValueError('Missing focused proof: '+text)
    for text in ('enemy count1; no RNG; retained before InitBtlStatus',
                 '68 map-lifecycle cases, 0 failures', 'BOUNDARY frame=4274 event=257 block=11 offset=406'):
        if text not in log('lifecycle'):
            raise ValueError('Missing live opening proof: '+text)
    if '100% tests passed, 0 tests failed out of 50' not in log('build'):
        raise ValueError('Full Release CTest is not green')
    upstream = WORKSPACE/'Python'
    git = ['git', '-c', 'safe.directory='+upstream.as_posix(), '-C', str(upstream)]
    previous['historical_enemy_execution'] = previous.pop('enemy_execution')
    previous.update(version='0.1.65', existing_hash_checks=checks, battle_render_source_authority=render,
        native_inventory=inventory, new_vector_families_imported=[], newly_native_vector_families={},
        render_execution=dict(source_background_cases=48, separate_grouped_contracts=3,
            real_pending_encounter_assets=True, read_only_setup_inspection=True,
            whole_InitBtl_completed=False, whole_ARM_InitBtl=False,
            boundary='frame4274/Map300/game4 before InitBtlStatus',
            background_id=0, background_palette=0, converted_png_extent=[650,398],
            background_texture12_installed=False, live_actors_visible=False,
            inspection_draw_order=[5,0], textures=[19,14], inspection_player_anchor=[400,80],
            inspection_enemy_anchor=[156,140], live_player_anchor=[0,80],
            script1000_executed=False, appearance_executed=False, battle_rng_draws=0),
        opening_executable_sha256=hashlib.sha256((ROOT/'build/Release/ffseraph_narration.exe').read_bytes()).hexdigest(),
        sibling_head_observed=subprocess.check_output(git+['rev-parse', 'HEAD'], text=True).strip(),
        sibling_status_observed=subprocess.check_output(git+['status', '--porcelain'], text=True))
    for name in ('preview', 'field-preview'):
        if 'STOP: BattleScene::InitBtl retained before InitBtlStatus' not in log(name) or 'BATTLE_ART background=0 palette=0 actors=5,0, commands=3' not in log(name):
            raise ValueError('Missing native preview proof: '+name)
    previous['preview_sha256'] = {name: hashlib.sha256((ROOT/'build'/('battle-render-'+name+'.png')).read_bytes()).hexdigest()
        for name in ('preview', 'field-preview')}
    (ROOT/'reports/battle-render-fixtures.json').write_bytes((json.dumps(previous, indent=2)+'\n').encode())
    print(f'Verified {checks} frozen source/asset hashes; all three transport manifests unchanged.')
    print('Native inventory:', json.dumps(inventory))
    print('Render execution:', json.dumps(previous['render_execution']))
    print('Opening executable SHA-256:', previous['opening_executable_sha256'])
    print('Observed sibling HEAD:', previous['sibling_head_observed'], '(excluded from intake)')
    print('Sibling status:', repr(previous['sibling_status_observed']))


if __name__ == '__main__':
    main()
