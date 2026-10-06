"""Audit native appearance on the actual opening against frozen authority."""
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
    previous = read(ROOT/'reports/battle-background-fixtures.json')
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
    spec = read(ROOT/'reports/battle-initiative-0.13.0-manifest.json')
    for row in spec['files']:
        verify((ROOT/spec['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])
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
    initiative = read(ROOT/'reports/battle-initiative-source-manifest.json')
    background = read(ROOT/'reports/battle-background-source-manifest.json')
    appearance = read(ROOT/'reports/battle-appearance-source-manifest.json')
    authorities = (source, previous['render_source_authority'], previous['presentation_source_authority'],
                   previous['member_source_authority'], previous['actor_source_authority'],
                   previous['scene_source_authority'], previous['init_source_authority'],
                   previous['player_source_authority'], enemy, render, initiative, background, appearance)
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
    for row in appearance['files']:
        verify((ROOT/appearance['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])
    implementation_checks = checks
    review = read(ROOT/'reports/fforacle-review-0.16.2-manifest.json')
    for row in review['files']:
        verify((ROOT/review['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])

    def log(name):
        return (ROOT/'build'/('battle-appearance-'+name+'.log')).read_text(encoding='utf-8-sig')

    native = re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented', log('battle-inventory'))
    event = re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless', log('field-inventory'))
    if not native or not event:
        raise ValueError('Missing native inventory output')
    inventory = dict(battle=dict(zip(('passing', 'failed', 'pending'), map(int, native.groups()))),
        field=dict(zip(('passing', 'failed', 'pending', 'transports'), map(int, event.groups()))))
    if inventory != previous['native_inventory']:
        raise ValueError('Measured gameplay inventory changed during background milestone')
    if 'action: 0 pass, 0 fail, 150 not implemented' not in log('battle-inventory'):
        raise ValueError('Whole action inventory changed')
    for text in ('48 source-derived background geometry/color cases, 0 failures; not ARM cases',
                 '3 grouped raster/controller/live rendering contracts, 0 failures; no new ARM conformance cases',
                 'LIVE_BATTLE_RENDER frame4274/Map300 before CheckEnemyPosition',
                 '3 grouped source/resource/hook/retail background contracts, 0 failures; no new ARM vectors',
                 '5 grouped source/stack/placement/wait/resume appearance contracts, 0 failures; no new ARM vectors',
                 'RETAIL_BACKGROUND texture12 btlbg0_0 650x398; script1000 record108010 hook0=-1; main108018 deferred',
                 '9 isolated ARM InitBtlStatus scalar/RNG/complete actor/member comparisons, 0 failures; whole actions remain pending',
                 '2 grouped initiative branch/arithmetic/ownership contracts, 0 failures; not new ARM vectors',
                 '288 source-derived enemy model/centre/flag cases, 0 failures; not ARM cases',
                 '2 grouped retail/guard enemy contracts, 0 failures; no new ARM conformance cases',
                 '256 source-derived appearance branches, 0 failures; not ARM cases',
                 '3 grouped model/palette/retail contracts, 0 failures; no new ARM conformance cases',
                 '6 complete-image InitBtl source/timing comparisons; 21 extracted stores',
                 '30 complete ARM btlability actors/pools/RNG/member images; 2 grouped edge/retail contracts, 0 failures'):
        if text not in log('contract-tests'):
            raise ValueError('Missing focused proof: '+text)
    for text in ('BATTLE_BACKGROUND native texture12 btlbg0_0 650x398; field element0/0/0; script1000 hook0=-1 skipped, main body deferred',
                 'BATTLE_APPEARANCE Sol current/home400,80 flip1/pose0; enemy48 current/home156,140 flip0; both stacks=-1; hidden scene objects; wait5/flags6; no movement/Exec/RNG; retained before CheckEnemyPosition',
                 '68 map-lifecycle cases, 0 failures', 'BOUNDARY frame=4274 event=257 block=11 offset=406'):
        if text not in log('lifecycle'):
            raise ValueError('Missing live opening proof: '+text)
    if '100% tests passed, 0 tests failed out of 53' not in log('build'):
        raise ValueError('Full Release CTest is not green')
    upstream = WORKSPACE/'Python'
    git = ['git', '-c', 'safe.directory='+upstream.as_posix(), '-C', str(upstream)]
    previous['historical_background_execution'] = previous.pop('background_execution')
    previous.update(version='0.1.68', existing_hash_checks=checks, background_source_authority=background, appearance_source_authority=appearance,
        implementation_hash_checks=implementation_checks, upstream_review_hash_checks=checks-implementation_checks,
        upstream_review=review,
        native_inventory=inventory, new_vector_families_imported=[], newly_native_vector_families={},
        appearance_execution=dict(separate_grouped_contracts=5,
            real_pending_encounter=True,
            whole_InitBtl_completed=False, whole_ARM_InitBtl=False,
            boundary='frame4274/Map300/game4 before CheckEnemyPosition',
            starting_boundary='frame4274/Map300/game4 before AppearBtlCharacter',
            party_average=3, enemy_average=2, start_flags=26, escape_frames=59, enemy_turns=1,
            time_unit=90, phase=0, escape_count=0,
            background_texture12_installed=True, background_id=0, background_palette=0,
            background_pixels=[650,398], native_background_used_by_renderer=True,
            field_element=[0,0,0], formation_script=1000, formation_record=108010,
            formation_init_hook=-1, formation_main=108018, init_script_frames_started=0,
            live_actors_visible=False,
            script1000_executed=False, appearance_executed=True, battle_rng_draws=0,
            Sol_home=[400,80,0], Sol_current=[400,80,0], Sol_flip=1, Sol_wait_pose=0, Sol_row=0,
            enemy_home=[156,140,0], enemy_current=[156,140,0], enemy_flip=0,
            present_stack_depths=[-1,-1], wait_time=5, wait_flags=6,
            object_movement_started=False, animation_Exec=False, CheckEnemyPosition=False, SetStartATB=False),
        opening_executable_sha256=hashlib.sha256((ROOT/'build/Release/ffseraph_narration.exe').read_bytes()).hexdigest(),
        sibling_head_observed=subprocess.check_output(git+['rev-parse', 'HEAD'], text=True).strip(),
        sibling_status_observed=subprocess.check_output(git+['status', '--porcelain'], text=True))
    for name in ('preview', 'field-preview'):
        if 'STOP: BattleScene::InitBtl retained before CheckEnemyPosition' not in log(name) or 'BATTLE_ART background=0 palette=0 actors=5,0, commands=3' not in log(name):
            raise ValueError('Missing native preview proof: '+name)
    previous['preview_sha256'] = {name: hashlib.sha256((ROOT/'build'/('battle-appearance-'+name+'.png')).read_bytes()).hexdigest()
        for name in ('preview', 'field-preview')}
    (ROOT/'reports/battle-appearance-fixtures.json').write_bytes((json.dumps(previous, indent=2)+'\n').encode())
    print(f'Verified {checks} frozen hashes ({implementation_checks} implementation, {checks-implementation_checks} review only); all three transport manifests unchanged.')
    print('Native inventory:', json.dumps(inventory))
    print('Appearance execution:', json.dumps(previous['appearance_execution']))
    print('Opening executable SHA-256:', previous['opening_executable_sha256'])
    print('Observed sibling HEAD:', previous['sibling_head_observed'], '(excluded from intake)')
    print('Sibling status:', repr(previous['sibling_status_observed']))


if __name__ == '__main__':
    main()
