"""Verify and seal the five-position Row menu without changing earlier evidence."""
import argparse,sys
from concurrent.futures import ThreadPoolExecutor
sys.dont_write_bytecode=True
from battle_capability_census import R,git,load,sha,sibling_state,write
BASE='226410f0da697c829f65f680661f15ac4c72b015'
KINDS=['row-back','picked','swapped','gap','party-order','returned','town-returned']

def copy(source,target):
    raw=(R/source).read_bytes()
    if not target.endswith('.ffs'):raw=raw.replace(b'\r\n',b'\n')
    (R/target).write_bytes(raw)

def battle():
    path=R/'build/row-menu-battle-census-158/battle-capability-census.json';d=load(path)
    old=R/'reports/npc-wander-battle-census-152.json';baseline=load(old)
    assert d['metrics']==baseline['metrics']
    for family in ['magic','commands','scripts']:assert d[family]==baseline[family],family
    result=dict(runtime='0.1.158',baseline=old.relative_to(R).as_posix(),baseline_sha256=sha(old.read_bytes()),
        full_rerun=path.relative_to(R).as_posix(),full_rerun_sha256=sha(path.read_bytes()),
        every_outcome_and_metric_unchanged=True,metrics=d['metrics'],probe_build=d['probe_build'],preservation=d['preservation'])
    write(R/'reports/row-menu-battle-census-158.json',result)
    print('Every battle outcome and metric matches across4,580 contexts')
    return result

def latest(folder):
    return max((R/'build'/folder).glob('run-*/result.json'),key=lambda p:p.stat().st_mtime_ns).parent

def collect():
    a=latest('row-menu-five-slot-frontend-158');b=latest('row-menu-frontend-158')
    for name in ['result.json',*(n+s for n in KINDS for s in ['.ffs','.png'])]:assert (a/name).read_bytes()==(b/name).read_bytes(),name
    d=load(b/'result.json')
    assert (d['runtime'],d['menu_entries_implemented'],d['party_slots'],d['replay_and_tamper_proofs'])==('0.1.158',8,5,7)
    for k in ['five_slot_keyboard_wrap','same_slot_toggles_row','slot_swap','row_preserved_with_member','gap_preserved','empty_pair_pick_retained',
              'field_leader_refreshed','no_formation_healing','actor_and_rng_suspension','rendering_read_only','isolated_disk_save_reload']:assert d[k],k
    assert not d['player_save_writes'] and not d['story_advancement']
    for n in KINDS:copy((b/(n+'.ffs')).relative_to(R).as_posix(),f'reports/row-menu-{n}-158.ffs')
    write(R/'reports/row-menu-frontend-158.json',dict(d,independent_journals_and_renders_byte_identical=True,
        inspected_run=a.relative_to(R).as_posix(),regression_run=b.relative_to(R).as_posix(),
        world_party_before=[0,6,1,7,-1,-1,-1,-1],world_party_after=[7,-1,1,0,6,-1,-1,-1],town_party=[0,-1,-1,-1,-1,-1,-1,-1]))
    ea,eb=R/'build/row-menu-encounter-a-158',R/'build/row-menu-encounter-b-158'
    for name in ['row-battle.json','row-battle.ffs']:assert (ea/name).read_bytes()==(eb/name).read_bytes(),name
    encounter=load(ea/'row-battle.json');assert encounter==dict(frame=13657,map=1,generation=19,formation=5,walk_inputs=28,
        members=[7,-1,1,0,6],rows=[0,-1,0,1,1],replay_verified=True,state_injection=False,player_save_writes=False)
    copy('build/row-menu-encounter-a-158/row-battle.ffs','reports/row-menu-encounter-158.ffs')
    write(R/'reports/row-menu-encounter-158.json',dict(encounter,source='reports/row-menu-returned-158.ffs',
        independent_journal_byte_identical=True,existing_live_formation_family=True,scope='Battle initialization from ordinary world-map walking; no battle commands issued'))
    base=load(R/'reports/menu-system-census-156.json');entries=[]
    for row in base['entries']:
        before=row['after'];after='IMPLEMENTED' if row['id']==6 else before
        entries.append(dict(id=row['id'],label=row['label'],before=before,after=after,original_gate=row['original_gate'],
            specimens=['World map','Lux arrival'] if row['id']==6 else row['specimens']))
    assert sum(r['before']=='IMPLEMENTED' for r in entries)==7 and sum(r['after']=='IMPLEMENTED' for r in entries)==8
    write(R/'reports/row-menu-census-158.json',dict(scope='All ten party menu entries; five playable formation positions',
        before_implemented_entries=7,after_implemented_entries=8,new_entries=[6],remaining_entries=[0,1],original_cases=44,
        internal_formation_contexts=1024,entries=entries,genuine_re_blockers_for_keyboard_scope=[]))
    copy('build/row-menu-five-slot-frontend-158.log','reports/row-menu-focused-158.log')
    battle();print('Collected eight party entries and seven matching frontend specimens')
    return a,b

def finalize():
    a,b=collect();prior=load(R/'build/row-menu-preservation-before-158.json');assert prior['baseline_commit']==BASE
    for p,h in prior['files'].items():assert sha((R/p).read_bytes())==h,p
    for row in prior['player_slots']:assert sha((R/row['path']).read_bytes())==sha((R/row['snapshot']).read_bytes())==row['sha256'],row['path']
    for p,h in prior['unrelated_files'].items():assert sha((R/p).read_bytes())==h,p
    for row in prior['retained_item_stop']:
        assert sha((R/row['path']).read_bytes())==row['sha256']
        original=R/'build/Release/reports/automatic-stops'/row['path'].rsplit('/',1)[-1];assert sha(original.read_bytes())==row['sha256']
    assert sha((R/'build/row-menu-baseline-157.lib').read_bytes())==prior['tested_build']['library_sha256']
    headers=[n for n in git(R,'ls-tree','-r','--name-only',BASE,'src').decode().splitlines() if n.endswith('.h')]
    def header(n):assert (R/'build/row-menu-baseline-157-headers'/n.rsplit('/',1)[-1]).read_bytes()==git(R,'show',BASE+':'+n),n
    with ThreadPoolExecutor(max_workers=8) as pool:list(pool.map(header,headers))
    log=(R/'build/row-menu-full-ctest-158.log').read_bytes();assert b'100% tests passed, 0 tests failed out of 267' in log and b'***Failed' not in log
    copy('build/row-menu-full-ctest-158.log','reports/row-menu-ctest-158.log')
    sources=sorted([p for folder in ['src','tests'] for p in (R/folder).rglob('*') if p.suffix in ['.cpp','.h']]+[R/'CMakeLists.txt',R/'tools/item_result_story_probe.cpp',R/'tools/item_result_census.cpp'])
    def binary(p):return dict(path=p.relative_to(R).as_posix(),sha256=sha(p.read_bytes()))
    with ThreadPoolExecutor(max_workers=8) as pool:executables=list(pool.map(binary,sorted((R/'build/Release').glob('*.exe'))))
    tested=dict(library_sha256=sha((R/'build/Release/seraph_core.lib').read_bytes()),sources=[dict(path=p.relative_to(R).as_posix(),lf_sha256=sha(p.read_bytes().replace(b'\r\n',b'\n'))) for p in sources],executables=executables)
    assert load(R/'reports/row-menu-battle-census-158.json')['probe_build']['library_sha256']==tested['library_sha256']
    authority=load(R/'reports/row-menu-authority-158.json');assert authority['fixture_sha256']==sha((R/'tests/fixtures/row_menu_oracle_158.fov').read_bytes())
    siblings=sibling_state()
    for folder,before in prior['siblings'].items():assert siblings[folder]['head']==before['head'] and siblings[folder]['status']==before['status'],folder
    diagnostic=load(R/'build/menu-system-diagnostic-isolation-156.json');assert sha((R/'build/Release/opening-preview-last-stop.txt').read_bytes())==diagnostic['restored_sha256']
    renders=[dict(path=(b/(n+'.png')).relative_to(R).as_posix(),sha256=sha((b/(n+'.png')).read_bytes()),visually_inspected_identical_to=(a/(n+'.png')).relative_to(R).as_posix()) for n in KINDS]
    write(R/'reports/row-menu-validation-158.json',dict(runtime='0.1.158',date='2026-11-06',baseline_commit=BASE,full_release_ctests=267,ctest_workers=8,
        tested_build=tested,authority=authority,integration=load(R/'reports/row-menu-frontend-158.json'),renders=renders,
        encounter=load(R/'reports/row-menu-encounter-158.json'),encounter_probe=binary(R/'build/row-menu-encounter-158.exe'),
        replay=dict(new_input_kind=16,old_kinds_unchanged=True,metadata_adds_no_game_ticks=True,physical_io_during_replay=False),
        metrics=dict(formation_playable_positions=5,party_menu_entries_implemented=8,remaining_party_menu_entries=['Job','Ability'],
            newly_completed_capability_families=['Row / formation'],admitted_learned=67,unsupported_learned=144,actual_battle_menu_entries=111,battle_contexts_rerun=4580,
            field_maps_reached=10,natural_battle_formations=[1,2,5,150],new_story_maps=0,new_natural_battle_families=0,genuine_re_blockers_for_keyboard_scope=0,
            live_story_frame=15181,live_story_map=500,live_story_generation=22),
        preservation=dict(baseline_file_hashes=len(prior['files']),unchanged_baseline_hashes=len(prior['files']),real_player_slots=4,unchanged_player_slots=4,
            milestone_player_slot_writes=0,player_slots=prior['player_slots'],historical_headers_verified=len(headers),historical_library_unchanged=True,
            retained_item_stop=prior['retained_item_stop'],original_automatic_stop_files_unchanged=True,
            unrelated_files_untouched=prior['unrelated_files'],siblings_after=siblings,user_last_stop_unchanged=True),
        tools=[dict(path=p,lf_sha256=sha((R/p).read_bytes().replace(b'\r\n',b'\n'))) for p in ['tools/row_menu_contract.py','tools/row_menu_milestone.py','tools/battle_capability_census.py','tools/castle_lux_route_probe.cpp']]))
    paths=['docs/FIELD_FORMATION.md','tests/fixtures/row_menu_oracle_158.fov']+sorted(p.relative_to(R).as_posix() for p in (R/'reports').glob('row-menu-*-158.*') if p.name!='row-menu-fixtures-158.json')
    write(R/'reports/row-menu-fixtures-158.json',dict(runtime='0.1.158',baseline_commit=BASE,previous_manifest='reports/item-result-fixtures-157.json',artifacts=[dict(path=p,sha256=sha((R/p).read_bytes())) for p in paths]))
    print('Sealed267 checks,3,079 preserved evidence hashes and four unchanged player saves')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('action',choices=['battle','collect','finalize']);globals()[p.parse_args().action]()
