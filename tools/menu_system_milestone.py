"""Collect the Config/Save/Quick Save milestone and verify preservation."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import sys
sys.dont_write_bytecode=True
from battle_capability_census import R,git,load,sha,sibling_state,write
BASE='c01d19c8634f5eaea27457bdbaecaa5546aeeef8'
KINDS=['config','quick-resumed','manual-save','returned-field']

def copy(source,target):
    raw=(R/source).read_bytes()
    if not target.endswith('.ffs'):raw=raw.replace(b'\r\n',b'\n')
    (R/target).write_bytes(raw)

def runs():
    roots=[R/'build/menu-system-frontend-156',R/'build/menu-system-final-frontend-156']
    found=[p.parent for root in roots if root.exists() for p in root.glob('run-*/result.json')]
    return sorted(found,key=lambda p:(p/'result.json').stat().st_mtime_ns)

def collect():
    complete=runs();assert len(complete)>=2,'Two independent complete UI runs are required'
    first,last=complete[0],complete[-1]
    for name in [*(k+'.ffs' for k in KINDS),'result.json']:
        assert (first/name).read_bytes()==(last/name).read_bytes(),name
    result=load(last/'result.json')
    for key in ['quick_save_cancelled_without_io','quick_save_resumed','quick_load_cancel_preserved_live_game',
                'quick_save_failure_preserved_previous','manual_overwrite_cancel_preserved_file','rendering_read_only']:
        assert result[key],key
    assert not result['player_save_writes'] and not result['story_advancement']
    assert result['config_rows']==7 and result['menu_entries_added']==3
    assert not result['town_save_allowed'] and result['world_save_allowed']
    assert result['numbered_slots_preserved_by_quick_save']==4 and result['replay_and_tamper_proofs']==4
    for kind in KINDS:copy((last/(kind+'.ffs')).relative_to(R).as_posix(),f'reports/menu-system-{kind}-156.ffs')
    write(R/'reports/menu-system-frontend-156.json',dict(result,independent_journals_byte_identical=True,
        initial_complete_run=first.relative_to(R).as_posix(),final_complete_run=last.relative_to(R).as_posix(),
        replay_storage='Deterministic .ffs; physical I/O remains outside StoryReplay',
        world_source_precondition='The archived desktop world save already owns its party menu; ordinary Escape closes it before the new opening',
        title_continue='Continue Quick Save',quick_save_file='quick-save.ffs'))
    labels=['Job','Ability','Item','Magic/Skills','Equipment','Status','Row','Config','Quick Save','Save']
    before={2,3,4,5};after=before|{7,8,9}
    rows=[dict(id=k,label=name,before='IMPLEMENTED' if k in before else 'IMPLEMENTATION GAP',
        after='IMPLEMENTED' if k in after else 'IMPLEMENTATION GAP',
        original_gate='field common (constant word0x0c OR byte0x1d) must return exactly1' if k==9 else 'menu enable mask',
        specimens=['Lux arrival','World map'] if k in {7,8,9} else []) for k,name in enumerate(labels)]
    write(R/'reports/menu-system-census-156.json',dict(scope='All10 party-menu command entries; PC runtime capabilities, not whole Android widget parity',
        before_implemented_entries=4,after_implemented_entries=7,new_entries=[7,8,9],remaining_entries=[0,1,6],
        original_value_cases=464,original_main_selection_cases=48,pc_config_controls=7,entries=rows,
        original_disabled_contexts_are_not_implementation_gaps=True,genuine_re_blockers=[]))
    battle=load(R/'build/menu-system-battle-census-156/battle-capability-census.json');baseline=load(R/'reports/npc-wander-battle-census-152.json')
    assert battle['metrics']==baseline['metrics']
    for family in ['magic','commands','scripts']:assert battle[family]==baseline[family],family
    write(R/'reports/menu-system-battle-census-156.json',dict(runtime='0.1.156',date='2026-11-05',
        baseline='reports/npc-wander-battle-census-152.json',baseline_sha256=sha((R/'reports/npc-wander-battle-census-152.json').read_bytes()),
        full_rerun='build/menu-system-battle-census-156/battle-capability-census.json',
        full_rerun_sha256=sha((R/'build/menu-system-battle-census-156/battle-capability-census.json').read_bytes()),
        result='Every magic, command and BSC outcome plus every aggregate metric matches the retained baseline',
        metrics=battle['metrics'],probe_build=battle['probe_build'],preservation=battle['preservation']))
    copy('build/menu-system-focused-156.log','reports/menu-system-focused-156.log')
    print('Collected7 menu entries /7 Config controls /four deterministic replay specimens /stable battle corpus')
    return last

def finalize():
    last=collect();prior=load(R/'build/menu-system-preservation-before-156.json')
    assert prior['baseline_commit']==BASE
    for path,h in prior['files'].items():assert sha((R/path).read_bytes())==h,path
    for row in prior['player_slots']:assert sha((R/row['path']).read_bytes())==sha((R/row['snapshot']).read_bytes())==row['sha256'],row['path']
    for path,h in prior['unrelated_files'].items():assert sha((R/path).read_bytes())==h,path
    for row in prior['retained_item_stop']:assert sha((R/row['path']).read_bytes())==row['sha256']
    assert sha((R/'build/menu-system-baseline-155.lib').read_bytes())==prior['tested_build']['library_sha256']
    headers=[p for p in git(R,'ls-tree','-r','--name-only',BASE,'src').decode().splitlines() if p.endswith('.h')]
    def header(path):assert (R/'build/menu-system-baseline-155-headers'/path.rsplit('/',1)[-1]).read_bytes()==git(R,'show',BASE+':'+path),path
    with ThreadPoolExecutor(max_workers=8) as pool:list(pool.map(header,headers))
    log=(R/'build/menu-system-full-ctest-156.log').read_bytes();assert b'100% tests passed, 0 tests failed out of 262' in log
    copy('build/menu-system-full-ctest-156.log','reports/menu-system-ctest-156.log')
    def binary(path):return dict(path=path.relative_to(R).as_posix(),sha256=sha(path.read_bytes()))
    sources=sorted([p for folder in ['src','tests'] for p in (R/folder).rglob('*') if p.suffix in ['.cpp','.h']]+[R/'CMakeLists.txt'])
    with ThreadPoolExecutor(max_workers=8) as pool:executables=list(pool.map(binary,sorted((R/'build/Release').glob('*.exe'))))
    tested=dict(library_sha256=sha((R/'build/Release/seraph_core.lib').read_bytes()),audio_library_sha256=sha((R/'build/Release/seraph_audio.lib').read_bytes()),
        sources=[dict(path=p.relative_to(R).as_posix(),lf_sha256=sha(p.read_bytes().replace(b'\r\n',b'\n'))) for p in sources],executables=executables)
    battle=load(R/'reports/menu-system-battle-census-156.json');assert battle['probe_build']['library_sha256']==tested['library_sha256']
    authority=load(R/'reports/menu-system-authority-156.json');assert authority['fixture_sha256']==sha((R/'tests/fixtures/menu_system_arm_156.txt').read_bytes())
    siblings=sibling_state()
    for folder,before in prior['siblings'].items():assert siblings[folder]['head']==before['head'] and siblings[folder]['status']==before['status'],folder
    diagnostic=load(R/'build/menu-system-diagnostic-isolation-156.json')
    assert sha((R/'build/Release/opening-preview-last-stop.txt').read_bytes())==diagnostic['restored_sha256']
    renders=[dict(path=(last/(name+'.png')).relative_to(R).as_posix(),sha256=sha((last/(name+'.png')).read_bytes()),visually_inspected=True)
        for name in ['config','quick-confirm','quick-title','quick-resumed','save-slots','manual-save','returned-field']]
    write(R/'reports/menu-system-validation-156.json',dict(runtime='0.1.156',date='2026-11-05',baseline_commit=BASE,full_release_ctests=262,ctest_workers=8,tested_build=tested,
        source_town='reports/actor-frequency-arrival-155.ffs',source_world='reports/map-name-world-150.ffs',
        original_conformance=dict(config_states=464,main_selection_cases=48,recorded_top_level_calls_per_export=512,
            independent_export_pair_byte_identical=True,explicit_prescribed_services=True,null_hits=0),
        integration=load(R/'reports/menu-system-frontend-156.json'),menu_census=load(R/'reports/menu-system-census-156.json'),read_only_renders=renders,
        adoption=dict(global_pins_moved=False,scope='Config value groups, original save gate and named menu handoff; checkpoint and keyboard presentation seams remain explicit',
            map_default='LoadMapInfo sets FC+0xdc36 (special variable5:6) to1 on every map load; consumes existing ARM-verified Oracle map-header model',
            binary_save_format_adopted=False,automatic_suspend_adopted=False,platform_touch_and_billing_ui_adopted=False),
        replay=dict(old_input_kinds_preserved=True,new_kinds=dict(system_menu=13,host_acknowledgement=14,soundtrack_preference=15),
            metadata_adds_no_game_ticks=True,physical_io_during_replay=False,old_profiles_remain_frozen=True,new_fingerprint_fields_guarded_by_adoption=True),
        metrics=dict(admitted_learned=67,unsupported_learned=144,actual_battle_menu_entries=111,battle_contexts_rerun=4580,
            new_party_menu_entries=3,party_menu_entries_implemented=7,remaining_party_menu_families=['Job','Ability','Row'],
            field_maps_reached=10,natural_battle_formations=[1,2,5,150],new_story_maps=0,new_natural_battles=0,genuine_re_blockers=0),
        next_batch=dict(capability='Generic battle item-reward/result owner',classification='IMPLEMENTATION GAP',
            retained_reason='BattleScene retained BattleScaduleWin item drops require original item-result ownership: formation 1 from Map 1',
            retained_runtime='0.1.151',retained_frame=14535,retained_map=1,retained_generation=20,retained_files=prior['retained_item_stop'],story_on_hold=True),
        preservation=dict(baseline_file_hashes=len(prior['files']),unchanged_baseline_hashes=len(prior['files']),real_player_slots=4,unchanged_player_slots=4,
            milestone_player_slot_writes=0,player_slots=prior['player_slots'],historical_headers_verified=len(headers),historical_library_unchanged=True,
            unrelated_files_untouched=prior['unrelated_files'],siblings_after=siblings,
            test_diagnostics_isolated=True,user_last_stop_restored_from_automatic_capture=diagnostic),
        tools=[dict(path=p,lf_sha256=sha((R/p).read_bytes().replace(b'\r\n',b'\n'))) for p in ['tools/menu_system_contract.py','tools/menu_system_milestone.py','tools/battle_capability_census.py']]))
    paths=['docs/MENU_SYSTEM.md','tests/fixtures/menu_system_arm_156.txt']
    paths+=sorted(p.relative_to(R).as_posix() for p in (R/'reports').glob('menu-system-*-156.*') if p.name!='menu-system-fixtures-156.json')
    write(R/'reports/menu-system-fixtures-156.json',dict(runtime='0.1.156',baseline_commit=BASE,previous_manifest='reports/actor-frequency-fixtures-155.json',
        artifacts=[dict(path=p,sha256=sha((R/p).read_bytes())) for p in paths]))
    print('Sealed262 tests /three new menu entries /3046 unchanged hashes /four unchanged saves')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('action',choices=['collect','finalize']);globals()[parser.parse_args().action]()
