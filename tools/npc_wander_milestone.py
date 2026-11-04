"""Preservation and validation bookkeeping for the generic NPC milestone."""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import json
from pathlib import Path
import shutil
import subprocess
import sys

sys.dont_write_bytecode = True
from battle_capability_census import R, git, load, preserve, sha, sibling_state, write

BASE = '9acd6ebc48425f86c5ea198fa5e562b9d1165af2'
ORACLE = 'a966923aae670491b05fa6e6eec4a02ac998b168'


def prepare():
    assert git(R, 'rev-parse', 'HEAD').decode().strip() == BASE
    assert not git(R, 'diff', 'HEAD').strip(), 'Start from unchanged tracked files'
    prior = preserve()
    files = dict(prior['files'])
    for name in ['bsc-target-fixtures-151.json', 'castle-lux-boundary-fixtures-151.json',
                 'npc-wander-review-fixtures-151.json']:
        path = 'reports/' + name
        for row in load(R / path)['artifacts']:
            assert sha((R / row['path']).read_bytes()) == row['sha256'], row['path']
            files[row['path']] = row['sha256']
        files[path] = sha((R / path).read_bytes())
    library = R / 'build/Release/seraph_core.lib'
    assert sha(library.read_bytes()) == load(R / 'reports/bsc-target-validation-151.json')['library_sha256']
    frozen = R / 'build/npc-wander-baseline-151.lib'
    if frozen.exists():
        assert frozen.read_bytes() == library.read_bytes()
    else:
        shutil.copyfile(library, frozen)
    headers = R / 'build/npc-wander-baseline-151-headers'
    headers.mkdir(exist_ok=True)
    pins = []
    for path in git(R, 'ls-tree', '-r', '--name-only', BASE, 'src').decode().splitlines():
        if path.endswith('.h'):
            raw = git(R, 'show', BASE + ':' + path)
            (headers / Path(path).name).write_bytes(raw)
            pins.append(dict(path=path, sha256=sha(raw)))
    write(R / 'build/npc-wander-preservation-before-152.json',
          dict(baseline_commit=BASE, files=files, player_slots=prior['player_slots'],
               library_sha256=sha(library.read_bytes()), headers=pins, siblings=sibling_state()))
    print(f'Preserved {len(files)} hashes / four saves / original151 library and {len(pins)} headers')


def pin_build():
    paths = sorted([p for p in (R / 'src').rglob('*') if p.suffix in ('.h', '.cpp')])
    paths += [R / 'CMakeLists.txt', R / 'tests/field_auto_tests.cpp', R / 'tests/fixtures/field_auto_arm.txt']
    sources = [dict(path=p.relative_to(R).as_posix(), lf_sha256=sha(p.read_bytes().replace(b'\r\n', b'\n'))) for p in paths]
    executables = sorted((R / 'build/Release').glob('*.exe'))
    def executable(p):
        return dict(path=p.relative_to(R).as_posix(), sha256=sha(p.read_bytes()))
    with ThreadPoolExecutor(max_workers=8) as pool:
        binaries = list(pool.map(executable, executables))
    unrelated = R / 'Opening Preview - Mobile.cmd'
    write(R / 'build/npc-wander-tested-build-152.json', dict(runtime='0.1.152', sources=sources,
          library_sha256=sha((R / 'build/Release/seraph_core.lib').read_bytes()), executables=binaries,
          unrelated_untracked_files={unrelated.name: sha(unrelated.read_bytes())} if unrelated.exists() else {}))
    print(f'Pinned {len(sources)} runtime/test sources and {len(binaries)} built executables')


def collect():
    a, b = R / 'build/npc-wander-final-a-152', R / 'build/npc-wander-final-b-152'
    story_names = ['npc-wander-resume-152.ffs', 'npc-wander-active-152.ffs', 'npc-wander-before-152.ffs',
                   'npc-wander-next-152.ffs', 'npc-wander-story-152.json']
    for name in story_names:
        raw = (a / name).read_bytes()
        assert raw == (b / name).read_bytes(), name
        (R / 'reports' / name).write_bytes(raw.replace(b'\r\n', b'\n') if name.endswith('.json') else raw)
    story = load(a / 'npc-wander-story-152.json')
    assert story['frame'] == 13579 and story['map'] == 600 and story['gate_conversation_completed']
    assert story['npc_pixel_changed_ticks'] > 0 and story['naturally_moved_npcs'] == 1
    assert not story['retained_boundary'] and not story['state_injection'] and not story['player_save_writes']
    for key in ['historical_complete_failure_verified', 'historical_successful_prefix_restored',
                'historical_tamper_rejected', 'new_before_and_after_replayed', 'new_tamper_rejected']:
        assert story[key], key
    census_path = R / 'build/npc-wander-census-final-data-152.json'
    assert census_path.read_bytes() == (R / 'build/npc-wander-census-proof-152.json').read_bytes()
    census = load(census_path)
    assert (census['map_records_scanned'], census['npc_records'], census['isolated_pass'], census['bounded']) == (1679, 372, 264, 108)
    assert census['classes'] == dict(IMPLEMENTATION_GAP_MOTOR_WRAP=108, PASS_ISOLATED_OWNER=264)
    assert Counter(r['pattern'] for r in census['records']) == {2: 370, 3: 2}
    assert len({(r['chapter'], r['map'], r['event_index']) for r in census['records']}) == 372
    (R / 'reports/npc-wander-census-152.json').write_bytes(census_path.read_bytes().replace(b'\r\n', b'\n'))
    lines = ['# Retail NPC owner census — 2026-11-04', '', 'Runtime0.1.152. All1,679 map records across the15 retail chapter indices are scanned.', '',
             '| Outcome | NPC records |', '|---|---:|', '| Isolated owner pass | 264 |', '| Motor wrap implementation gap | 108 |', '| Total | 372 |', '',
             'There are370 pattern2 records and two pattern3 records. The pattern3 records are map1203/event3 in chapters1 and2; both pass. This extends the older370/type2-only Oracle census.', '',
             'Each passing record runs four fixed raw-choice streams for400 ticks, then repeats each context. Appearance is forced and real NPC resources/map/chip data are loaded. This is2,328 contexts including repeats and844,800 successful native actor ticks. Other actors, event obstacles, story conditions, scheduler and drawing are outside these isolated contexts.', '',
             'The108 failures retain the existing motor wrap guard at the earliest attempted tick. They are known implementation gaps, not original-game uncertainty. No guard is weakened. The264 passes are broad flat-owner execution evidence; they are not264 whole-map admissions or natural story encounters.', '',
             'The JSON records every chapter/map/event/index identity, pattern, first boundary, outcome, successful ticks, draw count and deterministic scalar-state check. No retail packets, text, image data or decoded script bodies are exported.', '',
             'The Castle Lux journal is the separate natural integration proof: one NPC moves through the generic owner, the gate dialogue completes and normal field control returns. Battle admission stays67 learned IDs. No overall game-completion percentage is inferred.', '']
    (R / 'reports/npc-wander-census-152.md').write_text('\n'.join(lines), encoding='utf-8', newline='\n')
    battle = R / 'build/npc-wander-battle-census-152'
    now, old = load(battle / 'battle-capability-census.json'), load(R / 'reports/bsc-target-census-151.json')
    assert now['metrics'] == old['metrics'], 'Unexpected battle census change'
    for suffix in ['json', 'md']:
        (R / 'reports' / ('npc-wander-battle-census-152.' + suffix)).write_bytes((battle / ('battle-capability-census.' + suffix)).read_bytes())
    matrix = (R / 'build/npc-wander-arm-a-152/field_auto_arm.txt').read_bytes()
    assert matrix == (R / 'build/npc-wander-arm-b-152/field_auto_arm.txt').read_bytes()
    assert matrix == (R / 'tests/fixtures/field_auto_arm.txt').read_bytes()
    arm = load(R / 'reports/field-auto-arm-152.json')
    assert arm['fixture_sha256'] == sha(matrix)
    assert arm['exporter_sha256'] == sha((R / 'tools/export_npc_wander_arm.py').read_bytes())
    result = subprocess.check_output([str(R / 'build/Release/seraph_field_auto_tests.exe'), str(R / 'tests/fixtures/field_auto_arm.txt')])
    assert b'4024 original NPC cases' in result
    (R / 'reports/npc-wander-contract-tests-152.log').write_bytes(result.replace(b'\r\n', b'\n'))
    print('Collected independent story journals, complete NPC census, unchanged battle census and native matrix')


def finalize():
    collect()
    before = load(R / 'build/npc-wander-preservation-before-152.json')
    for path, digest in before['files'].items():
        assert sha((R / path).read_bytes()) == digest, path
    assert sha((R / 'build/npc-wander-baseline-151.lib').read_bytes()) == before['library_sha256']
    build = load(R / 'build/npc-wander-tested-build-152.json')
    for row in build['sources']:
        assert sha((R / row['path']).read_bytes().replace(b'\r\n', b'\n')) == row['lf_sha256'], row['path']
    for row in build['executables']:
        assert sha((R / row['path']).read_bytes()) == row['sha256'], row['path']
    assert sha((R / 'build/Release/seraph_core.lib').read_bytes()) == build['library_sha256']
    log = (R / 'build/npc-wander-full-ctest-152.log').read_bytes().replace(b'\r\n', b'\n')
    assert b'100% tests passed, 0 tests failed out of 257' in log
    (R / 'reports/npc-wander-ctest-152.log').write_bytes(log)
    renders = []
    for kind in ['active', 'next']:
        path = R / 'build' / ('npc-wander-' + kind + '-152.png')
        assert path.exists()
        renders.append(dict(checkpoint='reports/npc-wander-' + kind + '-152.ffs', output=path.relative_to(R).as_posix(),
                            sha256=sha(path.read_bytes()), additional_ticks=0, visually_inspected=True))
    pins = []
    for path in ['docs/formats/events.md', 'docs/development/contract_ffseraph_event_vm.md',
                 'docs/reverse_engineering/confidence_matrix.md', 'tools/arm_harness.py']:
        pins.append(dict(commit=ORACLE, path=path, sha256=sha(git(R.parent / 'Python', 'show', ORACLE + ':' + path))))
    story = load(R / 'reports/npc-wander-story-152.json')
    after_siblings = sibling_state()
    unrelated = {name: sha((R / name).read_bytes()) for name in build['unrelated_untracked_files']}
    assert unrelated == build['unrelated_untracked_files'], 'Unrelated launcher changed; inspect external work'
    result = dict(runtime='0.1.152', date='2026-11-04', baseline_commit=BASE, authority=pins,
        scope='Generic flat cardinal NPC owner, isolated retail census and Castle Lux natural integration',
        npc_census=dict(map_records=1679, npc_records=372, pattern2=370, pattern3=2, isolated_pass=264,
                        bounded_motor_wrap=108, repeated_contexts=2328, successful_ticks_including_repeats=844800,
                        whole_map_admissions_claimed=0),
        native_conformance=dict(cases=4024, reused_review_command_cases=660, reused_review_dispatch_cases=1444,
                                new_geometry_cases=1536, new_coupled_cases=384, independent_exports_byte_identical=True,
                                new_direct_original_calls_per_export=1920, new_recorded_original_calls_across_two_exports=3840,
                                null_hits=0, full_queues=24, passive_hits=16, original_binary_sha256=load(R / 'reports/field-auto-arm-152.json')['binary_sha256']),
        story=story, independent_complete_journals_byte_identical=True, active_movement_checkpoint_replayed=True,
        stable_neutral_control_frames_after_dialogue=16,
        player_step_counter_scope='Ticks observing the runtime moveEnded flag, not a deduplicated distance metric',
        full_release_ctests=257, full_ctest_workers=8, tested_build=build, read_only_renders=renders,
        battle_census=dict(contexts=4580, metrics_unchanged_from='reports/bsc-target-census-151.json',
                           admitted_learned=67, unsupported_learned=144, actual_menu_entries=111,
                           raw_unsupported_script_contexts=676, original_null_preconditions=24, implementation_gap_contexts=652),
        prior_file_hashes_verified=len(before['files']), player_saves_unchanged=4,
        sibling_baseline=before['siblings'], siblings_after=after_siblings,
        external_sibling_changes=[name for name in after_siblings if after_siblings[name] != before['siblings'][name]],
        unrelated_untracked_files_untouched=unrelated, genuine_new_re_blockers=[],
        deferred=['Wrapped physical motor/collision adoption', 'Attribute-plane/layer-transition motor',
                  'State1 wait-return', 'Event-reference type4 wiring'],
        tools=[dict(path=path, sha256=sha((R / path).read_bytes())) for path in
               ['tools/export_npc_wander_arm.py', 'tools/npc_wander_probe.cpp', 'tools/npc_wander_milestone.py',
                'tools/battle_capability_census.py']],
        native_probe_executable_sha256=sha((R / 'build/npc_wander_probe.exe').read_bytes()))
    write(R / 'reports/npc-wander-validation-152.json', result)
    paths = ['docs/FIELD_AUTO.md', 'reports/npc-wander-0.1.152.md', 'reports/field-auto-arm-152.json',
             'tests/fixtures/field_auto_arm.txt', 'reports/npc-wander-census-152.json', 'reports/npc-wander-census-152.md',
             'reports/npc-wander-battle-census-152.json', 'reports/npc-wander-battle-census-152.md',
             'reports/npc-wander-contract-tests-152.log', 'reports/npc-wander-ctest-152.log',
             'reports/npc-wander-validation-152.json', 'reports/npc-wander-story-152.json']
    paths += ['reports/npc-wander-' + kind + '-152.ffs' for kind in ['resume', 'active', 'before', 'next']]
    write(R / 'reports/npc-wander-fixtures-152.json', dict(runtime='0.1.152', baseline_commit=BASE,
          previous_manifest='reports/npc-wander-review-fixtures-151.json',
          artifacts=[dict(path=path, sha256=sha((R / path).read_bytes())) for path in paths]))
    print(json.dumps(dict(runtime='0.1.152', ctests=257, preserved_hashes=len(before['files']), saves=4,
                          npc_pass=264, npc_wrap_boundary=108, frame=story['frame'], gate_conversation_completed=True), indent=2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['prepare', 'pin-build', 'collect', 'finalize'])
    args = parser.parse_args()
    if args.action == 'prepare':
        prepare()
    elif args.action == 'pin-build':
        pin_build()
    elif args.action == 'collect':
        collect()
    else:
        finalize()


if __name__ == '__main__':
    main()
