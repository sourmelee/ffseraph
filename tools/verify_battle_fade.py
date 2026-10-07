"""Audit the actual ten-frame scene fade against frozen original authority."""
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
    previous = read(ROOT/'reports/battle-startup-fixtures.json')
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
    timing = read(ROOT/'reports/battle-timing-source-manifest.json')
    startup = read(ROOT/'reports/battle-startup-source-manifest.json')
    fade = read(ROOT/'reports/battle-fade-source-manifest.json')
    if len(fade['functions']) != 10 or fade['frozen_oracle_checkpoint'] != previous['field_commit']:
        raise ValueError('Fade authority differs from ten frozen source slices/existing gameplay checkpoint')
    if fade['files'] or fade['reused_model_authority'] != 'reports/battle-timing-source-manifest.json':
        raise ValueError('Fade milestone must reuse frozen authority without new model intake')
    if len(startup['functions']) != 17 or startup['frozen_oracle_checkpoint'] != previous['field_commit']:
        raise ValueError('Startup authority differs from seventeen frozen source slices/existing gameplay checkpoint')
    if len(startup['files']) != 1 or startup['files'][0] != appearance['files'][0]:
        raise ValueError('Startup must reuse the previously frozen committed start.py')
    authorities = (source, previous['render_source_authority'], previous['presentation_source_authority'],
                   previous['member_source_authority'], previous['actor_source_authority'],
                   previous['scene_source_authority'], previous['init_source_authority'],
                   previous['player_source_authority'], enemy, render, initiative, background, appearance, timing, startup, fade)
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
    for spec in (appearance, timing, startup):
        for row in spec['files']:
            verify((ROOT/spec['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])
    implementation_checks = checks
    if implementation_checks != previous['implementation_hash_checks']+len(fade['functions']):
        raise ValueError('Inherited startup hash audit omitted or added an unexpected input')
    review = read(ROOT/'reports/fforacle-review-0.16.2-manifest.json')
    for row in review['files']:
        verify((ROOT/review['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])


    if checks-implementation_checks != previous['upstream_review_hash_checks']:
        raise ValueError('Historical read-only upstream review input count changed')

    def log(name):
        return (ROOT/'build'/('battle-fade-'+name+'.log')).read_text(encoding='utf-8-sig')

    native = re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented', log('battle-inventory'))
    event = re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless', log('field-inventory'))
    if not native or not event:
        raise ValueError('Missing native inventory output')
    inventory = dict(battle=dict(zip(('passing', 'failed', 'pending'), map(int, native.groups()))),
        field=dict(zip(('passing', 'failed', 'pending', 'transports'), map(int, event.groups()))))
    if inventory != previous['native_inventory']:
        raise ValueError('Measured battle/field inventory changed during source-only fade milestone')
    if 'action: 0 pass, 0 fail, 150 not implemented' not in log('battle-inventory'):
        raise ValueError('Whole action inventory changed')
    focused = log('contract-tests')
    for text in ('5 grouped source/category/BGM/tail/manager/resume contracts, 0 failures; no new ARM vectors',
                 '38 complete ARM timing actor/BC/ownership/RNG/hook comparisons, 0 failures; whole actions remain pending',
                 '4 grouped row/initiative/expiry/resume contracts, 0 failures; no new ARM vectors',
                 '48 source-derived background geometry/color cases, 0 failures; not ARM cases',
                 '3 grouped raster/controller/live rendering contracts, 0 failures; no new ARM conformance cases',
                 'LIVE_BATTLE_RENDER frame4285/Map300 before BattleMain',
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
        if text not in focused:
            raise ValueError('Missing focused proof: '+text)
    fade_log = log('fade-tests')
    grouped = re.search(r'(\d+) grouped [^\r\n]*contracts, 0 failures; no new ARM vectors', fade_log)
    if not grouped or int(grouped.group(1)) < 1:
        raise ValueError('Missing measured grouped native fade tests/no ARM promotion proof')
    grouped_contracts = int(grouped.group(1))
    if grouped.group(0) not in focused:
        raise ValueError('Focused combined log omitted the dedicated fade test result')
    lifecycle = log('lifecycle')
    for text in ('BATTLE_BACKGROUND native texture12 btlbg0_0 650x398; field element0/0/0; script1000 hook0=-1 skipped, main body deferred',
                 'BATTLE_FADE frames=10 groups=10 current/requested=2/2 timer=0 scene_counter=11 enemy_group=48/1 wait=5/6 clocks=1,1 executions=1,1 RNG=0 retained before BattleMain',
                 '68 map-lifecycle cases, 0 failures', 'BOUNDARY frame=4285 event=257 block=11 offset=406'):
        if text not in lifecycle:
            raise ValueError('Missing live opening proof: '+text)
    ctest = re.search(r'100% tests passed, 0 tests failed out of (\d+)', log('build'))
    if not ctest or int(ctest.group(1)) != 56:
        raise ValueError('Full Release/all56 CTest is not green')
    for name in ('preview', 'field-preview'):
        text = log(name)
        if 'STOP: BattleScene retained before BattleMain' not in text or 'BATTLE_ART background=0 palette=0 actors=5,0, commands=3' not in text:
            raise ValueError('Missing native preview proof: '+name)
        stop = (ROOT/'build'/('battle-fade-'+name+'-stop.txt')).read_text(encoding='utf-8-sig')
        if 'FFSeraph 0.1.71' not in stop or 'frame=4285 map=300 generation=9 game_mode=4' not in stop:
            raise ValueError('Missing exact saved preview boundary: '+name)

    previous['historical_startup_execution'] = previous.pop('startup_execution')
    previous.update(version='0.1.71', starting_HEAD='69d64cc9db5fa1e3f45bb17eaee739f3030385db',
        existing_hash_checks=checks, fade_source_authority=fade,
        implementation_hash_checks=implementation_checks, upstream_review_hash_checks=checks-implementation_checks,
        hash_check_count_is_unique_inputs=False,
        hash_check_count_note='Counts verified manifest references including reused source slices, not unique assets or unique tests.',
        upstream_review=review, native_inventory=inventory, new_vector_families_imported=[],
        newly_native_vector_families={},
        fade_execution=dict(separate_grouped_contracts=grouped_contracts, new_ARM_records=0,
            real_pending_encounter=True, whole_InitBtl_completed=True, whole_ARM_InitBtl=False,
            starting_boundary='frame4275/Map300/game4 before next BattleScene caller/state1 fade-in',
            boundary='frame4285/Map300/game4 after caller adopted state2, before BattleMain',
            retained_field_source=dict(frame=4238,event=257,block=11,payload=406,opcode='0x50'),
            fade_frames=10, first_fade_frame=4275, last_fade_frame=4284,
            current_scene_state=2, requested_scene_state=2, fade_timer=0, scene_counter=11, phase=0,
            palette_sync_after_each_completed_fade_frame=True,
            draw_side_group_preparations=10, enemy_groups=[[48,1],[-1,0],[-1,0],[-1,0],[-1,0]],
            enemy_row=0, cached_actor_colors=[4294967295,4294967295],
            source_scene_state1_white_overlay=True,
            setup_preview_separate_from_source_scene_draw=True, full_BattleDraw_or_HUD_parity=False,
            desktop_windows_menu_rendering='Unported; startup inspection draws background/models/tint/white overlay only; gameplay group preparation retained.',
            BGM_id=31, BGM_restart=None, BGM_playback_known=False,
            allocation_tag=1, allocation_stack_count=0, caller_soft_reservation=[0,0],
            standalone_animation_allocations=0, object_Exec_order=[31,30],
            embedded_animation_phases=[1,1], object_execution_counts=[1,1],
            enemy_template_animation_phase=0, active_object_owners=True,
            actor_auto_release=[False,False], embedded_models_drawable=True,
            Sol_home=[400,80,0], enemy_home=[156,140,0], Sol_flip=1, enemy_flip=0,
            Sol_gauge=0, Sol_threshold=1440, enemy_gauge=1568, enemy_threshold=1568,
            wait_time=5, wait_flags=6, battle_rng_draws=0,
            object_movement_started=False, manager_Exec_during_fade=False,
            fade_in_executed=True, BattleMain_executed=False, script1000_executed=False,
            combat_executed=False, field_return=False),
        ctest_targets=int(ctest.group(1)),
        opening_executable_sha256=hashlib.sha256((ROOT/'build/Release/ffseraph_narration.exe').read_bytes()).hexdigest())
    upstream = WORKSPACE/'Python'
    git = ['git', '-c', 'safe.directory='+upstream.as_posix(), '-C', str(upstream)]
    previous['sibling_head_observed'] = subprocess.check_output(git+['rev-parse', 'HEAD'], text=True).strip()
    previous['sibling_status_observed'] = subprocess.check_output(git+['status', '--porcelain'], text=True)
    smith = WORKSPACE/'Engine'
    git = ['git', '-c', 'safe.directory='+smith.as_posix(), '-C', str(smith)]
    previous['ffsmith_head_observed'] = subprocess.check_output(git+['rev-parse', 'HEAD'], text=True).strip()
    previous['ffsmith_status_observed'] = subprocess.check_output(git+['status', '--porcelain'], text=True)
    previous['preview_sha256'] = {name: hashlib.sha256((ROOT/'build'/('battle-fade-'+name+'.png')).read_bytes()).hexdigest()
        for name in ('preview', 'field-preview')}
    (ROOT/'reports/battle-fade-fixtures.json').write_bytes((json.dumps(previous, indent=2)+'\n').encode('utf-8'))
    print(f'Verified {checks} frozen hash references ({implementation_checks} implementation, {checks-implementation_checks} review only); all three transport manifests unchanged; counts are not unique inputs or tests.')
    print('Native inventory:', json.dumps(inventory))
    print('Fade execution:', json.dumps(previous['fade_execution']))
    print('Release CTest targets:', previous['ctest_targets'])
    print('Opening executable SHA-256:', previous['opening_executable_sha256'])
    print('Observed sibling HEAD:', previous['sibling_head_observed'], '(excluded from intake)')
    print('Sibling status:', repr(previous['sibling_status_observed']))
    print('Observed FFSmith HEAD:', previous['ffsmith_head_observed'], '(preserved read-only)')
    print('FFSmith status:', repr(previous['ffsmith_status_observed']))


if __name__ == '__main__':
    main()
