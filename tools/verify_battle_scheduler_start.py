"""Audit the live initiative message and waiting poses against frozen original authority."""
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
    previous = read(ROOT/'reports/battle-main-fixtures.json')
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
    main_authority = read(ROOT/'reports/battle-main-source-manifest.json')
    if len(main_authority['functions']) != 28 or main_authority['frozen_oracle_checkpoint'] != previous['field_commit']:
        raise ValueError('Main authority differs from frozen28 original function slices')
    if len(fade['functions']) != 10 or fade['frozen_oracle_checkpoint'] != previous['field_commit']:
        raise ValueError('Fade authority differs from ten frozen source slices/existing gameplay checkpoint')
    if fade['files'] or fade['reused_model_authority'] != 'reports/battle-timing-source-manifest.json':
        raise ValueError('Fade milestone must reuse frozen authority without new model intake')
    if len(startup['functions']) != 17 or startup['frozen_oracle_checkpoint'] != previous['field_commit']:
        raise ValueError('Startup authority differs from seventeen frozen source slices/existing gameplay checkpoint')
    if len(startup['files']) != 1 or startup['files'][0] != appearance['files'][0]:
        raise ValueError('Startup must reuse the previously frozen committed start.py')
    scheduler_authority = read(ROOT/'reports/battle-scheduler-start-source-manifest.json')
    if len(scheduler_authority['functions']) != 16 or scheduler_authority['files'] or scheduler_authority['frozen_oracle_checkpoint'] != previous['field_commit']:
        raise ValueError('Scheduler startup must reuse frozen inputs and pin16 source functions')
    authorities = (source, previous['render_source_authority'], previous['presentation_source_authority'],
                   previous['member_source_authority'], previous['actor_source_authority'],
                   previous['scene_source_authority'], previous['init_source_authority'],
                   previous['player_source_authority'], enemy, render, initiative, background, appearance, timing, startup, fade, main_authority, scheduler_authority)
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
    for spec in (appearance, timing, startup, main_authority):
        for row in spec['files']:
            verify((ROOT/spec['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])
    implementation_checks = checks
    if implementation_checks != previous['implementation_hash_checks']+len(scheduler_authority['functions']):
        raise ValueError('Inherited startup hash audit omitted or added an unexpected input')
    review = read(ROOT/'reports/fforacle-review-0.16.2-manifest.json')
    for row in review['files']:
        verify((ROOT/review['source_snapshot']/row['source']).read_bytes(), row['sha256'], row['source'])


    if checks-implementation_checks != previous['upstream_review_hash_checks']:
        raise ValueError('Historical read-only upstream review input count changed')

    def log(name):
        return (ROOT/'build'/('battle-scheduler-start-'+name+'.log')).read_text(encoding='utf-8-sig')

    native = re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented', log('battle-inventory'))
    event = re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless', log('field-inventory'))
    if not native or not event:
        raise ValueError('Missing native inventory output')
    inventory = dict(battle=dict(zip(('passing', 'failed', 'pending'), map(int, native.groups()))),
        field=dict(zip(('passing', 'failed', 'pending', 'transports'), map(int, event.groups()))))
    expected_inventory = {'battle': {'passing': 2491, 'failed': 0, 'pending': 1546}, 'field': previous['native_inventory']['field']}
    if inventory != expected_inventory:
        raise ValueError('Measured native8 action-wait queries or preserved field inventory differ')
    if 'action: 0 pass, 0 fail, 150 not implemented' not in log('battle-inventory'):
        raise ValueError('Whole action inventory changed')
    focused = log('contract-tests')
    for text in ('5 grouped source/category/BGM/tail/manager/resume contracts, 0 failures; no new ARM vectors',
                 '38 complete ARM timing actor/BC/ownership/RNG/hook comparisons, 0 failures; whole actions remain pending',
                 '4 grouped row/initiative/expiry/resume contracts, 0 failures; no new ARM vectors',
                 '48 source-derived background geometry/color cases, 0 failures; not ARM cases',
                 '3 grouped raster/controller/live rendering contracts, 0 failures; no new ARM conformance cases',
                 'LIVE_BATTLE_RENDER frame4351/Map300 before BattleScaduleMain',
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
                 'BATTLE_MAIN frames=66 gates=67 groups=66 BCframe=66 scene_counter=77 wait=0/0 phase=2 clocks=1,1 executions=67,67 object_order=31,30 RNG=0 retained4351 before BattleScaduleMain',
                 '68 map-lifecycle cases, 0 failures', 'BOUNDARY frame=4351 event=257 block=11 offset=406'):
        if text not in lifecycle:
            raise ValueError('Missing live opening proof: '+text)
    ctest = re.search(r'100% tests passed, 0 tests failed out of (\d+)', log('build'))
    if not ctest or int(ctest.group(1)) != 61:
        raise ValueError('Full Release/all61 CTest is not green')
    for name in ('preview', 'field-preview'):
        text = log(name)
        if 'STOP: BattleScene retained before BattleScaduleMain' not in text or 'BATTLE_ART background=0 palette=0 actors=5,0, commands=3' not in text:
            raise ValueError('Missing native preview proof: '+name)
        stop = (ROOT/'build'/('battle-scheduler-start-'+name+'-stop.txt')).read_text(encoding='utf-8-sig')
        if 'FFSeraph 0.1.73' not in stop or 'frame=4351 map=300 generation=9 game_mode=4' not in stop:
            raise ValueError('Missing exact saved preview boundary: '+name)

    main_log, tail_log, screen_log = log('main-tests'), log('tail-tests'), log('screen-tests')
    contracts = {}
    for name, evidence in (('controls_wait', main_log), ('tail', tail_log), ('screen', screen_log), ('message', log('message-tests')), ('scheduler', log('scheduler-tests'))):
        grouped = re.search(r'(\d+) grouped [^\r\n]*contracts, 0 failures; no new ARM vectors', evidence)
        if not grouped or grouped.group(0) not in focused:
            raise ValueError('Missing distinct native source contract groups: '+name)
        contracts[name] = int(grouped.group(1))
    if '40 complete ARM screen BattleClass/actor/ownership/RNG/hook comparisons, 0 failures' not in screen_log:
        raise ValueError('Missing complete unchanged40 ARM screen records')
    for kind, count in (('shake', 12), ('scrfx', 16), ('bgexec', 12)):
        if f'{kind}: {count} pass, 0 fail, 0 not implemented' not in log('battle-inventory'):
            raise ValueError('Native family inventory differs: '+kind)
    for proof in ('4 grouped source/top-message/text/timer/wait contracts, 0 failures; no new ARM vectors',
                  '5 grouped source/action-sequence/start-message/wait-pose/resume contracts, 0 failures; no new ARM vectors',
                  '7 grouped neutral controls/list/wait/order/owner/escape/menu contracts, 0 failures; no new ARM vectors'):
        if proof not in focused: raise ValueError('Missing native source proof: '+proof)
    if 'actwait: 8 pass, 0 fail, 0 not implemented' not in log('battle-inventory') or 'scadule: 0 pass, 0 fail, 16 not implemented' not in log('battle-inventory'):
        raise ValueError('Query vs whole-driver inventory distinction changed')
    previous['historical_main_execution'] = previous.pop('main_execution')
    previous.update(version='0.1.73', starting_HEAD='bb0229fa168569f2cc54393cef6c49a7c9db45bc',
        existing_hash_checks=checks, scheduler_start_source_authority=scheduler_authority,
        implementation_hash_checks=implementation_checks, upstream_review_hash_checks=checks-implementation_checks,
        hash_check_count_is_unique_inputs=False,
        hash_check_count_note='Counts verified manifest references including reused source slices, not unique assets or unique tests.',
        upstream_review=review, native_inventory=inventory, new_vector_families_imported=[],
        newly_native_vector_families={'actwait': 8},
        scheduler_start_execution=dict(separate_grouped_contracts=contracts, new_ARM_records=0, existing_ARM_query_records=8,
            real_pending_encounter=True, whole_ARM_scheduler=False,
            starting_boundary='frame4290/Map300/game4 phase0 immediately before BattleScadule/source63022',
            boundary='frame4351/Map300/game4 phase2 immediately before BattleScaduleMain/source64235',
            retained_field_source=dict(frame=4238,event=257,block=11,payload=406,opcode='0x50'),
            completed_main_frames=list(range(4285,4351)), main_gate_calls=67,
            current_scene_state=2, requested_scene_state=2, fade_timer=0, scene_counter=77, phase=2,
            main_frame_counter=66, completed_scheduler_passes=2, retained_scheduler_stage=4,
            draw_side_main_group_preparations=66,
            top_message=dict(id=0x10a,text='Sneak attack!',start_frame=4290,installed_timer=60,
                first_updated_timer=59,closed_frame=4349,wait_released_frame=4350,active=False,timer=0,marker=-1),
            wait_pose_slots=[0,5], wait_pose_frame=4350,
            palette_Exec_inactive_branch=True, palette_sync_after_each_completed_main_frame=True,
            controls='Original neutral widgets and inactive phase2 ESCAPE query; active input/escape remains unsupported',
            complete_tail_order_verified=True, retained_tail_continuation=True,
            object_Exec_order=[31,30]*66, embedded_animation_phases=[1,1], object_execution_counts=[67,67],
            enemy_template_animation_phase=0, status_offsets=[0,0], status_display_flags=[0,0],
            actor_status_visible_bytes=[1,1], active_object_owners=True, actor_auto_release=[False,False],
            embedded_models_drawable=True, Sol_home=[400,80,0], enemy_home=[156,140,0], Sol_flip=0, enemy_flip=0,
            Sol_gauge=0, Sol_threshold=1440, enemy_gauge=1568, enemy_threshold=1568,
            wait_time=0, wait_flags=0, battle_rng_draws=0, object_movement_started=False,
            BattleMain_executed=True, script1000_executed=False, enemy_init_hook_executed=False,
            startup_message_executed=True, combat_executed=False, field_return=False,
            BGM_id=31, BGM_restart=None, BGM_playback_known=False, full_BattleDraw_or_HUD_parity=False),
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
    previous['preview_sha256'] = {name: hashlib.sha256((ROOT/'build'/('battle-scheduler-start-'+name+'.png')).read_bytes()).hexdigest()
        for name in ('preview', 'field-preview')}
    (ROOT/'reports/battle-scheduler-start-fixtures.json').write_bytes((json.dumps(previous, indent=2)+'\n').encode('utf-8'))
    print(f'Verified {checks} frozen hash references ({implementation_checks} implementation, {checks-implementation_checks} review only); all three transport manifests unchanged; counts are not unique inputs or tests.')
    print('Native inventory:', json.dumps(inventory))
    print('Main execution:', json.dumps(previous['scheduler_start_execution']))
    print('Release CTest targets:', previous['ctest_targets'])
    print('Opening executable SHA-256:', previous['opening_executable_sha256'])
    print('Observed sibling HEAD:', previous['sibling_head_observed'], '(excluded from intake)')
    print('Sibling status:', repr(previous['sibling_status_observed']))
    print('Observed FFSmith HEAD:', previous['ffsmith_head_observed'], '(preserved read-only)')
    print('FFSmith status:', repr(previous['ffsmith_status_observed']))


if __name__ == '__main__':
    main()
