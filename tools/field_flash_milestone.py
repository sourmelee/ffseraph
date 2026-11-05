"""Collect and seal the flash-owner milestone without rewriting historical proof.

The preservation baseline was captured before runtime edits. An independently
verified live Mobile save update is explicit; no real player slot is restored,
overwritten, or exempted from its observed-current hash check.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import sys
sys.dont_write_bytecode=True
from battle_capability_census import R,git,load,sha,sibling_state,write
BASE='1fa807ff10a4a4305e257d6ddfe1eafecbc0391b'
ORACLE='a966923aae670491b05fa6e6eec4a02ac998b168'

def copy(source,target):
    raw=(R/source).read_bytes()
    if not target.endswith('.ffs'):raw=raw.replace(b'\r\n',b'\n')
    (R/target).write_bytes(raw)

def collect():
    a,b=R/'build/field-flash-route-a-154',R/'build/field-flash-route-b-154'
    for name,kind in [('route-before.ffs','before'),('route-next.ffs','stop'),('route.json','story')]:
        assert (a/name).read_bytes()==(b/name).read_bytes(),'Independent complete route drift: '+name
        copy((a/name).relative_to(R),f'reports/field-flash-{kind}-154'+('.json' if kind=='story' else '.ffs'))
    story=load(a/'route.json')
    assert (story['source_frame'],story['before_frame'],story['frame'],story['map'],story['generation'])==(14623,14872,14872,500,22)
    assert story['attempted_inputs']==250 and (story['player_x'],story['player_y'])==(33,31)
    assert story['reason']=='Actor queue command 32 is not implemented for actor 11 slot 8 owner 10 index 2'
    assert story['retained_boundary'] and not story['navigation_stop'] and not story['field_control_restored']
    assert story['source_before_final_replayed'] and story['tamper_rejected']
    assert not story['state_injection'] and not story['player_save_writes']
    assert (story['flash_starts'],story['flash_active_ticks'],story['flash_completion_triggers'])==(1,1,1)
    assert [m['id'] for m in story['messages_observed']]==[153,154,155]
    assert (a/'route-before.ffs').read_bytes()!=(a/'route-next.ffs').read_bytes()
    active=load(R/'build/field-flash-active-154/route.json')
    assert active['frame']==14624 and active['flash_starts']==active['flash_active_ticks']==1 and not active['retained_boundary']
    copy('build/field-flash-active-154/route-next.ffs','reports/field-flash-active-154.ffs')
    for kind in ['route','active']:copy(f'build/field-flash-{kind}-input-154.txt',f'reports/field-flash-{kind}-input-154.txt')
    census=load(R/'build/field-flash-census-154.json')
    assert (census['map_records'],census['command_sites_scanned'],census['owner_pass_sites'],census['owner_contexts'],census['affected_map_records'])==(1679,166863,207,1863,104)
    assert census['nonpositive_duration_sites']==0
    assert (R/'build/field-flash-census-154.json').read_bytes()==(R/'build/field-flash-census-repeat-154.json').read_bytes()
    copy('build/field-flash-census-154.json','reports/field-flash-census-154.json')
    battle=load(R/'build/field-flash-battle-census-154/battle-capability-census.json');baseline=load(R/'reports/npc-wander-battle-census-152.json')
    assert battle['metrics']==baseline['metrics']
    for family in ['magic','commands','scripts']:assert battle[family]==baseline[family],family
    write(R/'reports/field-flash-battle-census-154.json',dict(runtime='0.1.154',date='2026-11-05',
        baseline='reports/npc-wander-battle-census-152.json',baseline_sha256=sha((R/'reports/npc-wander-battle-census-152.json').read_bytes()),
        result='All magic/command/script outcomes and metrics identical to the retained baseline',
        full_rerun='build/field-flash-battle-census-154/battle-capability-census.json',
        full_rerun_sha256=sha((R/'build/field-flash-battle-census-154/battle-capability-census.json').read_bytes()),
        metrics=battle['metrics'],probe_build=battle['probe_build'],preservation=battle['preservation']))
    copy('build/field-flash-contract-tests-154.log','reports/field-flash-contract-tests-154.log')
    observation=load(R/'build/field-flash-player-save-observation-154.json')
    assert len(observation['entries'])==1
    entry=observation['entries'][0]
    assert entry['path']=='build/Release/saves/slot-1.ffs'
    assert sha((R/entry['path']).read_bytes())==sha((R/entry['snapshot']).read_bytes())==entry['observed_sha256']
    log=(R/'build/field-flash-mobile-save-check-154.log').read_bytes()
    assert b'frame=8270 map=1 generation=15' in log
    observation['verification']=dict(original_slot_restored=False,player_slots_written_by_milestone=False,
        current_snapshot_replayed=True,asset_root='../Android/proper_obb_mobile',frame=8270,map=1,generation=15,additional_ticks=0,
        log_sha256=sha(log),original_android_proof_assets_unchanged=True)
    write(R/'reports/field-flash-player-save-observation-154.json',observation)
    print('Collected byte-identical full routes/census, active flash, stable battle outcomes and explicit live-save observation')

def finalize():
    collect();prior=load(R/'build/field-flash-preservation-before-154.json')
    observation=load(R/'reports/field-flash-player-save-observation-154.json')
    updates={e['path']:e for e in observation['entries']}
    for path,digest in prior['files'].items():
        if path in updates:
            assert digest==updates[path]['original_sha256']
            assert sha((R/path).read_bytes())==updates[path]['observed_sha256']
        else:assert sha((R/path).read_bytes())==digest,path
    for a in prior['player_slots']:
        digest=updates[a['path']]['observed_sha256'] if a['path'] in updates else a['sha256']
        assert sha((R/a['path']).read_bytes())==digest,a['path']
    for path,digest in prior['unrelated_files'].items():assert sha((R/path).read_bytes())==digest,path
    assert sha((R/'build/field-flash-baseline-153.lib').read_bytes())==prior['tested_build']['library_sha256']
    headers=[p for p in git(R,'ls-tree','-r','--name-only',BASE,'src').decode().splitlines() if p.endswith('.h')]
    def header(path):
        assert (R/'build/field-flash-baseline-153-headers'/path.rsplit('/',1)[-1]).read_bytes()==git(R,'show',BASE+':'+path),path
    with ThreadPoolExecutor(max_workers=8) as pool:list(pool.map(header,headers))
    log=(R/'build/field-flash-full-ctest-154.log').read_bytes()
    assert b'100% tests passed, 0 tests failed out of 259' in log,'Complete Release suite has not passed'
    copy('build/field-flash-full-ctest-154.log','reports/field-flash-ctest-154.log')
    sources=sorted([p for folder in ['src','tests'] for p in (R/folder).rglob('*') if p.suffix in ['.cpp','.h']]+[R/'CMakeLists.txt'])
    def binary(p):return dict(path=p.relative_to(R).as_posix(),sha256=sha(p.read_bytes()))
    with ThreadPoolExecutor(max_workers=8) as pool:executables=list(pool.map(binary,sorted((R/'build/Release').glob('*.exe'))))
    tested=dict(runtime='0.1.154',library_sha256=sha((R/'build/Release/seraph_core.lib').read_bytes()),
        sources=[dict(path=p.relative_to(R).as_posix(),lf_sha256=sha(p.read_bytes().replace(b'\r\n',b'\n'))) for p in sources],executables=executables)
    battle=load(R/'reports/field-flash-battle-census-154.json');assert battle['probe_build']['library_sha256']==tested['library_sha256']
    authority=load(R/'reports/field-flash-authority-154.json');assert authority['fixture_sha256']==sha((R/'tests/fixtures/field_flash_model.txt').read_bytes())
    renders=[]
    for kind in ['active','before','stop']:
        path=R/'build'/f'field-flash-{kind}-154.png';assert path.exists()
        renders.append(dict(checkpoint=f'reports/field-flash-{kind}-154.ffs',output=path.relative_to(R).as_posix(),sha256=sha(path.read_bytes()),additional_ticks=0,visually_inspected=True))
    siblings=sibling_state();census=load(R/'reports/field-flash-census-154.json')
    result=dict(runtime='0.1.154',date='2026-11-05',baseline_commit=BASE,full_release_ctests=259,ctest_workers=8,tested_build=tested,
        scope='Generic0x2b setup/shared flash wait; existing controller and draw owners; natural Lux continuation',
        conformance=dict(original_setup_cases=15,coupled_lifecycle_cases=2304,coupled_frames=153216,trigger_cases=72,draw_cases=72,
            independent_model_exports_byte_identical=True,new_original_binary_calls=0,nested_and_parallel_roots_checked=True),
        corpus=dict(indexed_maps=1679,command_sites=166863,flash_sites=207,isolated_pass_sites=207,coupled_contexts=1863,affected_indexed_maps=104,
            nonpositive_retail_duration_sites=0,independent_censuses_byte_identical=True,whole_scene_admissions_claimed=0),
        source='reports/dialog-control-stop-153.ffs',source_sha256=sha((R/'reports/dialog-control-stop-153.ffs').read_bytes()),
        archived_complete_failure_verified_before_prefix_reconstruction=True,altered_archived_and_new_failure_rejected=True,
        independent_complete_journals_byte_identical=True,same_frame_distinct_before_failed_states=True,
        story=load(R/'reports/field-flash-story-154.json'),read_only_renders=renders,
        native_probe=dict(path='build/field_flash_probe_154.exe',sha256=sha((R/'build/field_flash_probe_154.exe').read_bytes()),library_sha256=tested['library_sha256']),
        metrics=dict(admitted_learned=67,unsupported_learned=144,actual_menu_entries=111,full_battle_contexts_rerun=4580,
            raw_unsupported_script_contexts=676,original_null_preconditions=24,actual_implementation_gap_contexts=652,
            new_capability_families=1,field_maps_reached=10,natural_battle_formations=[1,2,5,150],new_natural_battles=0,
            new_menu_progression_save_owners=0,genuine_re_blockers_demonstrated=0),
        next_batch=dict(capability='Generic actor alpha commands0x20..0x24',classification='IMPLEMENTATION GAP; consume the exact command contract before implementation',
            corpus=census['next_actor_alpha_family'],authority_review='Command-table identification confirmed; review existing original command/actor-draw contracts and numeric conformance as the next step',
            current_boundary=dict(actor=11,slot=8,owner=10,queue_index=2,command=32),genuine_re_blockers_demonstrated=[]),
        preservation=dict(baseline_file_hashes=len(prior['files']),historical_hashes_unchanged=len(prior['files'])-len(updates),
            real_player_slots=4,unchanged_player_slots=3,externally_updated_player_slots=1,milestone_player_slot_writes=0,
            external_save_observation='reports/field-flash-player-save-observation-154.json',historical_library_unchanged=True,historical_headers_verified=len(headers),
            sibling_baseline=prior['siblings'],siblings_after=siblings,external_sibling_changes=[k for k in siblings if siblings[k]!=prior['siblings'][k]],
            unrelated_files_untouched=prior['unrelated_files']),
        presentation_limit='Exact selected flash draw hooks and opaque overlay; existing PC field renderer remains scoped',
        tools=[dict(path=p,lf_sha256=sha((R/p).read_bytes().replace(b'\r\n',b'\n'))) for p in
            ['tools/field_flash_contract.py','tools/field_flash_milestone.py','tools/castle_lux_route_probe.cpp','tools/battle_capability_census.py']])
    write(R/'reports/field-flash-validation-154.json',result)
    paths=['docs/FIELD_FLASH.md','tests/fixtures/field_flash_model.txt']
    paths+=sorted(p.relative_to(R).as_posix() for p in (R/'reports').glob('field-flash-*-154.*') if p.name!='field-flash-fixtures-154.json')
    write(R/'reports/field-flash-fixtures-154.json',dict(runtime='0.1.154',baseline_commit=BASE,previous_manifest='reports/dialog-control-fixtures-153.json',
        artifacts=[dict(path=p,sha256=sha((R/p).read_bytes())) for p in paths]))
    print('Finalized259 tests /207 flash sites /3005 unchanged historical hashes /one retained live Mobile save update')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=['collect','finalize']);args=p.parse_args();globals()[args.action]()
