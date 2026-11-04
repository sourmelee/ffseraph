"""Freeze/recheck the contract review, without changing runtime or old evidence."""
from pathlib import Path
import argparse
import json
import sys

sys.dont_write_bytecode = True
from battle_capability_census import R, git, load, preserve, sha, sibling_state, write

BASE = '027b4f4ede74d605c1da11d41f20466b971706ff'
ORACLE = 'a966923aae670491b05fa6e6eec4a02ac998b168'
NAME = 'npc-wander-contract-review-151'


def observations(proof):
    faces = [r for r in proof['vectors'] if 0x10 <= r['command'] <= 0x13]
    assert len(faces) == 480
    assert all(r['after'][30] == 1 and r['after'][26] == 0 for r in faces)
    waits = [r for r in proof['vectors'] if r['command'] in (0xb, 0x45)]
    c = proof['synthetic_constants']
    assert all(r['after'][16] == r['before'][16] and
               r['after'][26] == c[0x42 + r['before'][16]] for r in waits)
    normal = [r for r in proof['vectors'] if r['mode'] == 0]
    assert all(r['after'][12] == (r['before'][46] if r['before'][12] in (-2, -1) else r['before'][12]) for r in normal)
    selected = []
    for r in proof['auto_dispatch']['vectors']:
        calls = r['calls']
        assert calls[0][0] == 'ACTIVE' and calls[-1] == ['MOTOR']
        commands = [v for v in calls if v[0] == 'COMMAND']
        assert len(commands) <= 1 and all(v[2] == 0 for v in commands)
        if any(v[0] == 'HIT' for v in calls):
            assert [v[0] for v in calls] == ['ACTIVE', 'PASS', 'RNG', 'COMMAND', 'HIT', 'MOTOR']
            selected.append(r)
    same_facing = [r for r in selected if r['pass_flags'] & (16 << r['facing']) and
                   next(v[1] for v in r['calls'] if v[0] == 'COMMAND') == (16 | r['facing'])]
    assert same_facing and all(r['draws'] == 1 for r in selected)
    assert any(r['pass_flags'] == 1 and r['draws'] == 1 for r in selected)
    assert all(r['draws'] == 0 for r in proof['auto_dispatch']['vectors'] if not r['pass_flags'])
    return dict(face_cases=480, face_duration=0, face_action=1,
                automatic_command_mode=0, selected_direction_traces=len(selected),
                blocked_same_facing_traces=len(same_facing),
                selected_direction_order=['active query', 'pass flags', 'one bounded RNG draw',
                                          'command', 'passive hit', 'motor'],
                wait_uses_current_frequency=True, command_restores_speed_sentinels_from_normal=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--capture-start', action='store_true')
    args = p.parse_args()
    baseline = R / 'build/npc-wander-review-start-151.json'
    if args.capture_start:
        git(R, 'merge-base', '--is-ancestor', BASE, 'HEAD')
        write(baseline, dict(head=git(R, 'rev-parse', 'HEAD').decode().strip(), siblings=sibling_state()))
        print('Recorded read-only sibling baseline for review finalization')
        return
    start = load(baseline)
    git(R, 'merge-base', '--is-ancestor', BASE, 'HEAD')
    assert not git(R, 'diff', BASE, '--', 'src', 'tests', 'CMakeLists.txt').strip(), 'Review must not change runtime/tests'
    parent = load(R / 'reports/bsc-target-validation-151.json')
    for row in parent['source_pins']:
        assert sha((R / row['path']).read_bytes()) == row['sha256'], row['path']
    assert sha((R / 'build/Release/seraph_core.lib').read_bytes()) == parent['library_sha256']
    preservation = preserve()
    files = dict(preservation['files'])
    for name in ['bsc-target-fixtures-151.json', 'castle-lux-boundary-fixtures-151.json']:
        path = 'reports/' + name
        for row in load(R / path)['artifacts']:
            assert sha((R / row['path']).read_bytes()) == row['sha256'], row['path']
            files[row['path']] = row['sha256']
        files[path] = sha((R / path).read_bytes())
    a = (R / 'build/npc-command-review-final-a-151.json').read_bytes()
    b = (R / 'build/npc-command-review-final-b-151.json').read_bytes()
    assert a == b, 'Independent original-binary capture drift'
    proof = json.loads(a)
    assert proof['cases'] == 1320 and proof['auto_dispatch']['cases'] == 1444
    assert proof['null_hits'] == proof['auto_dispatch']['null_hits'] == 0
    found = observations(proof)
    vector_path = R / 'reports/npc-command-review-arm-vectors-151.json'
    vector_path.write_bytes(a)
    log = (R / 'build/npc-wander-review-ctest-151.log').read_bytes().replace(b'\r\n', b'\n')
    assert b'100% tests passed, 0 tests failed out of 8' in log
    (R / 'reports/npc-wander-review-ctest-151.log').write_bytes(log)
    pins = []
    for path in ['docs/formats/events.md', 'docs/development/contract_ffseraph_event_vm.md',
                 'docs/reverse_engineering/unresolved_questions.md', 'docs/reverse_engineering/confidence_matrix.md',
                 'tools/arm_harness.py']:
        pins.append(dict(path=path, commit=ORACLE, sha256=sha(git(R.parent / 'Python', 'show', ORACLE + ':' + path))))
    end = sibling_state()
    # These are independently active repositories. Record external progress;
    # never reset it or replace the immutable authority with dirty inputs.
    changed_siblings = [name for name in end if end[name] != start['siblings'][name]]
    result = dict(schema='ffseraph.npc-wander-contract-review/1', date='2026-11-04', runtime='0.1.151',
                  baseline_commit=BASE, scope='Contract review and original-binary seam evidence only; no runtime batch',
                  oracle_commit=ORACLE, oracle_pins=pins, observations=found,
                  authority=dict(wander='HIGH committed decompile contract; native dispatch now additionally observed with service seams',
                                 collision='Existing native ARM 768 cases / 5376 direct calls; destination and appearance seams explicit',
                                 motor='Existing native ARM 576 flat no-wrap cases; no helper stubs',
                                 upstream_wander_npcs=370, upstream_wander_types=[2], fresh_npc_census=False),
                  implementation_gaps=[
                      'GetPassFlags candidate rectangle/type2 and unrestricted type3 mask composition',
                      'NPC candidate selector distinct from keyboard already-facing suppression',
                      'MoveCharaAuto service binding to current command parameters, collision, RNG and passive hits',
                      'Named replay compatibility for complete historical automatic-movement failure',
                      'Fresh retail NPC eligibility/capability census before claiming family-wide support'],
                  deferred_known_gaps=['Wrapped/attribute-plane movement and layer-changing motor',
                                       'State1 wait-return service', 'Field event reference type4 consumer wiring'],
                  genuine_re_blockers_for_next_flat_batch=[],
                  validation=dict(command_cases_per_capture=1320, dispatch_cases_per_capture=1444, independent_captures=2,
                                  direct_original_calls_per_capture=2764, recorded_direct_original_calls=5528,
                                  captures_byte_identical=True, original_binary_sha256=proof['binary_sha256'],
                                  vectors_sha256=sha(a), new_native_runtime_tests=False, focused_release_ctests=8,
                                  reused_full_release_ctests=256, new_full_suite_run=False,
                                  runtime_source_pins=parent['source_pins'], library_sha256=parent['library_sha256'],
                                  prior_file_hashes_verified=len(files), player_saves_unchanged=4,
                                  sibling_baseline=start['siblings'], siblings_after=end,
                                  observed_external_sibling_changes=changed_siblings),
                  next_batch=dict(name='Generic flat cardinal NPC auto-wander / GetPassFlags',
                                  expected_direct_unlock='Castle Lux actor4/pattern2 at frame13440/map600',
                                  affected_upstream_npcs=370, guaranteed_family_admissions=0,
                                  runtime_not_implemented=True),
                  tools=[dict(path=x, sha256=sha((R / x).read_bytes())) for x in
                         ['tools/review_npc_command_arm.py', 'tools/verify_npc_wander_review.py']])
    write(R / 'reports' / (NAME + '.json'), result)
    paths = ['reports/' + NAME + '.md', 'reports/' + NAME + '.json',
             'reports/npc-command-review-arm-vectors-151.json', 'reports/npc-wander-review-ctest-151.log']
    write(R / 'reports/npc-wander-review-fixtures-151.json', dict(runtime='0.1.151', baseline_commit=BASE,
          previous_manifest='reports/castle-lux-boundary-fixtures-151.json',
          artifacts=[dict(path=x, sha256=sha((R / x).read_bytes())) for x in paths]))
    print(json.dumps(dict(prior_hashes=len(files), saves=4, focused_ctests=8, command_cases=1320,
                          dispatch_cases=1444, independent_captures_identical=True,
                          observed_external_sibling_changes=changed_siblings, observations=found), indent=2))


if __name__ == '__main__':
    main()
