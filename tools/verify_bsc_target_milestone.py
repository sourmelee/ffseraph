"""Verify 0.1.151 corpus deltas, complete regression and preserved authority."""
import hashlib,json,sys
from pathlib import Path
sys.dont_write_bytecode=True
from battle_capability_census import R,ORACLE,git,load,preserve,sha,write

def main():
    first=R/'build/bsc-target-census-151/battle-capability-census.json'
    repeat=R/'build/bsc-target-census-repeat-151/battle-capability-census.json'
    assert first.read_bytes()==repeat.read_bytes(),'Independent corpus output drift'
    census=load(first);old=load(R/'reports/battle-capability-census.json')
    assert census['metrics']['probe_contexts']==old['metrics']['probe_contexts']==4580
    assert census['metrics']['admitted_learned']==67 and census['metrics']['unsupported_learned']==144
    assert census['target_owner_delta']['newly_admitted_learned']==[]
    assert census['metrics']['script_probe_outcomes']['unsupported']==652
    assert census['metrics']['distinct_scripts_with_observed_unsupported']==238
    assert census['metrics']['raw_unsupported_script_contexts']==676
    assert census['metrics']['original_null_precondition_contexts']==24
    remaining=[p for s in census['scripts'] for p in s['probes'] if p['boundary_class']=='target-selection']
    assert len(remaining)==17
    assert all('BSC_SetAction default target selection' in p['reason'] for p in remaining)
    # Every earlier TARGET first boundary advances; command-default selection
    # remains a different, explicitly unimplemented action owner.
    old_cases={(s['bank'],s['id'],p['mode'],p['profile']):p for s in old['scripts'] for p in s['probes']}
    advanced=[];completed=[]
    for s in census['scripts']:
        for p in s['probes']:
            key=(s['bank'],s['id'],p['mode'],p['profile']);before=old_cases[key]
            if 'Native BSC_SetTarget mode ' in before['reason']:
                assert p['reason']!=before['reason'],key
                advanced.append(key)
                if p['completed_packets']>before['completed_packets']:completed.append(key)
    authority=load(R/'reports/bsc-target-authority-151.json')
    assert authority['model_cases']==1008 and authority['original_portable_target_vectors_replayed']==16
    assert sha((R/'tests/fixtures/bsc_target_model.fov').read_bytes())==authority['fov_sha256']
    for pin in authority['source_pins']:
        assert sha(git(R.parent/'Python','show',pin['commit']+':'+pin['path']))==pin['sha256']
    # HEAD moved upstream during the interrupted task. Gameplay authority for
    # this owner must still be identical; never import its dirty working files.
    for path in ['ffd/battle/action.py','ffd/battle/auto.py','ffd/battle/physical.py','ffd/battle/bsc_exec.py']:
        assert not git(R.parent/'Python','diff',ORACLE,'HEAD','--',path).strip(),path
    before=load(R/'build/bsc-target-census-work-151/preservation.json');after=preserve()
    assert before['files']==after['files'] and before['player_slots']==after['player_slots']
    assert before['siblings']['Engine']==after['siblings']['Engine'],'Read-only FFSmith state changed'
    oracle_external_drift=before['siblings']['Python']!=after['siblings']['Python']
    review=load(R/'reports/battle-capability-review-validation.json')
    historical_source=0
    for artifact in review['artifacts']:
        if artifact['path'].startswith('tools/'):
            assert sha(git(R,'show','7b3b382969978880ea30f5435aba0a69d947686f:'+artifact['path']))==artifact['sha256'];historical_source+=1
        else:
            assert sha((R/artifact['path']).read_bytes())==artifact['sha256'],artifact['path']
    log=(R/'build/bsc-target-ctest-151.log').read_text(encoding='utf-8',errors='replace')
    assert '100% tests passed, 0 tests failed out of 256' in log,'Full regression incomplete or failed'
    assert sha((R/'build/Release/seraph_core.lib').read_bytes())==census['probe_build']['library_sha256']
    paths=[p for p in (R/'src').glob('*') if p.suffix in ('.cpp','.h')]+[R/'CMakeLists.txt',R/'tests/bsc_target_tests.cpp']
    source_pins=[dict(path=p.relative_to(R).as_posix(),sha256=sha(p.read_bytes())) for p in sorted(paths)]
    result=dict(runtime='0.1.151',date='2026-11-04',oracle_pin=ORACLE,
        oracle_observed_head=git(R.parent/'Python','rev-parse','HEAD').decode().strip(),
        oracle_resume_intake_head='da66d9ec6635fc078e1f5323620e31f10a6d0479',
        native_model_cases=1008,original_portable_vectors_replayed_in_python=16,new_arm_calls=0,
        full_ctests=256,failed_ctests=0,independent_census_byte_identical=True,
        raw_unsupported_script_contexts_before=938,raw_unsupported_script_contexts_after=676,
        implementation_gap_contexts_after=652,implementation_gap_distinct_scripts_after=238,original_null_precondition_contexts=24,
        target_selector_guard_contexts_replaced=len(advanced),target_selector_guard_distinct_scripts_replaced=len({k[:2] for k in advanced}),
        target_packets_completed_contexts=len(completed),target_packets_completed_distinct_scripts=len({k[:2] for k in completed}),
        default_command_target_contexts_remaining=17,new_admissions=0,
        frozen_files_checked=len(after['files']),frozen_manifests_checked=after['manifests'],player_saves_unchanged=4,
        smith_state_unchanged=True,oracle_working_tree_written=False,oracle_external_drift_observed=oracle_external_drift,
        oracle_state_before=before['siblings']['Python'],oracle_state_after=after['siblings']['Python'],historical_source_blobs_verified=historical_source,
        source_pins=source_pins,ctest_log_sha256=sha((R/'build/bsc-target-ctest-151.log').read_bytes()),
        library_sha256=census['probe_build']['library_sha256'])
    for suffix in ['json','md']:
        source=first.with_suffix('.'+suffix)
        (R/f'reports/bsc-target-census-151.{suffix}').write_bytes(source.read_bytes())
    write(R/'reports/bsc-target-validation-151.json',result)
    (R/'reports/bsc-target-ctest-151.log').write_bytes((R/'build/bsc-target-ctest-151.log').read_bytes())
    frozen=['reports/bsc-target-census-151.json','reports/bsc-target-census-151.md','reports/bsc-target-authority-151.json',
        'reports/bsc-target-validation-151.json','reports/bsc-target-ctest-151.log','reports/bsc-target-0.1.151.md','tests/fixtures/bsc_target_model.fov',
        'reports/battle-capability-review-validation.json']
    frozen += [a['path'] for a in review['artifacts'] if not a['path'].startswith('tools/')]
    write(R/'reports/bsc-target-fixtures-151.json',dict(runtime='0.1.151',baseline_commit='7b3b382969978880ea30f5435aba0a69d947686f',
        prior_preservation='reports/map-name-preservation-150.json',prior_additional_manifest='reports/map-name-fixtures.json',
        historical_tool_commit='7b3b382969978880ea30f5435aba0a69d947686f',
        artifacts=[dict(path=p,sha256=sha((R/p).read_bytes())) for p in frozen]))
    print(json.dumps({k:v for k,v in result.items() if k!='source_pins'},indent=2))

if __name__=='__main__':main()
