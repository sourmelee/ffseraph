"""Verify corpus accounting, independent replay determinism and preservation."""
import json
import sys
sys.dont_write_bytecode=True
from collections import Counter
from battle_capability_census import R, ORACLE, SERAPH, git, load, preserve, sha, write

def main():
    a=R/'reports/battle-capability-census.json'
    b=R/'build/census-repeat/battle-capability-census.json'
    assert a.read_bytes()==b.read_bytes(), 'Independent census must reproduce byte-for-byte'
    assert (R/'reports/battle-capability-census.md').read_bytes()==(R/'build/census-repeat/battle-capability-census.md').read_bytes()
    d=load(a);m=d['metrics']
    assert m['probe_contexts']==4580
    assert len(d['magic'])==m['magic_records']==512
    assert len(d['commands'])==m['command_records']==50
    assert len(d['scripts'])==m['bsc_distinct_records']==840
    assert Counter(s['bank'] for s in d['scripts'])=={0:645,1:195}
    assert sum(s['reachable_instructions'] for s in d['scripts'])==23768
    assert len({(s['bank'],s['id']) for s in d['scripts']})==840
    assert sum(len(s['probes']) for s in d['scripts'])==3717
    assert sum(m['magic_probe_outcomes'].values())==512
    assert sum(m['command_dispatch_outcomes'].values())==50
    assert sum(m['script_probe_outcomes'].values())==3717
    assert sum(row['count'] for row in d['failure_groups'].values())==144
    all_bad={x['id'] for x in d['magic'] if x['probe']['status']=='unsupported'}
    classified=[i for ids in d['all_magic_failure_groups'].values() for i in ids]
    assert len(classified)==len(set(classified))==len(all_bad)==378
    assert set(classified)==all_bad
    assert all(x['diagnosis']=='IMPLEMENTATION GAP' for x in d['magic'] if x['id'] in all_bad)
    assert not any(p['status']=='context-error' for s in d['scripts'] for p in s['probes'])
    assert all(len(s['probes'])>=3 for s in d['scripts'])
    assert all(c['dispatch_probe']['id']==c['id'] for c in d['commands'])
    assert all('raw' not in x and 'body_hex' not in x and 'record_hex' not in x for x in d['magic']+d['scripts'])
    ranks=load(R/'reports/battle-capability-priorities.json')
    assert sum(x['recommended'] for x in ranks['ranking'])==1
    assert ranks['ranking'][0]['impact']['first_boundary_scripts']==266
    assert len(ranks['ranking'][0]['impact']['blocked_learned_dependencies'])==72
    assert len(ranks['ranking'][0]['impact']['linked_magic_records'])==136
    assert ranks['ranking'][0]['impact']['guaranteed_new_admissions']==0
    audit=load(R/'reports/oracle-adoption-audit.json')
    assert len(audit['subsystems'])==29
    for row in audit['source_pins']+d['source_pins']:
        assert row['commit']==ORACLE
        raw=git(R.parent/'Python','show',row['commit']+':'+row['path'])
        assert sha(raw)==row['sha256'],row['path']
    pins=load(R/'reports/upstream-review-0.1.150.json')
    assert audit['current_pins']['gameplay']==pins['gameplay_pin']
    assert audit['current_pins']['presentation']==pins['presentation_pin']
    assert audit['current_pins']['menu']==pins['menu_pin']
    route=d['story_route']
    assert (route['frame'],route['map'],route['generation'])==(13424,600,20)
    assert route['retained_boundary']=='' and route['player_motion_action']==2
    assert route['field_maps']==[0,1,100,101,200,300,301,400,600]
    assert route['battle_formations']==[1,2,5,150]
    baseline=load(R/'build/battle-capability-census/preservation.json')
    now=preserve()
    assert baseline==now,'Frozen evidence or read-only sibling changed'
    assert not git(R,'diff','HEAD','--','src','CMakeLists.txt','tests').strip()
    assert git(R,'rev-parse','HEAD').decode().strip()==SERAPH
    assert sha((R/'build/Release/seraph_core.lib').read_bytes())==d['probe_build']['library_sha256']
    tested=load(R/'reports/map-name-tested-build-150.json')
    for row in tested['sources']+tested['local_binaries']:
        assert sha((R/row['path']).read_bytes())==row['sha256'],row['path']
    assert sha((R/'tools/battle_capability_probe.cpp').read_bytes())==d['probe_build']['source_sha256']
    log=(R/'build/battle-capability-census/regression.log').read_text(encoding='utf-8-sig')
    assert '100% tests passed, 0 tests failed out of 5' in log
    outputs=['battle-capability-census.json','battle-capability-census.md','oracle-adoption-audit.json','oracle-adoption-audit.md',
        'battle-capability-priorities.json','battle-capability-priorities.md','coverage-strategy-first-milestone.md']
    tools=['battle_capability_probe.cpp','battle_capability_census.py','audit_oracle_adoption.py','rank_battle_capabilities.py','verify_battle_capability_review.py']
    artifacts=[dict(path='reports/'+p,sha256=sha((R/'reports'/p).read_bytes())) for p in outputs]
    artifacts += [dict(path='tools/'+p,sha256=sha((R/'tools'/p).read_bytes())) for p in tools]
    result=dict(baseline_commit=SERAPH,runtime='0.1.150',oracle_commit=ORACLE,
        independent_census_byte_identical=True,independent_story_replay_fingerprints_verified=True,
        complete_asset_fingerprint_verified=True,corpus_accounting_verified=True,context_errors=0,
        old_211_survey_classification_unchanged=True,focused_ctests=5,focused_ctests_failed=0,
        focused_ctest_log_sha256=sha((R/'build/battle-capability-census/regression.log').read_bytes()),
        new_full_suite_run=False,new_arm_calls=0,new_admissions=0,runtime_changed=False,
        frozen_hashes_checked=len(now['files']),manifests_checked=now['manifests'],real_player_saves_unchanged=4,
        sibling_states_unchanged=True,original_library_unchanged=True,reviewed_oracle_pins=len(audit['source_pins']),
        artifacts=artifacts)
    write(R/'reports/battle-capability-review-validation.json',result)
    print(json.dumps({k:v for k,v in result.items() if k!='artifacts'},indent=2))

if __name__=='__main__':main()
