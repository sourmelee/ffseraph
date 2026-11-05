"""Collect and seal the frequency-family milestone without rewriting old proof.

The pre-edit preservation file retains its historical 'actor-alpha' filename.
That label was corrected by the named original calls, not by renaming evidence.
"""
import argparse
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
import sys
sys.dont_write_bytecode = True
from battle_capability_census import R, git, load, sha, sibling_state, write

BASE = '579a011407f40850a1a778442d29f40b02146d1d'
ORACLE = '10d02645de06db1880a7a95488c8aeeff42ece88'


def copy(source, target):
    raw = (R / source).read_bytes()
    if not target.endswith('.ffs'):
        raw = raw.replace(b'\r\n', b'\n')
    (R / target).write_bytes(raw)


def identity(row):
    return {k: row[k] for k in ['chapter', 'map', 'event', 'block', 'payload_offset']}


def category(reason):
    if reason == 'Jump destination needs native moving/turning queue evaluation':
        return 'queued-jump-destination-evaluation'
    if reason.startswith(('Actor queue command 12 ', 'Actor queue command 13 ')):
        return 'actor-fade-action-0x0c-0x0d'
    if reason.startswith('Actor queue command 26 '):
        return 'actor-direction-command-0x1a'
    if reason.startswith('Actor queue command 6 '):
        return 'actor-diagonal-movement-0x06'
    raise AssertionError('Unclassified projection boundary: ' + reason)


def collect():
    a, b = R / 'build/actor-frequency-route-a-155', R / 'build/actor-frequency-route-b-155'
    for name in ['route-before.ffs', 'route-next.ffs', 'route.json']:
        assert (a / name).read_bytes() == (b / name).read_bytes(), name
    story = load(a / 'route.json')
    assert (story['frame'], story['map'], story['generation'], story['attempted_inputs']) == (15181, 500, 22, 309)
    assert story['field_control_restored'] and not story['retained_boundary']
    assert not story['reason'] and not story['navigation_stop']
    assert story['source_before_final_replayed'] and story['tamper_rejected']
    assert story['compatibility_profile_markers'] == 2
    assert not story['state_injection'] and not story['player_save_writes']
    assert [m['id'] for m in story['messages_observed']] == list(range(156, 164))
    copy('build/actor-frequency-route-a-155/route-next.ffs', 'reports/actor-frequency-arrival-155.ffs')
    copy('build/actor-frequency-route-a-155/route.json', 'reports/actor-frequency-story-155.json')
    for kind in ['active', 'control']:
        d = load(R / f'build/actor-frequency-{kind}-155/route.json')
        assert d['source_before_final_replayed'] and d['tamper_rejected'] and not d['retained_boundary']
        assert not d['navigation_stop'] and not d['state_injection'] and not d['player_save_writes']
        assert d['compatibility_profile_markers'] == 2
        if kind == 'active':
            assert d['frame'] == 14873 and d['attempted_inputs'] == 1
        else:
            assert d['field_control_restored'] and (d['player_x'], d['player_y']) == (33, 31)
        copy(f'build/actor-frequency-{kind}-155/route-next.ffs', f'reports/actor-frequency-{kind}-155.ffs')
        copy(f'build/actor-frequency-{kind}-155/route.json', f'reports/actor-frequency-{kind}-155.json')
    for kind in ['route', 'active', 'control']:
        copy(f'build/actor-frequency-{kind}-input-155.txt', f'reports/actor-frequency-{kind}-input-155.txt')

    census = load(R / 'build/actor-frequency-census-155.json')
    old = load(R / 'build/actor-frequency-baseline-census-154.json')
    assert (census['map_records'], census['command_sites_scanned'], census['property_pass_sites'],
            census['property_contexts'], census['property_pass_contexts'], census['frequency_occurrences'],
            census['affected_map_records']) == (1679, 166863, 317, 3170, 3170, 617, 73)
    assert old['property_pass_sites'] == old['property_pass_contexts'] == 0
    assert old['full_projection_outcomes'] == {'implementation-or-projection-boundary': 317}
    assert (R / 'build/actor-frequency-census-155.json').read_bytes() == (R / 'build/actor-frequency-census-repeat-155.json').read_bytes()
    old_by_id = {tuple(identity(s).values()): s for s in old['sites']}
    unlocked, bounded = [], []
    for row in census['sites']:
        previous = old_by_id[tuple(identity(row).values())]
        assert previous['full_projection_status'] == 'implementation-or-projection-boundary'
        if row['full_projection_status'] == 'completed-prescribed-queue':
            unlocked.append(identity(row))
        else:
            bounded.append(dict(**identity(row), capability=category(row['full_projection_reason']),
                                classification='IMPLEMENTATION GAP', reason=row['full_projection_reason']))
    assert len(unlocked) == 231 and len(bounded) == 86
    groups = dict(Counter(s['capability'] for s in bounded))
    write(R / 'reports/actor-frequency-delta-155.json', dict(
        scope='Frequency-bearing retail queues only; isolated properties and prescribed full-queue projections, not actual-map admissions',
        before_runtime='0.1.154', after_runtime='0.1.155', before_property_pass_sites=0, after_property_pass_sites=317,
        before_completed_prescribed_queues=0, after_completed_prescribed_queues=231,
        newly_completed_prescribed_queues=unlocked, remaining_boundaries=bounded, remaining_capability_counts=groups,
        learned_battle_admission_delta=0, whole_scene_admissions_claimed=0, genuine_re_blockers=[]))
    lines = ['# Frequency-bearing queue census — 0.1.155', '',
             'Scanned all 1,679 indexed map records and 166,863 field command sites.',
             'The selected family occurs 617 times in 317 queues across 73 indexed map records.', '',
             '| Scope | 0.1.154 | 0.1.155 |', '|---|---:|---:|',
             '| Passing isolated frequency subsequences | 0 | 317 |',
             '| Passing isolated contexts | 0 | 3,170 |',
             '| Completed prescribed full queues | 0 | 231 |',
             '| Remaining full-queue boundaries | 317 | 86 |', '',
             'Full queues retain their literal command bytes, frequency argument and flags,',
             'with the target remapped to one synthetic actor on a prescribed flat, noncollidable',
             '64×64 map. These results do not admit whole retail scenes or maps.', '',
             '| Earliest remaining capability | Queue sites | Classification |', '|---|---:|---|']
    lines += [f'| {name} | {count} | IMPLEMENTATION GAP |' for name, count in groups.items()]
    lines += ['', 'The machine-readable census retains every selected site and its first boundary.',
              'The delta lists all 231 newly completed projection IDs and all 86 remaining IDs.',
              'No packet bytes, script text or retail resources are committed.', '',
              'Continue the live Lux route next: the arrival scene now ends with playable field',
              'control. The residual family counts are restricted to frequency-bearing queues;',
              'they are not a census of every remaining field command. No RE blocker is demonstrated.', '']
    (R / 'reports/actor-frequency-census-155.md').write_text('\n'.join(lines), encoding='utf-8', newline='\n')
    copy('build/actor-frequency-census-155.json', 'reports/actor-frequency-census-155.json')
    copy('build/actor-frequency-baseline-census-154.json', 'reports/actor-frequency-baseline-census-154.json')

    battle = load(R / 'build/actor-frequency-battle-census-155/battle-capability-census.json')
    baseline = load(R / 'reports/npc-wander-battle-census-152.json')
    assert battle['metrics'] == baseline['metrics']
    for family in ['magic', 'commands', 'scripts']:
        assert battle[family] == baseline[family], family
    write(R / 'reports/actor-frequency-battle-census-155.json', dict(runtime='0.1.155', date='2026-11-05',
        baseline='reports/npc-wander-battle-census-152.json', baseline_sha256=sha((R / 'reports/npc-wander-battle-census-152.json').read_bytes()),
        result='All magic/command/script outcomes and metrics identical to the retained baseline',
        full_rerun='build/actor-frequency-battle-census-155/battle-capability-census.json',
        full_rerun_sha256=sha((R / 'build/actor-frequency-battle-census-155/battle-capability-census.json').read_bytes()),
        metrics=battle['metrics'], probe_build=battle['probe_build'], preservation=battle['preservation']))
    copy('build/actor-frequency-contract-tests-155.log', 'reports/actor-frequency-contract-tests-155.log')
    print('Collected deterministic story/corpus proof; 317 properties and 231 prescribed full queues pass')


def finalize():
    collect()
    prior = load(R / 'build/actor-alpha-preservation-before-155.json')
    assert prior['baseline_commit'] == BASE
    for path, digest in prior['files'].items():
        assert sha((R / path).read_bytes()) == digest, path
    for item in prior['player_slots']:
        assert sha((R / item['path']).read_bytes()) == sha((R / item['snapshot']).read_bytes()) == item['sha256']
    for path, digest in prior['unrelated_files'].items():
        assert sha((R / path).read_bytes()) == digest, path
    assert sha((R / 'build/actor-alpha-baseline-154.lib').read_bytes()) == prior['tested_build']['library_sha256']
    headers = [p for p in git(R, 'ls-tree', '-r', '--name-only', BASE, 'src').decode().splitlines() if p.endswith('.h')]
    def header(path):
        assert (R / 'build/actor-alpha-baseline-154-headers' / path.rsplit('/', 1)[-1]).read_bytes() == git(R, 'show', BASE + ':' + path), path
    with ThreadPoolExecutor(max_workers=8) as pool:
        list(pool.map(header, headers))
    log = (R / 'build/actor-frequency-full-ctest-155.log').read_bytes()
    assert b'100% tests passed, 0 tests failed out of 260' in log, 'Complete Release suite has not passed'
    copy('build/actor-frequency-full-ctest-155.log', 'reports/actor-frequency-ctest-155.log')
    sources = sorted([p for folder in ['src', 'tests'] for p in (R / folder).rglob('*') if p.suffix in ['.cpp', '.h']] + [R / 'CMakeLists.txt'])
    def binary(p):
        return dict(path=p.relative_to(R).as_posix(), sha256=sha(p.read_bytes()))
    with ThreadPoolExecutor(max_workers=8) as pool:
        executables = list(pool.map(binary, sorted((R / 'build/Release').glob('*.exe'))))
    tested = dict(runtime='0.1.155', library_sha256=sha((R / 'build/Release/seraph_core.lib').read_bytes()),
        sources=[dict(path=p.relative_to(R).as_posix(), lf_sha256=sha(p.read_bytes().replace(b'\r\n', b'\n'))) for p in sources], executables=executables)
    battle = load(R / 'reports/actor-frequency-battle-census-155.json')
    assert battle['probe_build']['library_sha256'] == tested['library_sha256']
    authority = load(R / 'reports/actor-frequency-authority-155.json')
    assert authority['oracle_head'] == ORACLE and authority['fixture_sha256'] == sha((R / 'tests/fixtures/actor_frequency_arm_155.txt').read_bytes())
    renders = []
    for kind in ['active', 'arrival', 'menu']:
        path = R / 'build' / f'actor-frequency-{kind}-155.png'
        assert path.exists()
        renders.append(dict(checkpoint=f'reports/actor-frequency-{"arrival" if kind == "menu" else kind}-155.ffs',
            output=path.relative_to(R).as_posix(), sha256=sha(path.read_bytes()), additional_ticks=60 if kind == 'menu' else 0,
            field_menu_request=kind == 'menu', visually_inspected=True))
    menu_state = (R / 'build/actor-frequency-menu-state-155.txt').read_bytes()
    assert b'frame=15241 map=500 generation=22 game_mode=3' in menu_state
    mobile_log = (R / 'build/actor-frequency-mobile-save-check-155.log').read_bytes()
    assert b'frame=8270 map=1 generation=15' in mobile_log
    copy('build/actor-frequency-mobile-save-check-155.log', 'reports/actor-frequency-mobile-save-check-155.log')
    siblings = sibling_state()
    assert siblings == prior['siblings'], 'Read-only sibling changed; inspect before sealing'
    result = dict(runtime='0.1.155', date='2026-11-05', baseline_commit=BASE, full_release_ctests=260, ctest_workers=4,
        tested_build=tested, scope='Generic actor frequency0x20..0x24; explicit historical replay epoch; natural Lux arrival completion',
        conformance=dict(original_full_actor_cases=1600, original_queue_cases=128, original_scalar_cases=125,
            label_cross_checks=9, recorded_top_level_original_calls_per_export=1871, deterministic_export_pair_calls=3742,
            prior_audit_calls=30, independent_native_exports_byte_identical=True, native_helper_null_hits=0),
        corpus=dict(indexed_maps=1679, field_command_sites=166863, frequency_queue_sites=317, frequency_occurrences=617,
            property_contexts=3170, property_pass_contexts=3170, affected_indexed_map_records=73,
            before_prescribed_full_queue_passes=0, after_prescribed_full_queue_passes=231, remaining_prescribed_boundaries=86,
            independent_censuses_byte_identical=True, whole_scene_admissions_claimed=0),
        source='reports/field-flash-stop-154.ffs', source_sha256=sha((R / 'reports/field-flash-stop-154.ffs').read_bytes()),
        archived_complete_failure_verified_before_prefix_reconstruction=True, altered_archived_and_new_fingerprints_rejected=True,
        independent_complete_journals_byte_identical=True, story=load(R / 'reports/actor-frequency-story-155.json'),
        field_control_specimen=load(R / 'reports/actor-frequency-control-155.json'), read_only_renders=renders,
        menu_capture=dict(request_input_kind=9, request_tick=0, additional_ticks=60, final_frame=15241,
            state_report_sha256=sha(menu_state), existing_menu_visually_verified=True, player_save_writes=False),
        current_mobile_save_replay=dict(slot=1, source_sha256=prior['player_slots'][0]['sha256'], asset_root='../Android/proper_obb_mobile',
            frame=8270, map=1, generation=15, additional_ticks=0, log_sha256=sha(mobile_log), player_save_writes=False),
        replay_compatibility=dict(input_kind=12, zero_game_ticks=True, prefix_profile=1, continuation_profile=0,
            generated_only_after_strict_archived_checksum_verification=True, gameplay_state_injection=False, fingerprints_weakened=False),
        native_probe=dict(path='build/actor_frequency_probe_155.exe', sha256=sha((R / 'build/actor_frequency_probe_155.exe').read_bytes()), library_sha256=tested['library_sha256']),
        metrics=dict(admitted_learned=67, unsupported_learned=144, actual_menu_entries=111, full_battle_contexts_rerun=4580,
            raw_unsupported_script_contexts=676, original_null_preconditions=24, actual_implementation_gap_contexts=652,
            new_capability_families=1, field_maps_reached=10, natural_battle_formations=[1, 2, 5, 150], new_natural_battles=0,
            existing_field_menu_opened_after_arrival=True, new_menu_progression_save_owners=0, genuine_re_blockers_demonstrated=0),
        next_milestone=dict(task='Continue playable Lux story, menu/progression integration and next retail map transition',
            rationale='Arrival is unblocked; select the next capability from the next observed route failure, not the largest residual count'),
        preservation=dict(baseline_file_hashes=len(prior['files']), unchanged_baseline_hashes=len(prior['files']),
            real_player_slots=4, unchanged_player_slots=4, milestone_player_slot_writes=0, player_slots=prior['player_slots'],
            previous_external_save_observation='reports/field-flash-player-save-observation-154.json', historical_library_unchanged=True,
            historical_library_sha256=prior['tested_build']['library_sha256'], historical_headers_verified=len(headers),
            sibling_baseline=prior['siblings'], siblings_after=siblings, unrelated_files_untouched=prior['unrelated_files']),
        genuine_re_blockers=[], presentation_limit='Existing scoped PC renderer; frequency preserves alpha; no whole-field GPU parity claim',
        tools=[dict(path=p, lf_sha256=sha((R / p).read_bytes().replace(b'\r\n', b'\n'))) for p in
            ['tools/actor_frequency_contract.py', 'tools/actor_frequency_milestone.py', 'tools/castle_lux_route_probe.cpp', 'tools/battle_capability_census.py']])
    write(R / 'reports/actor-frequency-validation-155.json', result)
    paths = ['docs/ACTOR_FREQUENCY.md', 'tests/fixtures/actor_frequency_arm_155.txt']
    paths += sorted(p.relative_to(R).as_posix() for p in (R / 'reports').glob('actor-frequency-*-155.*') if p.name != 'actor-frequency-fixtures-155.json')
    paths += ['reports/actor-frequency-baseline-census-154.json']
    write(R / 'reports/actor-frequency-fixtures-155.json', dict(runtime='0.1.155', baseline_commit=BASE,
        previous_manifest='reports/field-flash-fixtures-154.json', artifacts=[dict(path=p, sha256=sha((R / p).read_bytes())) for p in paths]))
    print(f'Sealed260 tests /317 property sequences /231 queue projections /{len(prior["files"])} unchanged hashes /four unchanged saves')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['collect', 'finalize'])
    globals()[parser.parse_args().action]()
