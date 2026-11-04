"""Freeze the separately reproduced Castle Lux live-story boundary."""
import json,sys
sys.dont_write_bytecode=True
from battle_capability_census import R,git,load,preserve,sha,write

def main():
    baseline='5851e90f42be9e6dd385a442b9c93212ed8b6bfb'
    git(R,'merge-base','--is-ancestor',baseline,'HEAD')
    assert not git(R,'diff','HEAD','--','src','CMakeLists.txt','tests').strip(),'Story evidence must not mix runtime changes'
    parent=load(R/'reports/bsc-target-validation-151.json')
    for source in parent['source_pins']:
        assert sha((R/source['path']).read_bytes())==source['sha256'],source['path']
    assert sha((R/'build/Release/seraph_core.lib').read_bytes())==parent['library_sha256']
    p=preserve();files=dict(p['files'])
    target=load(R/'reports/bsc-target-fixtures-151.json')
    for row in target['artifacts']:
        assert sha((R/row['path']).read_bytes())==row['sha256'],row['path']
        files[row['path']]=row['sha256']
    files['reports/bsc-target-fixtures-151.json']=sha((R/'reports/bsc-target-fixtures-151.json').read_bytes())
    out=R/'build/castle-lux-story-final-151';prior=R/'build/castle-lux-story-proof-151'
    proof=load(out/'castle-lux-story-boundary-151.json')
    assert proof['automatic_actor']==4 and proof['pattern']==2 and proof['failed_frame']==13440
    assert proof['complete_checkpoint_replays']==3 and proof['tampered_failed_state_rejected']
    assert not proof['state_injection'] and not proof['player_save_writes']
    assert proof['inputs']==17 and proof['successful_step_ends']==2
    for name in ['castle-lux-before-151.ffs','castle-lux-stop-151.ffs']:
        assert (out/name).read_bytes()==(prior/name).read_bytes(),'Independent full journal drift'
        (R/'reports'/name).write_bytes((out/name).read_bytes())
    (R/'reports/castle-lux-story-boundary-151.json').write_bytes((out/'castle-lux-story-boundary-151.json').read_bytes())
    oracle='a966923aae670491b05fa6e6eec4a02ac998b168'
    pins=[]
    for path in ['docs/formats/events.md','docs/development/contract_ffseraph_event_vm.md','docs/reverse_engineering/unresolved_questions.md']:
        raw=git(R.parent/'Python','show',oracle+':'+path);pins.append(dict(commit=oracle,path=path,sha256=sha(raw)))
    source=R/'tools/castle_lux_story_probe.cpp'
    result=dict(runtime='0.1.151',runtime_commit=baseline,date='2026-11-04',scope='Story boundary evidence; no new runtime behavior',
        source_checkpoint='reports/map-name-live-fresh-map-name-walking-150.ffs',source_sha256=sha((R/'reports/map-name-live-fresh-map-name-walking-150.ffs').read_bytes()),
        source_replayed=True,before_and_complete_failure_replayed=True,tampered_failure_rejected=True,
        independent_full_journals_byte_identical=True,prior_file_hashes_verified=len(files),player_saves_unchanged=4,
        reused_full_ctests=256,new_full_suite_run=False,library_sha256=parent['library_sha256'],
        tool_source_sha256=sha(source.read_bytes()),tool_git_blob=git(R,'hash-object','--path=tools/castle_lux_story_probe.cpp','tools/castle_lux_story_probe.cpp').decode().strip(),
        native_probe_executable_sha256=sha((R/'build/castle_lux_story_probe.exe').read_bytes()),source_pins=pins,
        read_only_renders=[dict(checkpoint='reports/castle-lux-'+kind+'-151.ffs',output='build/castle-lux-'+kind+'-151.png',
            sha256=sha((R/'build'/('castle-lux-'+kind+'-151.png')).read_bytes()),additional_ticks=0,visually_inspected=True) for kind in ['before','stop']],
        diagnosis='IMPLEMENTATION GAP: generic automatic actor pass flags / RNG service; no original-behavior contradiction demonstrated')
    write(R/'reports/castle-lux-boundary-validation-151.json',result)
    paths=['reports/castle-lux-before-151.ffs','reports/castle-lux-stop-151.ffs','reports/castle-lux-story-boundary-151.json',
        'reports/castle-lux-boundary-validation-151.json','reports/castle-lux-boundary-151.md']
    write(R/'reports/castle-lux-boundary-fixtures-151.json',dict(runtime='0.1.151',runtime_commit=baseline,
        previous_manifest='reports/bsc-target-fixtures-151.json',artifacts=[dict(path=p,sha256=sha((R/p).read_bytes())) for p in paths]))
    print(json.dumps({k:v for k,v in result.items() if k not in ('source_pins','read_only_renders')},indent=2))

if __name__=='__main__':main()
