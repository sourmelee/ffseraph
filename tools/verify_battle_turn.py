"""Audit the actual first enemy turn against the unchanged frozen authority."""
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
    def log(name):
        return (ROOT/'build'/('battle-turn-'+name+'.log')).read_text(encoding='utf-8-sig')
    native=re.search(r'FFOracle native conformance: (\d+) passed, (\d+) failed, (\d+) not implemented',log('battle-inventory'))
    event=re.search(r'FFOracle event inventory: (\d+) passed, (\d+) failed, (\d+) pending; (\d+) lossless',log('field-inventory'))
    if not native or not event:
        raise ValueError('Actual inventories missing')
    inventory=dict(battle=dict(zip(('passing','failed','pending'),map(int,native.groups()))),
        field=dict(zip(('passing','failed','pending','transports'),map(int,event.groups()))))
    if inventory != prior['native_inventory']:
        raise ValueError('First-turn leaf incorrectly promoted a whole ARM family')
    for family,count in (('scadule',16),('endaction',8),('sched',24),('schedauto',16),('action',150)):
        if f'{family}: 0 pass, 0 fail, {count} not implemented' not in log('battle-inventory'):
            raise ValueError('Unverified whole family promoted: '+family)
    ctest=re.search(r'100% tests passed, 0 tests failed out of (\d+)',log('build'))
    if not ctest or int(ctest.group(1))!=65:
        raise ValueError('Release/all65 CTest not green')
    groups={}
    for name in ('field-param-tests','turn-tests'):
        proof=re.search(r'(\d+) grouped [^\r\n]*contracts, 0 failures; no new ARM vectors',log(name))
        if not proof:
            raise ValueError('Missing separate source-derived native contracts: '+name)
        groups[name]=int(proof.group(1))
    lifecycle=log('lifecycle')
    for proof in ('BOUNDARY frame=4356 event=257 block=11 offset=406',
        '68 map-lifecycle cases, 0 failures',
        'BATTLE_MAIN frames=71 gates=72 groups=71 BCframe=71 scene_counter=82 wait=0/0 phase=2 clocks=6,6 executions=72,72',
        'BATTLE_TURN charge4353; queued4354; enemy48/actor5 mode4 PC6795 started4355; tick4356 TARGET6821 retained'):
        if proof not in lifecycle:
            raise ValueError('Missing actual opening/turn proof: '+proof)
    monitor=[108018,108026,108031,108052,108060,108065,108086,108094,108099,108120]
    expected_pcs=[6854,6859,6864,6869,6874]+monitor*3+[6795,6821]
    for name in ('preview','field-preview'):
        if 'retained pc=6821 opcode=10 owner=5 selected=5' not in log(name):
            raise ValueError('Missing real enemy-turn stop: '+name)
        stop=(ROOT/'build'/('battle-turn-'+name+'-stop.txt')).read_text(encoding='utf-8-sig')
        for proof in ('FFSeraph 0.1.75','frame=4356 map=300 generation=9 game_mode=4',
            'instructions=36 completed_frames=4 top=0 sequence=1 cursor=6821 saved_pc=6795 saved_opcode=10 no_death=1,1 main_stage=0',
            'scheduler_ticks=3 command_queue=1/1 enemy_debt=0 turns=0,1 charge=16/11 result=35651584 regen=344,344'):
            if proof not in stop:
                raise ValueError('Missing exact actual turn state: '+proof)
        pcs=list(map(int,re.findall(r'^BSC pc=(\d+)',stop,re.M)))
        if pcs!=expected_pcs or len(re.findall(r'completed=1$',stop,re.M))!=36 or len(re.findall(r'completed=0$',stop,re.M))!=1:
            raise ValueError('Actual native script trace differs')
    prior['historical_script_runtime_execution']=prior.pop('script_runtime_execution')
    prior.update(version='0.1.75',starting_HEAD=authority['starting_head'],
        existing_hash_checks=checks,implementation_hash_checks=implementation_checks,
        upstream_review_hash_checks=checks-implementation_checks,turn_source_authority=authority,
        native_inventory=inventory,new_vector_families_imported=[],newly_native_vector_families={},
        turn_execution=dict(starting_boundary='frame4353/Map300/game4 phase2 before CalcBattleFieldParam',
            boundary='frame4356/Map300/game4 phase2 enemy48 main PC6821 opcode0a TARGET02',
            charge_frame=4353,queue_frame=4354,turn_start_frame=4355,script_exec_frame=4356,
            script_pcs=expected_pcs,completed_script_frames=4,script_instructions=36,
            actor_no_death={'0':1,'5':1},main_continuation_stage=0,
            completed_scheduler_passes=7,retained_scheduler_stage=7,completed_main_frames=71,
            main_gate_calls=72,draw_side_main_group_preparations=71,scene_counter=82,
            scheduler_ticks=3,command_queue=[1,1],enemy_debt=0,actor_turns=[0,1],
            script_top=0,sequence=1,saved_pc=6795,owner=5,selected=5,opcode=10,cursor=6821,
            embedded_animation_phases=[6,6],object_execution_counts=[72,72],
            Sol_home=[400,80,0],enemy_home=[156,140,0],gauges=[[32,1440],[1584,1568]],
            enemy_charge=[16,11],enemy_result=35651584,regen_timers=[344,344],
            persistent_members=21,field_events=33,battle_rng_draws=0,wait_time=0,wait_flags=0,
            native_source_contract_groups=groups,new_ARM_vectors=0,
            full_scheduler_ARM_verified=False,combat_executed=False,field_return=False,
            BGM_id=31,BGM_playback_known=False),ctest_targets=int(ctest.group(1)),
        opening_executable_sha256=hashlib.sha256((ROOT/'build/Release/ffseraph_narration.exe').read_bytes()).hexdigest())
    for prefix,directory in (('sibling','Python'),('ffsmith','Engine')):
        upstream=WORKSPACE/directory
        git=['git','-c','safe.directory='+upstream.as_posix(),'-C',str(upstream)]
        prior[prefix+'_head_observed']=subprocess.check_output(git+['rev-parse','HEAD'],text=True).strip()
        prior[prefix+'_status_observed']=subprocess.check_output(git+['status','--porcelain'],text=True)
    prior['preview_sha256']={name:hashlib.sha256((ROOT/'build'/('battle-turn-'+name+'.png')).read_bytes()).hexdigest() for name in ('mid-preview','preview','field-preview')}
    (ROOT/'reports/battle-turn-fixtures.json').write_text(json.dumps(prior,indent=2)+'\n',encoding='utf-8')
    print(f'Verified {checks} frozen hash references ({implementation_checks} implementation, {checks-implementation_checks} review only); unchanged transports; not unique inputs or tests.')
    print('Native inventory:',json.dumps(inventory))
    print('Actual first enemy turn:',json.dumps(prior['turn_execution']))
    print('Release CTest targets:',prior['ctest_targets'])
    print('Opening executable SHA-256:',prior['opening_executable_sha256'])
    print('Observed siblings excluded from intake:',prior['sibling_head_observed'],repr(prior['sibling_status_observed']),prior['ffsmith_head_observed'],repr(prior['ffsmith_status_observed']))


if __name__ == '__main__':
    main()
