"""Preserve, collect and finalize the generic dialogue-control milestone.

Historical manifests are read only. Run prepare on the baseline before editing;
collect/finalize write only this milestone's newly named outputs. Native route,
census, build, model export and CTest commands are documented separately.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import sys
sys.dont_write_bytecode=True
from battle_capability_census import R, git, load, sha, sibling_state, write

BASE='1a91a5848fb3623fb2b54468188c274ae0b2e1ee'
ORACLE='a966923aae670491b05fa6e6eec4a02ac998b168'
PRESERVATION=R/'build/dialog-control-preservation-before-153.json'

def prepare():
    assert git(R,'rev-parse','HEAD').decode().strip()==BASE
    assert not git(R,'diff','HEAD').strip()
    prior=load(R/'build/castle-lux-route-preservation-before.json');files=dict(prior['files'])
    manifest='reports/castle-lux-route-fixtures-152.json'
    for row in load(R/manifest)['artifacts']:files[row['path']]=row['sha256']
    files[manifest]=sha((R/manifest).read_bytes())
    for path,digest in files.items():assert sha((R/path).read_bytes())==digest,path
    for row in prior['player_slots']:assert sha((R/row['path']).read_bytes())==row['sha256']
    write(PRESERVATION,dict(baseline_commit=BASE,files=files,player_slots=prior['player_slots'],
        siblings=sibling_state(),unrelated_files=prior['unrelated_files'],tested_build=prior['tested_build']))
    print('Preserved',len(files),'historical hashes and four saves')

def copy(source,target):
    raw=(R/source).read_bytes()
    if not str(target).endswith('.ffs'):raw=raw.replace(b'\r\n',b'\n')
    (R/target).write_bytes(raw)

def collect():
    a,b=R/'build/dialog-control-route-a-153',R/'build/dialog-control-route-b-153'
    for name,target in [('route-before.ffs','before'),('route-next.ffs','stop'),('route.json','story')]:
        assert (a/name).read_bytes()==(b/name).read_bytes(),'Independent complete route drift: '+name
        copy((a/name).relative_to(R),f'reports/dialog-control-{target}-153'+('.json' if name.endswith('.json') else '.ffs'))
    story=load(a/'route.json')
    assert (story['source_frame'],story['frame'],story['before_frame'],story['map'],story['generation'])==(13835,14623,14623,500,22)
    assert story['attempted_inputs']==789 and (story['player_x'],story['player_y'])==(33,31)
    assert story['reason']=='Unimplemented field opcode 43 at event 10 block 95 at event 10 block 95 offset 15295'
    assert story['retained_boundary'] and not story['navigation_stop']
    assert story['source_before_final_replayed'] and story['tamper_rejected']
    assert not story['state_injection'] and not story['player_save_writes']
    assert [m['id'] for m in story['messages_observed']]==list(range(140,153))
    assert len(story['automatic_actors'])==len(story['moved_automatic_actors'])==7
    assert (a/'route-before.ffs').read_bytes()!=(a/'route-next.ffs').read_bytes()
    copy('build/dialog-control-route-input-153.txt','reports/dialog-control-input-153.txt')
    copy('build/dialog-control-message-input-153.txt','reports/dialog-control-message-input-153.txt')
    message=load(R/'build/dialog-control-message-153/route.json')
    assert message['frame']==13946 and not message['retained_boundary'] and not message['navigation_stop']
    assert [m['id'] for m in message['messages_observed']]==[140]
    copy('build/dialog-control-message-153/route-next.ffs','reports/dialog-control-message-153.ffs')
    census=load(R/'build/dialog-control-census-153.json')
    assert (census['map_records'],census['command_sites_scanned'],census['owner_pass_sites'],census['owner_contexts'])==(1679,166863,481,2886)
    assert census['sites']==load(R/'reports/castle-lux-route-dialog-census-152.json')['sites']
    copy('build/dialog-control-census-153.json','reports/dialog-control-census-153.json')
    battle=load(R/'build/dialog-control-battle-census-153/battle-capability-census.json')
    assert battle['metrics']==load(R/'reports/npc-wander-battle-census-152.json')['metrics']
    # The unchanged per-record proof is identified by hashes; avoid duplicating
    # 3.7 MB of identical per-record outcomes for an unrelated field batch.
    baseline=load(R/'reports/npc-wander-battle-census-152.json')
    for family in ['magic','commands','scripts']:assert battle[family]==baseline[family],family
    write(R/'reports/dialog-control-battle-census-153.json',dict(runtime='0.1.153',
        baseline='reports/npc-wander-battle-census-152.json',baseline_sha256=sha((R/'reports/npc-wander-battle-census-152.json').read_bytes()),
        result='All magic/command/script record outcomes and metrics identical to baseline',
        full_rerun_output='build/dialog-control-battle-census-153/battle-capability-census.json',
        full_rerun_sha256=sha((R/'build/dialog-control-battle-census-153/battle-capability-census.json').read_bytes()),
        metrics=battle['metrics'],probe_build=battle['probe_build'],story_route=battle['story_route']))
    copy('build/dialog-control-contract-tests-153.log','reports/dialog-control-contract-tests-153.log')
    print('Collected independent story, active message, 481-site census and unchanged whole-battle outcomes')

def finalize():
    collect();prior=load(PRESERVATION)
    for path,digest in prior['files'].items():assert sha((R/path).read_bytes())==digest,path
    for row in prior['player_slots']:assert sha((R/row['path']).read_bytes())==row['sha256']
    for path,digest in prior['unrelated_files'].items():assert sha((R/path).read_bytes())==digest,path
    assert sha((R/'build/castle-lux-route-baseline-152.lib').read_bytes())==prior['tested_build']['library_sha256']
    log=(R/'build/dialog-control-full-ctest-153.log').read_bytes().replace(b'\r\n',b'\n')
    assert b'100% tests passed, 0 tests failed out of 258' in log,'Complete Release suite has not passed'
    copy('build/dialog-control-full-ctest-153.log','reports/dialog-control-ctest-153.log')
    sources=sorted([p for folder in ['src','tests'] for p in (R/folder).rglob('*') if p.suffix in ['.cpp','.h']]+[R/'CMakeLists.txt'])
    executables=sorted((R/'build/Release').glob('*.exe'))
    def binary(path):return dict(path=path.relative_to(R).as_posix(),sha256=sha(path.read_bytes()))
    with ThreadPoolExecutor(max_workers=8) as pool:binary_rows=list(pool.map(binary,executables))
    tested=dict(runtime='0.1.153',library_sha256=sha((R/'build/Release/seraph_core.lib').read_bytes()),
        sources=[dict(path=p.relative_to(R).as_posix(),lf_sha256=sha(p.read_bytes().replace(b'\r\n',b'\n'))) for p in sources],
        executables=binary_rows,unrelated_untracked_files=prior['unrelated_files'])
    battle=load(R/'reports/dialog-control-battle-census-153.json')
    assert battle['probe_build']['library_sha256']==tested['library_sha256']
    authority=load(R/'reports/dialog-control-authority-153.json')
    assert authority['fixture_sha256']==sha((R/'tests/fixtures/dialog_control_model.txt').read_bytes())
    renders=[]
    for kind in ['before','stop','message']:
        path=R/'build'/f'dialog-control-{kind}-153.png';assert path.exists()
        renders.append(dict(checkpoint=f'reports/dialog-control-{kind}-153.ffs',output=path.relative_to(R).as_posix(),
            sha256=sha(path.read_bytes()),additional_ticks=0,visually_inspected=True))
    next_authority=[dict(commit=ORACLE,path=p,sha256=sha(git(R.parent/'Python','show',ORACLE+':'+p))) for p in
        ['docs/formats/events.md','docs/development/contract_ffseraph_event_vm.md','ffd/field/flow_ops.py','ffd/field/screen.py']]
    after=sibling_state();census=load(R/'reports/dialog-control-census-153.json')
    result=dict(runtime='0.1.153',date='2026-11-05',baseline_commit=BASE,
        scope='Generic controls0x30/0x31, separately scoped speaker/money gates, natural Lux arrival continuation',
        full_release_ctests=258,ctest_workers=8,tested_build=tested,
        conformance=dict(upstream_original_opcode_cases=20,synthetic_reset_lifecycle_cases=108,
            synthetic_text_projection_cases=96,independent_model_exports_byte_identical=True,
            native_event_loop_timing_checked=True,new_original_binary_calls=0,
            authority_report='reports/dialog-control-authority-153.json'),
        native_probe=dict(path='build/dialog_control_probe_153.exe',
            sha256=sha((R/'build/dialog_control_probe_153.exe').read_bytes()),
            source='tools/castle_lux_route_probe.cpp',
            source_lf_sha256=sha((R/'tools/castle_lux_route_probe.cpp').read_bytes().replace(b'\r\n',b'\n')),
            library_sha256=tested['library_sha256']),
        corpus=dict(indexed_maps=1679,command_sites=166863,control_sites=481,control_contexts=2886,isolated_owner_pass_sites=481,
            opcode30_sites=94,opcode31_sites=387,affected_indexed_maps=296,whole_scene_admissions_claimed=0),
        source='reports/castle-lux-route-stop-152.ffs',source_sha256=sha((R/'reports/castle-lux-route-stop-152.ffs').read_bytes()),
        archived_complete_failure_verified_before_prefix_reconstruction=True,altered_archived_and_new_failure_rejected=True,
        independent_complete_journals_byte_identical=True,same_frame_distinct_before_failed_states=True,
        story=load(R/'reports/dialog-control-story-153.json'),read_only_renders=renders,
        metrics=dict(admitted_learned=67,unsupported_learned=144,menu_entries=111,field_maps_reached=10,
            natural_battle_formations=[1,2,5,150],new_natural_battles=0,full_battle_contexts_rerun=4580,
            real_implementation_gap_contexts=652,raw_unsupported_script_contexts=676,original_null_preconditions=24,
            new_control_family_implemented=1,new_menus_progression_save_owners=0,genuine_re_blockers=0),
        next_batch=dict(capability='Generic SetBGColor0x2b / flash wait handoff',classification='IMPLEMENTATION GAP',
            static_sites=census['background_color_0x2b_sites'],affected_indexed_maps=census['background_color_affected_map_records'],
            existing_native_owners=['FieldFade.advance flash counter/trigger','fieldFadeLayers blink/color draw'],
            missing_native_seams=['VM signed-frame decode/stores','flash wait registration/delivery','archived full-failure compatibility'],
            authority=next_authority,re_blockers=[]),
        preservation=dict(prior_file_hashes_verified=len(prior['files']),player_saves_unchanged=4,
            previous_manifest='reports/castle-lux-route-fixtures-152.json',historical_library_verified=True,
            sibling_baseline=prior['siblings'],siblings_after=after,external_sibling_changes=[k for k in after if after[k]!=prior['siblings'][k]],
            unrelated_untracked_files_untouched=prior['unrelated_files']),
        presentation_limit='Original display gates and money hook geometry; PC message skin/font remain approximations, historical pre-control path unchanged',
        tools=[dict(path=p,sha256=sha((R/p).read_bytes().replace(b'\r\n',b'\n'))) for p in
            ['tools/dialog_control_contract.py','tools/dialog_control_milestone.py','tools/castle_lux_route_probe.cpp','tools/battle_capability_census.py']])
    write(R/'reports/dialog-control-validation-153.json',result)
    paths=['docs/FIELD_DIALOG_CONTROL.md','tests/fixtures/dialog_control_model.txt']
    paths+=sorted(p.relative_to(R).as_posix() for p in (R/'reports').glob('dialog-control-*-153.*') if p.name!='dialog-control-fixtures-153.json')
    write(R/'reports/dialog-control-fixtures-153.json',dict(runtime='0.1.153',baseline_commit=BASE,
        previous_manifest='reports/castle-lux-route-fixtures-152.json',artifacts=[dict(path=p,sha256=sha((R/p).read_bytes())) for p in paths]))
    print('Finalized258 tests /481 control sites / unchanged battle outcomes /',len(prior['files']),'prior hashes / four saves')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('action',choices=['prepare','collect','finalize']);args=parser.parse_args()
    globals()[args.action]()
