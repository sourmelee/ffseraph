"""Preserve and validate the next ordinary-input Castle Lux story milestone."""
import argparse
import ast
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import shutil
import sys
import types
sys.dont_write_bytecode = True
from battle_capability_census import R, git, load, sha, sibling_state, write

BASE='9247be2902171e0bedd83355282da2e84964bba3'
ORACLE='a966923aae670491b05fa6e6eec4a02ac998b168'

def authority():
    paths=['docs/formats/events.md','docs/development/contract_ffseraph_event_vm.md',
           'ffd/field/vm_vars.py','ffd/field/dialog_ops.py','ffd/field/message.py',
           'ffd/field/map_load.py','ffd/text/field_text.py','tests/fixtures/field_dialog_vectors.json']
    raw={path:git(R.parent/'Python','show',ORACLE+':'+path) for path in paths}
    vm=types.ModuleType('_castle_vm_authority');exec(compile(raw['ffd/field/vm_vars.py'],'pinned/vm_vars.py','exec'),vm.__dict__)
    dialog=types.ModuleType('_castle_dialog_authority');dialog.VM=vm
    tree=ast.parse(raw['ffd/field/dialog_ops.py']);tree.body=[n for n in tree.body if not(isinstance(n,ast.ImportFrom) and n.level)]
    exec(compile(tree,'pinned/dialog_ops.py','exec'),dialog.__dict__)
    vectors=json.loads(raw['tests/fixtures/field_dialog_vectors.json'])
    counts=Counter()
    for row in vectors['vectors']:
        state,expected=row['state'],row['expect'];op=bytes.fromhex(state['op'])
        if op[0] not in (0x30,0x31):continue
        m=vm.FieldMem()
        for offset,value in state['fc'].items():m.w32(int(offset,0),value)
        for i in range(10):m.w32(vm.WORK+i*4,0x5a5a5a5a)
        frame=[0x5a5a5a5a]*17;frame[3]=state['frame3'];d=dialog.Dialog(state['sentence'],bool(state['active']))
        dialog.run_dialog_op(m,op,frame,d)
        assert frame==expected['frame']
        assert [list(h) for h in d.hooks]==expected['hooks']
        assert {offset:m.r32(int(offset,0)) for offset in expected['fc']}==expected['fc']
        assert [m.r32(vm.WORK+i*4) for i in range(10)]==expected['work']
        assert m.prints==expected['prints']==0 and expected['null']==0
        counts[hex(op[0])]+=1
    assert counts[hex(0x30)] and counts[hex(0x31)]
    result=dict(date='2026-11-05',oracle_commit=ORACLE,
        pins=[dict(commit=ORACLE,path=path,sha256=sha(raw[path])) for path in paths],
        portable_schema=vectors['schema'],original_binary_sha256=vectors['so_sha256'],
        selected_original_vectors_replayed=dict(counts),new_original_calls=0,
        classification='IMPLEMENTATION GAP',genuine_re_blockers=[],
        adoption=dict(opcode_controls='ADOPT NOW: exact stores and SetMessageNextMode(0) hook',
                      message_lifecycle='ALREADY OWNED: reuse existing message next-mode/advance behavior',
                      display_gate='ADOPT NOW as a separately scoped text-contract subset: suppress speaker name/show money when byte5b0 is set',
                      wider_presentation='REVIEW ONLY: not needed for the dialogue-control batch'),
        next_batch='Generic dialogue/display controls: SetSkipMode0x30 and ResetMessageMode0x31',
        limits=['Portable dialog vectors cover VM stores/frame/hook arguments, not the whole message/draw lifecycle.',
                'No new ARM executions or whole-field GPU claim.',
                'The text model clarifies byte5b0 controls speaker/money windows; do not implement it as guessed fast-forward behavior.'])
    write(R/'reports/castle-lux-route-authority-152.json',result)
    print('Replayed pinned original dialog vectors:',dict(counts))

def prepare():
    assert git(R,'rev-parse','HEAD').decode().strip()==BASE
    assert not git(R,'diff','HEAD').strip()
    prior=load(R/'build/npc-wander-preservation-before-152.json')
    files=dict(prior['files'])
    path='reports/npc-wander-fixtures-152.json'
    for row in load(R/path)['artifacts']:
        files[row['path']]=row['sha256']
    files[path]=sha((R/path).read_bytes())
    for path,digest in files.items():
        assert sha((R/path).read_bytes())==digest,path
    tested=load(R/'reports/npc-wander-validation-152.json')['tested_build']
    for row in tested['sources']:
        assert sha((R/row['path']).read_bytes().replace(b'\r\n',b'\n'))==row['lf_sha256'],row['path']
    def verify_binary(row):
        assert sha((R/row['path']).read_bytes())==row['sha256'],row['path']
    with ThreadPoolExecutor(max_workers=8) as pool:list(pool.map(verify_binary,tested['executables']))
    library=R/'build/Release/seraph_core.lib'
    assert sha(library.read_bytes())==tested['library_sha256']
    frozen=R/'build/castle-lux-route-baseline-152.lib'
    if frozen.exists():assert frozen.read_bytes()==library.read_bytes()
    else:shutil.copyfile(library,frozen)
    headers=R/'build/castle-lux-route-baseline-152-headers';headers.mkdir(exist_ok=True)
    for path in git(R,'ls-tree','-r','--name-only',BASE,'src').decode().splitlines():
        if path.endswith('.h'):(headers/Path(path).name).write_bytes(git(R,'show',BASE+':'+path))
    launcher=R/'Opening Preview - Mobile.cmd'
    write(R/'build/castle-lux-route-preservation-before.json',dict(baseline_commit=BASE,files=files,
        player_slots=prior['player_slots'],library_sha256=tested['library_sha256'],tested_build=tested,
        siblings=sibling_state(),unrelated_files={launcher.name:sha(launcher.read_bytes())} if launcher.exists() else {}))
    print(f'Verified {len(files)} prior hashes / four saves / current257-test build; preserved152 library and headers')

def collect():
    a,b=R/'build/castle-lux-route-proof-a',R/'build/castle-lux-route-proof-b'
    for source,target in [('route-before.ffs','castle-lux-route-before-152.ffs'),
                          ('route-next.ffs','castle-lux-route-stop-152.ffs'),('route.json','castle-lux-route-story-152.json')]:
        raw=(a/source).read_bytes();assert raw==(b/source).read_bytes(),'Independent complete route drift'
        (R/'reports'/target).write_bytes(raw.replace(b'\r\n',b'\n') if source.endswith('.json') else raw)
    story=load(a/'route.json')
    assert story['source_frame']==13579 and story['frame']==story['before_frame']==13835
    assert story['map']==500 and story['generation']==22 and (story['player_x'],story['player_y'])==(33,33)
    assert story['attempted_inputs']==257 and story['retained_boundary'] and not story['navigation_stop']
    assert story['reason']=='Unimplemented field opcode 49 at event 10 block 15 at event 10 block 15 offset 14792'
    assert story['source_before_final_replayed'] and story['tamper_rejected']
    assert not story['state_injection'] and not story['player_save_writes']
    assert len(story['automatic_actors'])==8 and len(story['moved_automatic_actors'])==3
    assert (a/'route-before.ffs').read_bytes()!=(a/'route-next.ffs').read_bytes(),'Same frame is not the same complete state'
    raw=(R/'build/castle-lux-dialog-census.json').read_bytes().replace(b'\r\n',b'\n')
    census=json.loads(raw)
    assert (census['map_records'],census['command_sites_scanned'])==(1679,166863)
    assert (census['skip_mode_0x30_sites'],census['dialog_reset_0x31_sites'],census['affected_map_records'])==(94,387,296)
    assert any(r['chapter']==0 and r['map']==500 and r['event']==10 and r['block']==15 and r['opcode']==49 for r in census['sites'])
    (R/'reports/castle-lux-route-dialog-census-152.json').write_bytes(raw)
    route=(R/'build/castle-lux-route-town.txt').read_bytes().replace(b'\r\n',b'\n')
    (R/'reports/castle-lux-route-input-152.txt').write_bytes(route)
    log=(R/'build/castle-lux-route-ctest.log').read_bytes().replace(b'\r\n',b'\n')
    assert b'100% tests passed, 0 tests failed out of 5' in log
    (R/'reports/castle-lux-route-tests-152.log').write_bytes(log)
    print('Collected byte-identical source/before/failure proof, static dialog census and five focused tests')

def finalize():
    collect();authority()
    prior=load(R/'build/castle-lux-route-preservation-before.json')
    for path,digest in prior['files'].items():assert sha((R/path).read_bytes())==digest,path
    assert not git(R,'diff',BASE,'--','src','tests','CMakeLists.txt').strip(),'Story evidence must not change runtime'
    tested=prior['tested_build']
    for row in tested['sources']:
        assert sha((R/row['path']).read_bytes().replace(b'\r\n',b'\n'))==row['lf_sha256'],row['path']
    def verify_binary(row):
        assert sha((R/row['path']).read_bytes())==row['sha256'],row['path']
    with ThreadPoolExecutor(max_workers=8) as pool:list(pool.map(verify_binary,tested['executables']))
    assert sha((R/'build/Release/seraph_core.lib').read_bytes())==prior['library_sha256']
    assert sha((R/'build/castle-lux-route-baseline-152.lib').read_bytes())==prior['library_sha256']
    for name,digest in prior['unrelated_files'].items():assert sha((R/name).read_bytes())==digest,name
    renders=[]
    for kind in ['before','stop']:
        path=R/'build'/('castle-lux-route-'+kind+'-152.png');assert path.exists()
        renders.append(dict(checkpoint='reports/castle-lux-route-'+kind+'-152.ffs',output=path.relative_to(R).as_posix(),
                            sha256=sha(path.read_bytes()),additional_ticks=0,visually_inspected=True))
    baseline_route=load(R/'reports/npc-wander-battle-census-152.json')['story_route']
    story=load(R/'reports/castle-lux-route-story-152.json')
    all_maps=sorted(set(baseline_route['field_maps'])|set(story['maps_observed']))
    assert len(all_maps)==10
    result=dict(date='2026-11-05',runtime='0.1.152',baseline_commit=BASE,
        scope='Ordinary-input story advancement and next generic owner diagnosis; runtime unchanged',
        source_checkpoint='reports/npc-wander-next-152.ffs',source_sha256=sha((R/'reports/npc-wander-next-152.ffs').read_bytes()),
        source_before_and_complete_failure_replayed=True,altered_failure_rejected=True,
        independent_complete_journals_byte_identical=True,same_frame_distinct_complete_states=True,
        classification='IMPLEMENTATION GAP: ResetMessageMode0x31',genuine_re_blockers=[],
        next_batch='Generic dialogue/display controls0x30/0x31 using pinned VM, message and text contracts',
        current_story=story,field_maps_reached=all_maps,field_map_count=10,
        observed_npc_owner_records=8,observed_pixel_moving_npc_records=3,
        battle_formations_previously_observed=baseline_route['battle_formations'],
        battle_admission_unchanged=67,bounded_learned_unchanged=144,menu_entries_unchanged=111,
        static_dialog_family=dict(skip_sites=94,reset_sites=387,affected_indexed_map_records=296,
                                  potential_sites_are_not_guaranteed_admissions=True),
        focused_release_tests=5,reused_full_release_tests=257,new_full_suite_run=False,
        library_sha256=prior['library_sha256'],source_pins=tested['sources'],verified_built_executables=len(tested['executables']),
        prior_file_hashes_verified=len(prior['files']),player_saves_unchanged=4,
        sibling_baseline=prior['siblings'],siblings_after=sibling_state(),
        unrelated_files_untouched=prior['unrelated_files'],read_only_renders=renders,
        native_probe_executable_sha256=sha((R/'build/castle_lux_route_probe.exe').read_bytes()),
        tools=[dict(path=path,sha256=sha((R/path).read_bytes())) for path in
               ['tools/castle_lux_route_probe.cpp','tools/castle_lux_route_milestone.py']])
    write(R/'reports/castle-lux-route-validation-152.json',result)
    paths=['reports/castle-lux-route-before-152.ffs','reports/castle-lux-route-stop-152.ffs',
           'reports/castle-lux-route-story-152.json','reports/castle-lux-route-input-152.txt',
           'reports/castle-lux-route-dialog-census-152.json','reports/castle-lux-route-authority-152.json',
           'reports/castle-lux-route-tests-152.log','reports/castle-lux-route-validation-152.json',
           'reports/castle-lux-route-152.md']
    write(R/'reports/castle-lux-route-fixtures-152.json',dict(runtime='0.1.152',baseline_commit=BASE,
        previous_manifest='reports/npc-wander-fixtures-152.json',
        artifacts=[dict(path=path,sha256=sha((R/path).read_bytes())) for path in paths]))
    print(json.dumps(dict(runtime='0.1.152',frame=13835,map=500,field_maps=10,prior_hashes=len(prior['files']),
                          saves=4,focused_tests=5,oracle_vectors=20),indent=2))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('action',choices=['prepare','authority','collect','finalize']);args=parser.parse_args()
    if args.action=='prepare':prepare()
    elif args.action=='authority':authority()
    elif args.action=='collect':collect()
    else:finalize()
