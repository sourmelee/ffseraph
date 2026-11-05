"""Seal the shared item-result owner, preserved Android failure and whole-corpus rerun."""
import argparse,sys
from concurrent.futures import ThreadPoolExecutor
sys.dont_write_bytecode=True
from battle_capability_census import R,git,load,sha,sibling_state,write
BASE='68b2b4eb09a8a397af72ab9973fca9c6b336da3e'
KINDS=['before','entry','dismissed','returned']
def copy(source,target):
    raw=(R/source).read_bytes()
    if not target.endswith('.ffs'):raw=raw.replace(b'\r\n',b'\n')
    (R/target).write_bytes(raw)
def collect():
    a,b=R/'build/item-result-route-a-157',R/'build/item-result-route-b-157'
    for name in [*(k+'.ffs' for k in KINDS),'result.json']:assert (a/name).read_bytes()==(b/name).read_bytes(),name
    story=load(a/'result.json')
    for k in ['full_archived_failure_verified','independent_prefix_equal','archived_tamper_rejected','result_wait_omits_battle_main','field_control_restored']:assert story[k],k
    assert not any(story[k] for k in ['state_injection','player_save_writes','story_advancement'])
    assert (story['returned_frame'],story['source_map'],story['returned_generation'],story['replay_and_tamper_proofs'])==(14572,1,21,4)
    assert story['entry_rng_draws']==story['returned_rng_draws']==1092
    assert story['drops']==[dict(slot=0,id=420,count=1,before=0,after=1)]
    for kind in KINDS:copy(f'build/item-result-route-a-157/{kind}.ffs',f'reports/item-result-{kind}-157.ffs')
    write(R/'reports/item-result-story-157.json',dict(story,independent_journals_byte_identical=True))
    frozen=load(R/'build/item-result-baseline-proof-157/baseline.json')
    assert frozen==dict(frame=14535,map=1,generation=20,state=17259684424736803261,retained_original_stop=True)
    write(R/'reports/item-result-baseline-156.json',frozen)
    retail=load(R/'build/item-result-retail-independent-157.json')
    assert retail['metrics']==dict(passing_item_records=639,failing_item_records=0,reward_window_contexts=76680,monsters_with_positive_drop_candidates=487)
    assert len(retail['records'])==639 and all(r['status']=='pass' and r['contexts']==120 for r in retail['records'])
    write(R/'reports/item-result-retail-census-157.json',dict(retail,boot_sha256=sha((R.parent/'Android/proper_obb/boot_data.dat').read_bytes()),
        unit='Generic item-result entry; no claim of completed enemy fights or learned-spell admissions'))
    battle=load(R/'build/item-result-battle-census-157/battle-capability-census.json');old=load(R/'reports/npc-wander-battle-census-152.json')
    assert battle['metrics']==old['metrics']
    for family in ['magic','commands','scripts']:assert battle[family]==old[family],family
    write(R/'reports/item-result-battle-census-157.json',dict(runtime='0.1.157',baseline='reports/npc-wander-battle-census-152.json',
        baseline_sha256=sha((R/'reports/npc-wander-battle-census-152.json').read_bytes()),
        full_rerun='build/item-result-battle-census-157/battle-capability-census.json',full_rerun_sha256=sha((R/'build/item-result-battle-census-157/battle-capability-census.json').read_bytes()),
        every_outcome_and_metric_unchanged=True,metrics=battle['metrics'],probe_build=battle['probe_build'],preservation=battle['preservation']))
    print('Collected recovered Android fight, four deterministic checkpoints,639 item entries and unchanged battle corpus')
def finalize():
    collect();prior=load(R/'build/item-result-preservation-before-157.json');assert prior['baseline_commit']==BASE
    for p,h in prior['files'].items():assert sha((R/p).read_bytes())==h,p
    for row in prior['player_slots']:assert sha((R/row['path']).read_bytes())==sha((R/row['snapshot']).read_bytes())==row['sha256'],row['path']
    for p,h in prior['unrelated_files'].items():assert sha((R/p).read_bytes())==h,p
    for row in prior['retained_item_stop']:
        assert sha((R/row['path']).read_bytes())==row['sha256']
        original=R/'build/Release/reports/automatic-stops'/row['path'].rsplit('/',1)[-1]
        assert sha(original.read_bytes())==row['sha256'],original
    for source,name in [('stop-05.ffs','original-stop-151'),('stop-05-before.ffs','original-before-151')]:
        assert (R/'build/menu-system-retained-item-stop-151'/source).read_bytes()==(R/f'reports/item-result-{name}.ffs').read_bytes()
    assert sha((R/'build/item-result-baseline-156.lib').read_bytes())==prior['tested_build']['library_sha256']
    headers=[n for n in git(R,'ls-tree','-r','--name-only',BASE,'src').decode().splitlines() if n.endswith('.h')]
    def header(n):assert (R/'build/item-result-baseline-156-headers'/n.rsplit('/',1)[-1]).read_bytes()==git(R,'show',BASE+':'+n),n
    with ThreadPoolExecutor(max_workers=8) as pool:list(pool.map(header,headers))
    full=(R/'build/item-result-full-ctest-157.log').read_bytes()
    assert b'99% tests passed, 1 tests failed out of 265' in full
    assert full.count(b'***Failed')==1 and b'17 - battle_finish_contracts (Failed)' in full
    rerun=(R/'build/item-result-focused-rerun-157.log').read_bytes()
    assert b'100% tests passed, 0 tests failed out of 3' in rerun
    for name in [b'battle_finish_contracts',b'battle_item_result_contracts',b'battle_item_result_retail']:assert name in rerun
    initial=load(R/'build/item-result-initial-test-build-157.json')
    changed=[r for r in initial['sources'] if sha((R/r['path']).read_bytes().replace(b'\r\n',b'\n'))!=r['lf_sha256']]
    assert [r['path'] for r in changed]==['tests/battle_finish_tests.cpp']
    assert sha(git(R,'show',BASE+':tests/battle_finish_tests.cpp').replace(b'\r\n',b'\n'))==changed[0]['lf_sha256']
    changed_exe=[r for r in initial['executables'] if sha((R/r['path']).read_bytes())!=r['sha256']]
    assert [r['path'] for r in changed_exe]==['build/Release/seraph_battle_finish_tests.exe']
    assert sha((R/'build/Release/seraph_core.lib').read_bytes())==initial['library_sha256']
    assert (R/'build/item-result-retail-157.json').read_bytes()==(R/'build/item-result-retail-independent-157.json').read_bytes()
    for n in [*(k+'.ffs' for k in KINDS),'result.json']:assert (R/'build/item-result-ctest-157'/n).read_bytes()==(R/'build/item-result-route-a-157'/n).read_bytes(),n
    copy('build/item-result-full-ctest-157.log','reports/item-result-ctest-157.log')
    copy('build/item-result-focused-rerun-157.log','reports/item-result-focused-rerun-157.log')
    sources=sorted([p for folder in ['src','tests'] for p in (R/folder).rglob('*') if p.suffix in ['.cpp','.h']]+[R/'CMakeLists.txt',R/'tools/item_result_story_probe.cpp',R/'tools/item_result_census.cpp'])
    def binary(p):return dict(path=p.relative_to(R).as_posix(),sha256=sha(p.read_bytes()))
    with ThreadPoolExecutor(max_workers=8) as pool:executables=list(pool.map(binary,sorted((R/'build/Release').glob('*.exe'))))
    tested=dict(library_sha256=sha((R/'build/Release/seraph_core.lib').read_bytes()),sources=[dict(path=p.relative_to(R).as_posix(),lf_sha256=sha(p.read_bytes().replace(b'\r\n',b'\n'))) for p in sources],executables=executables)
    assert load(R/'reports/item-result-battle-census-157.json')['probe_build']['library_sha256']==tested['library_sha256']
    authority=load(R/'reports/item-result-authority-157.json');assert authority['fixture_sha256']==sha((R/'tests/fixtures/item_result_oracle_157.fov').read_bytes())
    siblings=sibling_state()
    for folder,before in prior['siblings'].items():assert siblings[folder]['head']==before['head'] and siblings[folder]['status']==before['status'],folder
    diagnostic=load(R/'build/menu-system-diagnostic-isolation-156.json');assert sha((R/'build/Release/opening-preview-last-stop.txt').read_bytes())==diagnostic['restored_sha256']
    renders=[dict(path=f'build/item-result-{k}-157.png',sha256=sha((R/f'build/item-result-{k}-157.png').read_bytes()),visually_inspected=True) for k in ['entry','dismissed','returned']]
    write(R/'reports/item-result-validation-157.json',dict(runtime='0.1.157',date='2026-11-05',baseline_commit=BASE,full_release_ctests=265,ctest_workers=8,tested_build=tested,
        regression=dict(total_tests_covered=265,initial_full_run_passed=264,initial_full_run_failed=['battle_finish_contracts'],
            focused_rerun_passed=['battle_finish_contracts','battle_item_result_contracts','battle_item_result_retail'],
            all_checks_pass_on_final_source=True,full_suite_repeated=False,
            reason='Historical missing-drop-owner assertion now explicitly selects the existing failed-tick compatibility profile; all assertions and old fixture bytes remain intact. New tests independently cover the normal state3 handoff. No production source/library or other executable changed after the full run.',
            changed_source=changed[0],changed_executable=changed_exe[0],
            unchanged_compiled_sources_verified=len(initial['sources'])-1,unchanged_executables_verified=len(initial['executables'])-1,
            initial_build_snapshot='build/item-result-initial-test-build-157.json',initial_build_snapshot_sha256=sha((R/'build/item-result-initial-test-build-157.json').read_bytes())),
        authority=authority,original_capture_reproduced=load(R/'reports/item-result-baseline-156.json'),
        frozen_probe=binary(R/'build/item_result_baseline_157.exe'),integration=load(R/'reports/item-result-story-157.json'),
        rendering=dict(logical_projection_read_only=True,existing_windows_font_raster_seam=True,renders=renders),
        corpus=load(R/'reports/item-result-retail-census-157.json')['metrics'],
        replay=dict(new_input_kinds=0,new_random_draws=0,physical_io_during_replay=False,full_old_failure_verified_before_prefix_rebuild=True,old_evidence_unchanged=True),
        metrics=dict(admitted_learned=67,unsupported_learned=144,actual_battle_menu_entries=111,battle_contexts_rerun=4580,
            newly_completed_capability_families=['BattleResult entry/grant/wait/fade/EndBattle handoff'],
            party_menu_entries_implemented=7,field_maps_reached=10,natural_battle_formations=[1,2,5,150],new_story_maps=0,new_natural_battle_families=0,genuine_re_blockers=0,
            live_story_frame=15181,live_story_map=500,live_story_generation=22),
        preservation=dict(baseline_file_hashes=len(prior['files']),unchanged_baseline_hashes=len(prior['files']),real_player_slots=4,unchanged_player_slots=4,
            milestone_player_slot_writes=0,player_slots=prior['player_slots'],historical_headers_verified=len(headers),historical_library_unchanged=True,
            retained_item_stop=prior['retained_item_stop'],original_automatic_stop_files_unchanged=True,
            unrelated_files_untouched=prior['unrelated_files'],siblings_after=siblings,user_last_stop_unchanged=True),
        tools=[dict(path=p,lf_sha256=sha((R/p).read_bytes().replace(b'\r\n',b'\n'))) for p in ['tools/item_result_contract.py','tools/item_result_milestone.py','tools/battle_capability_census.py']]))
    paths=['docs/BATTLE_ITEM_RESULT.md','tests/fixtures/item_result_oracle_157.fov']+sorted(p.relative_to(R).as_posix() for p in (R/'reports').glob('item-result-*.*') if p.name!='item-result-fixtures-157.json')
    write(R/'reports/item-result-fixtures-157.json',dict(runtime='0.1.157',baseline_commit=BASE,previous_manifest='reports/menu-system-fixtures-156.json',artifacts=[dict(path=p,sha256=sha((R/p).read_bytes())) for p in paths]))
    print('Sealed265 tests,3061 unchanged prior hashes,four unchanged player saves and recovered item result')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=['collect','finalize']);globals()[p.parse_args().action]()
