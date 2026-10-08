"""Audit the actual target and attack request against the frozen authority."""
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

    authority = read(ROOT/'reports/battle-script-runtime-source-manifest.json')
    if len(authority['functions']) != 9 or authority['files'] or authority['frozen_oracle_checkpoint'] != previous['field_commit']:
        raise ValueError('Script runtime must reuse frozen inputs and pin nine original function slices')
    if authority['sha256'] != source['sha256'] or authority['source'] != source['source']:
        raise ValueError('Script source differs from existing pinned authority')
    for row in authority['functions']:
        verify(b''.join(lines[row['first_line']-1:row['last_line']]), row['sha256'], row['name'])
    retail = authority['retail_input']
    data = (WORKSPACE/retail['source']).read_bytes()
    verify(data, retail['sha256'], retail['source'])
    for row in retail['records']:
        verify(data[row['first_offset']:row['end_offset']], row['sha256'], 'BSC record '+str(row['script_id']))
    row = retail['reached_init']
    verify(data[row['pc']:row['end_offset']], row['sha256'], 'Real enemy48 hook0')
    binary = authority['reused_binary_authority']
    verify((ROOT/binary['source']).read_bytes(),binary['sha256'],binary['source'])
    verify((WORKSPACE/binary['binary']).read_bytes(),binary['binary_sha256'],binary['binary'])
    prior = read(ROOT/'reports/battle-scheduler-start-fixtures.json')
    added = len(authority['functions'])+len(retail['records'])+4
    if checks != prior['existing_hash_checks']+added:
        raise ValueError('Frozen hash-reference lineage differs')
    implementation_checks += added

    prior = read(ROOT/'reports/battle-script-runtime-fixtures.json')
    if checks != prior['existing_hash_checks']:
        raise ValueError('Inherited script-runtime hash audit differs')
    authority = read(ROOT/'reports/battle-turn-source-manifest.json')
    if authority['frozen_oracle_checkpoint'] != prior['field_commit'] or authority['files'] or len(authority['functions'])!=12:
        raise ValueError('Turn milestone changed frozen checkpoint or imported new models')
    if authority['source'] != source['source'] or authority['sha256'] != source['sha256']:
        raise ValueError('Turn source changed')
    for row in authority['functions']:
        verify(b''.join(lines[row['first_line']-1:row['last_line']]),row['sha256'],row['name'])
    if authority['reused_main_function'] != next(row for row in prior['script_runtime_source_authority']['functions']
            if row['name']=='BattleClass::BattleScaduleMain()'):
        raise ValueError('Reused Main source metadata changed')
    timing=read(ROOT/'reports/battle-timing-source-manifest.json')
    for row in authority['reused_models']:
        expected=next(item for item in timing['files'] if item['source']==row['source'])
        if row != dict(authority='reports/battle-timing-source-manifest.json',snapshot=timing['source_snapshot'],**expected):
            raise ValueError('Reused timing model metadata differs from inherited verified snapshot')
    row=authority['retail_turn']
    if row['sha256'] != retail['sha256'] or row['source'] != retail['source']:
        raise ValueError('Enemy main did not use the existing original BSC input')
    verify(data[row['pc']:row['end_offset']],row['slice_sha256'],'Actual enemy48 main')
    implementation_checks += len(authority['functions'])+1
    prior=read(ROOT/'reports/battle-turn-fixtures.json')
    if checks!=prior['existing_hash_checks'] or implementation_checks!=prior['implementation_hash_checks']:
        raise ValueError('Inherited0.1.75 audit differs')
    authority=read(ROOT/'reports/battle-request-source-manifest.json')
    if authority['frozen_oracle_checkpoint']!=prior['field_commit'] or len(authority['functions'])!=10 or len(authority['files'])!=1:
        raise ValueError('Request authority/intake changed')
    if authority['source']!=source['source'] or authority['sha256']!=source['sha256'] or authority['retail_turn']!=prior['turn_source_authority']['retail_turn']:
        raise ValueError('Original target/request source changed')
    for row in authority['functions']:
        verify(b''.join(lines[row['first_line']-1:row['last_line']]),row['sha256'],row['name'])
    for row in authority['files']:
        verify((ROOT/authority['source_snapshot']/row['source']).read_bytes(),row['sha256'],row['source'])
    for row in authority['reused_models']:
        original=read(ROOT/row['authority'])
        expected=next(x for x in original['files'] if x['source']==row['source'])
        if row!=dict(authority=row['authority'],snapshot=original['source_snapshot'],**expected):
            raise ValueError('Reused model metadata differs')
        verify((ROOT/row['snapshot']/row['source']).read_bytes(),row['sha256'],row['source'])
    implementation_checks+=len(authority['functions'])+len(authority['files'])+len(authority['reused_models'])
    def log(name):return (ROOT/'build'/('battle-request-'+name+'.log')).read_text(encoding='utf-8-sig')
    native=re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented',log('battle-inventory'))
    event=re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless',log('field-inventory'))
    if not native or not event:raise ValueError('Missing actual inventories')
    inventory=dict(battle=dict(zip(('passing','failed','pending'),map(int,native.groups()))),field=dict(zip(('passing','failed','pending','transports'),map(int,event.groups()))))
    if inventory!=prior['native_inventory']:raise ValueError('Scoped request leaf promoted whole family')
    for family,count in (('scadule',16),('endaction',8),('sched',24),('schedauto',16),('action',150),('tgtbuf',16),('tgtlist',12)):
        if f'{family}: 0 pass, 0 fail, {count} not implemented' not in log('battle-inventory'):raise ValueError('Unverified family promoted:'+family)
    ctest=re.search(r'100% tests passed, 0 tests failed out of (\d+)',log('build'))
    if not ctest or int(ctest.group(1))!=66:raise ValueError('Release/all66 CTest not green')
    if 'Battle target/action request:6 grouped source-derived contracts passed; separate from ARM vector totals' not in log('request-tests'):
        raise ValueError('Missing focused native source checks')
    lifecycle=log('lifecycle')
    for proof in ('BOUNDARY frame=4357 event=257 block=11 offset=406','68 map-lifecycle cases, 0 failures',
        'BATTLE_MAIN frames=72 gates=73 groups=72 BCframe=72 scene_counter=83 wait=0/0 phase=2 clocks=7,7 executions=73,73',
        'BATTLE_REQUEST TARGET02 ->Sol0 handle1 lists1/1; commands50/Attack1/play1; pending1/slot5/action18/sequence2/depth0; acting1/visible0; savedPC6827; RNG1; next ChrActionExec'):
        if proof not in lifecycle:raise ValueError('Missing actual request proof:'+proof)
    monitor=[108018,108026,108031,108052,108060,108065,108086,108094,108099,108120]
    expected_pcs=[6854,6859,6864,6869,6874]+monitor*3+[6795,6821,6823]
    for name in ('preview','field-preview'):
        if 'BattleScene retained before ChrActionExec active action dispatch: formation 150 from Map 300' not in log(name):raise ValueError('Missing next actual callee')
        stop=(ROOT/'build'/('battle-request-'+name+'-stop.txt')).read_text(encoding='utf-8-sig')
        for proof in ('FFSeraph 0.1.76','frame=4357 map=300 generation=9 game_mode=4',
            'passes=8 stage=6 next_actor=0 before_BattleScaduleMain=0',
            'instructions=38 completed_frames=4 top=0 sequence=2 cursor=6827 saved_pc=6827 saved_opcode=100 no_death=1,1 main_stage=0',
            'target_count=1 target_handle=1 attack_count=1 target_mode=2 target_slot=0 chosen_handle=1 command=1 commands=50 play_action=1 pending=1/5 action=18 action_sequence=2 action_depth=0 acting=1 RNG=1'):
            if proof not in stop:raise ValueError('Missing measured actual state:'+proof)
        pcs=list(map(int,re.findall(r'^BSC pc=(\d+)',stop,re.M)))
        if pcs!=expected_pcs or len(re.findall(r'completed=1$',stop,re.M))!=38 or 'completed=0' in stop:
            raise ValueError('Actual IF/TARGET/ACTION trace differs')
    prior['historical_turn_execution']=prior.pop('turn_execution')
    prior.update(version='0.1.76',starting_HEAD=authority['starting_head'],existing_hash_checks=checks,implementation_hash_checks=implementation_checks,
        upstream_review_hash_checks=checks-implementation_checks,request_source_authority=authority,native_inventory=inventory,new_vector_families_imported=[],newly_native_vector_families={},
        frozen_model_files_imported=authority['files'],ctest_targets=int(ctest.group(1)),
        request_execution=dict(starting_boundary='frame4356/Map300/game4 phase2 owner5/selected5/PC6821 TARGET02',
            boundary='frame4357/Map300/game4 phase2 before ChrActionExec active action dispatch',script_pcs=expected_pcs,
            script_instructions=38,completed_script_frames=4,script_top=0,sequence=2,saved_pc=6827,cursor=6827,saved_opcode=100,owner=5,selected=5,
            target_mode=2,target_slot=0,target_handle=1,target_counts=[1,1],commands=50,command=1,play_action=1,pending_count=1,pending_actor=5,
            action=18,action_sequence=2,action_depth=0,acting=1,enemy_status_visible=0,completed_main_frames=72,main_gate_calls=73,
            group_preparations=72,scene_counter=83,scheduler_passes=8,scheduler_stage=6,embedded_animation_phases=[7,7],object_executions=[73,73],
            gauges=[[32,1440],[1584,1568]],charge=[16,11],actor_turns=[0,1],scheduler_ticks=3,enemy_debt=0,
            persistent_members=21,field_events=33,battle_rng_draws=1,wait_time=0,wait_flags=0,native_source_contract_groups=6,new_ARM_vectors=0,
            full_action_ARM_verified=False,combat_executed=False,field_return=False,BGM_id=31,BGM_playback_known=False),
        opening_executable_sha256=hashlib.sha256((ROOT/'build/Release/ffseraph_narration.exe').read_bytes()).hexdigest())
    for prefix,directory in (('sibling','Python'),('ffsmith','Engine')):
        upstream=WORKSPACE/directory;git=['git','-c','safe.directory='+upstream.as_posix(),'-C',str(upstream)]
        prior[prefix+'_head_observed']=subprocess.check_output(git+['rev-parse','HEAD'],text=True).strip()
        prior[prefix+'_status_observed']=subprocess.check_output(git+['status','--porcelain'],text=True)
    prior['preview_sha256']={name:hashlib.sha256((ROOT/'build'/('battle-request-'+name+'.png')).read_bytes()).hexdigest() for name in ('mid-preview','preview','field-preview')}
    (ROOT/'reports/battle-request-fixtures.json').write_text(json.dumps(prior,indent=2)+'\n',encoding='utf-8')
    print(f'Verified{checks} frozen hash references ({implementation_checks} implementation/5 historical review); not unique inputs or tests.')
    print('Native inventory:',json.dumps(inventory));print('Actual request:',json.dumps(prior['request_execution']))
    print('Release CTest targets:',prior['ctest_targets']);print('Opening executable SHA-256:',prior['opening_executable_sha256'])
    print('Observed siblings excluded from intake:',prior['sibling_head_observed'],repr(prior['sibling_status_observed']),prior['ffsmith_head_observed'],repr(prior['ffsmith_status_observed']))
if __name__=='__main__':main()
