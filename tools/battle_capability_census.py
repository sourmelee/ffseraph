"""Coverage census; immutable Oracle decoders + unchanged Seraph diagnostic probes.

Run with the configured build Python. No retail packets, names/descriptions from
boot tables, binary images, or expected outputs are exported. English ability
labels come from the existing metadata-only survey. Does not change admission.
"""
from pathlib import Path
import argparse
import ast
from collections import Counter, defaultdict
from datetime import date
import hashlib
import json
import os
import re
import struct
import subprocess
import sys
import types
from concurrent.futures import ThreadPoolExecutor

R = Path(__file__).resolve().parents[1]
ORACLE = 'f2b061fcabb7b15fe212040406983e415ed1e5f7'
SERAPH = '136285d6b87239b1cb78cb08eed0616bee9773d7'

def git(repo, *args):
    return subprocess.check_output(['git', '--no-optional-locks', '-c', 'core.safecrlf=false', '-C', str(repo), *args])

def sha(raw):
    return hashlib.sha256(raw).hexdigest()

def load(path):
    return json.loads(path.read_bytes())

def write(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=True) + '\n', encoding='utf-8', newline='\n')

def sibling_state():
    result = {}
    for folder in ('Python', 'Engine'):
        repo = R.parent / folder
        dirty = git(repo, 'status', '--porcelain').decode().splitlines()
        result[folder] = dict(head=git(repo, 'rev-parse', 'HEAD').decode().strip(),
            status=dirty, diff_sha256=sha(git(repo, 'diff', '--binary', 'HEAD')),
            untracked={p: sha((repo / p).read_bytes()) for p in
                       git(repo, 'ls-files', '--others', '--exclude-standard').decode().splitlines()
                       if (repo / p).is_file()})
    return result

def preserve(player_observation=None):
    prior = load(R / 'reports/map-name-preservation-150.json')
    manifests = prior['manifests'] + [dict(path='reports/map-name-fixtures.json', sha256=sha((R / 'reports/map-name-fixtures.json').read_bytes()))]
    files = {}
    for row in manifests:
        assert sha((R / row['path']).read_bytes()) == row['sha256'], row['path']
        files[row['path']] = row['sha256']
        for a in load(R / row['path'])['artifacts']:
            assert a['path'] not in files or files[a['path']] == a['sha256']
            files[a['path']] = a['sha256']
    player_slots=[dict(a) for a in prior['player_slots']]
    updates=[]
    if player_observation is not None:
        assert player_observation['schema']=='ffseraph.external-player-save-observation/1'
        entries=player_observation['entries'];assert len({e['path'] for e in entries})==len(entries)
        old={a['path']:a for a in player_slots}
        for e in entries:
            assert e['path'] in old and e['original_sha256']==old[e['path']]['sha256'], 'Only an explicitly observed real player slot can differ'
            snapshot=(R/e['snapshot']).resolve();assert snapshot.is_relative_to((R/'build').resolve())
            assert sha(snapshot.read_bytes())==e['observed_sha256'], 'External save snapshot differs'
            old[e['path']]['sha256']=e['observed_sha256']
            if 'bytes' in old[e['path']]:old[e['path']]['bytes']=(R/e['path']).stat().st_size
            updates.append(e)
    for a in player_slots:
        files[a['path']] = a['sha256']
    for a in prior['historical_controls_authority']['frozen_fixtures'] + prior['historical_controls_authority']['models']:
        files[a['path']] = a['sha256']
    for folder, digest in prior['historical_controls_authority']['import_manifests'].items():
        files['build/' + folder + '/manifest.json'] = digest
    def verify_file(row):
        path,digest=row
        assert sha((R/path).read_bytes())==digest,path
    with ThreadPoolExecutor(max_workers=8) as pool:
        list(pool.map(verify_file,files.items()))
    result=dict(files=files, manifests=len(manifests), player_slots=player_slots, siblings=sibling_state())
    if player_observation is not None:result['player_save_updates']=updates
    return result

def observe_current_inputs():
    """Compare current files with themselves across an observation, independently of old hashes."""
    slots = {}
    for folder in ('build/Release/saves', 'build/portable-launcher/saves'):
        for path in sorted((R / folder).glob('*')):
            if path.is_file() and path.suffix in ('.ffs', '.ffsave', '.ffsuspend'):
                slots[path.relative_to(R).as_posix()] = sha(path.read_bytes())
    return dict(files=slots, player_slots=slots, manifests=0, siblings=sibling_state(),
                seraph_head=git(R, 'rev-parse', 'HEAD').decode().strip(),
                tracked_diff=sha(git(R, 'diff', '--binary', 'HEAD')))

def pinned_decoders():
    env, pins = {}, []
    for path in ('ffd/bsc/container.py', 'ffd/bsc/opcodes.py', 'ffd/bsc/disasm.py'):
        raw = git(R.parent / 'Python', 'show', ORACLE + ':' + path)
        pins.append(dict(commit=ORACLE, path=path, git_blob=git(R.parent / 'Python', 'rev-parse', ORACLE + ':' + path).decode().strip(), sha256=sha(raw)))
        tree = ast.parse(raw)
        tree.body = [n for n in tree.body if not isinstance(n, ast.ImportFrom) or n.level == 0]
        name = '_capability_pinned_' + Path(path).stem
        module = types.ModuleType(name)
        module.__dict__.update(env)
        module.__name__ = name
        sys.modules[name] = module
        exec(compile(tree, path, 'exec'), module.__dict__)
        env.update(module.__dict__)
    return env, pins

def table(boot, header, width):
    p = struct.unpack_from('<I', boot, header)[0]
    n = struct.unpack_from('>H', boot, p)[0]
    p += 2
    rows = []
    for _ in range(n):
        for _ in range(2):
            p += 1 + boot[p]
        rows.append(boot[p:p + width])
        p += width
    return rows

def semantic_class(m):
    cat, hp, script = m['category'], m['hp_mode'], m['script']
    if script:
        return 'scripted-action-owner'
    if cat in (10, 11):
        return 'sustained-song-dance-field-parameters'
    if hp == 4:
        return 'elemental-resistance-status'
    if hp == 5:
        return 'battlefield-element'
    if m['special']:
        return 'special-death-or-result-flow'
    if m['status_mode'] or m['timed_status']:
        return 'status-application-family'
    if hp:
        return 'direct-resolution-family-integration'
    return 'ambiguous-needs-inspection'

def boundary_class(p):
    r = p['reason'].split(': ', 1)[-1]
    if p['status']=='original-null-precondition':
        return 'original-null-precondition'
    if p['status'] == 'scene-dependency':
        return 'scene-dependency-unmeasured'
    if p['status'] == 'context-error':
        return 'diagnostic-context-error'
    if p['status'] == 'yielded-needs-scene':
        return 'scheduler-continuation-unmeasured'
    if p['status'] in ('returned-in-context', 'absent-hook'):
        return p['status']
    for text, label in [('SetTarget', 'target-selection'), ('default target selection', 'target-selection'), ('actor flag', 'actor-status-flags'),
        ('flag bank', 'actor-status-flags'), ('condition', 'status-or-battle-condition'),
        ('BSC_GetValue', 'actor-or-external-parameters'), ('BSC_SetValue', 'actor-or-external-parameters'),
        ('Actor parameter', 'actor-or-external-parameters'),
        ('parameter', 'actor-or-external-parameters'), ('value type', 'actor-or-external-parameters'),
        ('SetAction', 'command-child-action'), ('ATTACK', 'bsc-attack-suboperation'),
        ('attack', 'bsc-attack-suboperation'), ('Attack', 'bsc-attack-suboperation'),
        ('opcode', 'bsc-service-or-opcode'), ('Opcode', 'bsc-service-or-opcode')]:
        if text in r:
            return label
    return 'other-native-boundary'

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=R / 'reports')
    parser.add_argument('--work', type=Path, default=R / 'build/battle-capability-census')
    parser.add_argument('--no-build', action='store_true')
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--implementation', action='store_true', help='Measure a historical reviewed implementation')
    mode.add_argument('--observe-current', action='store_true', help='Measure the current Release build without changing admission or frozen evidence')
    parser.add_argument('--implementation-runtime', choices=['0.1.151', '0.1.152', '0.1.153', '0.1.154', '0.1.155', '0.1.156', '0.1.157', '0.1.158', '0.1.159', '0.1.160', '0.1.161', '0.1.162', '0.1.163', '0.1.164', '0.1.165', '0.1.166', '0.1.167', '0.1.168', '0.1.169', '0.1.170', '0.1.171', '0.1.172', '0.1.173', '0.1.174', '0.1.175', '0.1.177', '0.1.178', '0.1.180', '0.1.181', '0.1.183'], default='0.1.151', help='Explicit reviewed runtime; historical reproduction defaults to 0.1.151')
    parser.add_argument('--implementation-date', default='2026-11-04', help='Recorded milestone date; preserve the historical default for reproduction')
    parser.add_argument('--player-save-observation', type=Path, help='Explicit original/current hashes and retained snapshot for an externally updated real save; historical defaults stay strict')
    parser.add_argument('--expected-seraph-head', default='7b3b382969978880ea30f5435aba0a69d947686f', help='Explicit reviewed implementation HEAD, including committed milestone reproduction')
    args = parser.parse_args()
    native_implementation = args.implementation or args.observe_current
    reviewed_admissions = {96} if args.implementation and args.implementation_runtime == '0.1.183' else set()
    if args.observe_current:
        build = (R / 'build').resolve()
        if not all(p.resolve().is_relative_to(build) for p in (args.output, args.work)):
            parser.error('current observation requires output and scratch paths under build/')
        if args.work.resolve() == build / 'battle-capability-census':
            parser.error('choose a new --work path for current observation')
        if (args.output / 'battle-capability-census.json').exists():
            parser.error('choose a new --output path for current observation')
    args.output.mkdir(parents=True, exist_ok=True)
    args.work.mkdir(parents=True, exist_ok=True)
    implementation_head=git(R,'rev-parse','HEAD').decode().strip()
    runtime = args.implementation_runtime if args.implementation else '0.1.150'
    if args.observe_current:
        assert implementation_head == args.expected_seraph_head, 'Supply the reviewed FFSeraph HEAD'
        assert not git(R, 'diff', 'HEAD', '--', 'src').strip(), 'Commit the engine sources before observing'
        runtime = re.search(r'checkpointRuntime="([^"]+)"', (R/'src/story_save.h').read_text())[1]
    elif args.implementation:
        assert args.output.resolve() != (R/'reports').resolve(), 'Never overwrite frozen census evidence'
        assert implementation_head==args.expected_seraph_head, 'Review implementation baseline'
        assert 'checkpointRuntime="'+args.implementation_runtime+'"' in (R/'src/story_save.h').read_text()
    else:
        assert implementation_head == SERAPH, 'Review baseline before using a new HEAD'
        assert git(R.parent / 'Python', 'rev-parse', 'HEAD').decode().strip() == ORACLE
    # Refuse runtime changes or an unrelated library. New tooling/docs need no
    # gameplay version bump, and do not regenerate old reports or CTest outputs.
    if not native_implementation:
        assert not git(R, 'diff', 'HEAD', '--', 'src', 'CMakeLists.txt', 'tests').strip()
    print('Verifying preserved evidence and sibling state',flush=True)
    player_observation=load(args.player_save_observation) if args.player_save_observation else None
    assert player_observation is None or args.implementation, 'External observations require an explicit implementation run'
    baseline = observe_current_inputs() if args.observe_current else preserve(player_observation)
    print('Preservation verified; decoding complete retail corpus',flush=True)
    boot = (R.parent / 'Android/proper_obb/boot_data.dat').read_bytes()
    data = (R.parent / 'Android/proper_obb/bsc.dat').read_bytes()
    assert sha(boot) == '000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d'
    assert sha(data) == '2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1'
    env, pins = pinned_decoders()
    bsc = env['parse_bsc'](data)
    survey = load(R / 'reports/map-name-broader-survey-150.json')
    learned = {row['id']: row for row in survey['spells']}
    spells, scripts, requests = [], [], []
    implemented_opcodes = {int(s, 0) for s in re.findall(r'case\s+(0x[0-9a-fA-F]+|[0-9]+)\s*:', (R / 'src/battle_script.cpp').read_text())}
    for ident, raw in enumerate(table(boot, 8, 54)):
        u16 = lambda p: struct.unpack_from('>H', raw, p)[0]
        row = dict(id=ident, name=learned.get(ident, {}).get('name', 'magic-' + str(ident)),
            learned_survey=ident in learned, category=raw[0], hp_mode=raw[15], damage_mode=raw[16],
            formula=raw[18], special=raw[27], script=u16(28), timed_status=struct.unpack_from('>I', raw, 22)[0],
            status_mode=raw[32], status_mask=u16(33), base_cost=raw[7])
        # Native table fields, not source offsets, are used for classification.
        if ident in learned:
            for key in ('category', 'hp_mode', 'damage_mode', 'formula', 'script'):
                assert row[key] == learned[ident][key], (ident, key)
        row['capability'] = semantic_class(row)
        spells.append(row)
        requests.append(f'spell -1 {ident} 1 0')
        if ident not in learned:
            requests.append(f'spell -1 {ident} 2 0')
    for bank in range(len(bsc.bank_offsets)):
        for record in bsc.distinct_records(bank):
            rec, entries, decoded = env['disassemble_script'](bsc, bank, record.script_id)
            opcounts = Counter(i.name for i in decoded.values())
            attacks = Counter(str(i.args['sub']) for i in decoded.values() if i.op == 0x6e)
            row = dict(bank=bank, id=record.script_id, aliases=list(record.shared_ids),
                record_sha256=sha(data[rec.offset:rec.end]), entries=entries,
                reachable_instructions=len(decoded), operations=dict(sorted(opcounts.items())), attack_modes=dict(attacks),
                command_references=[], magic_references=[])
            row['static_unimplemented_opcodes'] = [dict(opcode=op, operations=sorted({i.name for i in decoded.values() if i.op==op}))
                for op in sorted({i.op for i in decoded.values()} - implemented_opcodes)]
            row['target_modes'] = sorted({i.args['mode'] for i in decoded.values() if i.op==0x0a})
            row['capability_dependencies'] = []
            for present, label in [(row['target_modes'], 'generic-bsc-target-owner'),
                (row['static_unimplemented_opcodes'], 'unimplemented-vm-services'),
                (attacks, 'generic-bsc-attack-owner'),
                (opcounts.keys() & {'ACTION','ACTION_RANDOM'}, 'nested-command-action-owner'),
                (opcounts.keys() & {'TARGET_SAVE','TARGET_LOAD'}, 'saved-target-owner'),
                (opcounts.keys() & {'PAL_FX','PAL_FADE','FADE','ACTOR_ORDER'}, 'palette-fade-order-owner'),
                (opcounts.keys() & {'ENEMY_MODEL','JOIN_PARTY'}, 'roster-model-transform-owner')]:
                if present:
                    row['capability_dependencies'].append(label)
            # IDs/operation categories/PCs are evidence; retail packet bytes and
            # complete decoded instruction streams stay private in the assets.
            for i in decoded.values():
                if i.op in (0x68, 0x64, 0x6e, 0x0a, 0x65) or i.name in ('JOIN_PARTY', 'ENEMY_MODEL'):
                    row.setdefault('dependency_sites', []).append(dict(pc=i.pc, operation=i.name,
                        **{k: v for k, v in i.args.items() if k in ('mode', 'type', 'id', 'command', 'sub', 'magic')}))
            scripts.append(row)
            for mode in [4] + ([100] if bank == 0 and record.script_id >= 1000 else []) + [k for k, h in enumerate(rec.hooks) if h >= 0]:
                for profile in range(3):
                    requests.append(f'script {bank} {record.script_id} {mode} {profile}')
    commands = []
    for ident, raw in enumerate(table(boot, 0x10, 25)):
        script = struct.unpack_from('>H', raw, 20)[0] - 1
        commands.append(dict(id=ident, action=raw[19], script=script))
        requests.append(f'command 1 {ident} 3 0')
        for row in scripts:
            if row['bank'] == 1 and script in [row['id']] + row['aliases']:
                row['command_references'].append(ident)
    for m in spells:
        if m['script']:
            for row in scripts:
                if row['bank'] == 1 and m['script'] in [row['id']] + row['aliases']:
                    row['magic_references'].append(m['id'])
    request_file = args.work / 'requests.txt'
    request_file.write_text('\n'.join(requests) + '\n', encoding='ascii')
    exe = args.work / 'probe.exe'
    library = R / 'build/Release/seraph_core.lib'
    library_hash = sha(library.read_bytes())
    tested = load(R / 'reports/map-name-tested-build-150.json')
    if not native_implementation:
        assert library_hash == next(x['sha256'] for x in tested['local_binaries'] if x['path']=='build/Release/seraph_core.lib'), 'Library differs from tested 0.1.150 build'
    if not args.no_build:
        print('Building census probe against the current native library',flush=True)
        cmd = args.work / 'build.cmd'
        cmd.write_text('@call "C:\\Program Files\\Microsoft Visual Studio\\2022\\Community\\VC\\Auxiliary\\Build\\vcvars64.bat" > nul\n'
            f'@cl /nologo /std:c++17 /EHsc /O2 /MD /I src tools/battle_capability_probe.cpp build/Release/seraph_core.lib /Fe:"{exe}" /Fo:"{args.work / "probe.obj"}" /link gdiplus.lib ole32.lib\n', encoding='utf-8')
        envvars = {k.upper(): v for k, v in os.environ.items()}
        built = subprocess.run(['cmd', '/c', str(cmd)], cwd=R, env=envvars, capture_output=True)
        (args.work / 'build.log').write_bytes(built.stdout + built.stderr)
        if built.returncode:
            raise RuntimeError(built.stdout.decode(errors='replace') + built.stderr.decode(errors='replace'))
    raw_output = args.work / 'probes.jsonl'
    checkpoint = R / 'reports/hp-magic-survey-before-actions-124.ffs'
    story_checkpoint = R / 'reports/map-name-live-fresh-map-name-walking-150.ffs'
    story_widths = R / 'reports/map-name-desktop-widths-150.txt'
    command=[str(exe), str(R.parent / 'Android/proper_obb'), str(checkpoint), str(request_file), str(raw_output), str(story_checkpoint), str(story_widths)]
    if args.observe_current:command.append('shared-action')
    elif args.implementation:command.append('generic-targets')
    print('Running isolated native corpus probes and exact story replay',flush=True)
    ran = subprocess.run(command, cwd=R, capture_output=True)
    (args.work / 'run.log').write_bytes(ran.stdout + ran.stderr)
    if ran.returncode:
        raise RuntimeError(ran.stderr.decode(errors='replace'))
    probes = [json.loads(s) for s in raw_output.read_text(encoding='utf-8').splitlines()]
    assert len(probes) == len(requests)
    assert len({(p['kind'], p['bank'], p['id'], p['mode'], p['profile']) for p in probes}) == len(probes)
    byspell = {(p['id'], p['mode']): p for p in probes if p['kind'] == 'spell'}
    byscript = defaultdict(list)
    for p in probes:
        if p['kind'] == 'script':
            p['boundary_class'] = boundary_class(p)
            byscript[p['bank'], p['id']].append(p)
    for m in spells:
        m['probe'] = byspell[m['id'], 1]
        if (m['id'], 2) in byspell:
            m['item_context_probe'] = byspell[m['id'], 2]
        m['admitted_learned'] = m['learned_survey'] and m['probe']['status'] != 'unsupported'
        if m['learned_survey'] and not args.observe_current:
            old = learned[m['id']]['isolated_leaf_preflight']
            previously_admitted = old['classification'] == 'entered-native-family-service'
            assert (previously_admitted or m['id'] in reviewed_admissions) == m['admitted_learned'], m['id']
        if m['probe']['status'] == 'unsupported' and 'requires its native family owner' in m['probe']['reason']:
            assert m['probe']['unchanged'], m['id']
        m['diagnosis'] = ('IMPLEMENTATION GAP' if m['probe']['status'] == 'unsupported' else
                          'PRE_FLIGHT_ONLY' if args.observe_current else
                          'NEWLY_ADMITTED' if m['id'] in reviewed_admissions else 'NO_ADMISSION_CHANGE')
    for s in scripts:
        s['probes'] = byscript[s['bank'], s['id']]
        if native_implementation:
            for p in s['probes']:
                if p['reason'].split(': ',1)[-1]=='BSC target requires a nonnull original actor handle':
                    assert any(site['pc']==p['pc'] and site.get('mode') in (250,253) for site in s.get('dependency_sites',[])), 'Review original NULL provenance'
                    p['native_status']=p['status'];p['status']='original-null-precondition';p['boundary_class']=boundary_class(p)
                    p['diagnosis']='ORIGINAL_NULL_PRECONDITION'
        s['observed_boundaries'] = sorted({p['boundary_class'] for p in s['probes']})
        s['diagnosis'] = 'IMPLEMENTATION GAP' if any(p['status'] == 'unsupported' for p in s['probes']) else 'INCOMPLETE_MEASUREMENT'
    for m in spells:
        owners = [s for s in scripts if m['id'] in s['magic_references']]
        m['script_dependencies'] = sorted({dep for s in owners for dep in s['capability_dependencies']})
    for cmd in commands:
        owners = [s for s in scripts if cmd['id'] in s['command_references']]
        cmd['script_owners'] = [s['id'] for s in owners]
        cmd['dispatch_probe'] = next(p for p in probes if p['kind']=='command' and p['id']==cmd['id'])
        cmd['coverage'] = 'isolated-dispatch-and-script-entry' if owners else 'isolated-native-dispatch'
    all_failure_groups = {label: [m['id'] for m in spells if m['probe']['status']=='unsupported' and m['capability']==label]
        for label in sorted({m['capability'] for m in spells if m['probe']['status']=='unsupported'})}
    learned_fail = [m for m in spells if m['learned_survey'] and not m['admitted_learned']]
    newly_admitted = [m['id'] for m in spells if m['admitted_learned'] and
                      learned[m['id']]['isolated_leaf_preflight']['classification'] != 'entered-native-family-service']
    groups = {}
    for label in sorted({m['capability'] for m in learned_fail}):
        rows = [m for m in learned_fail if m['capability'] == label]
        groups[label] = dict(count=len(rows), ids=[m['id'] for m in rows], names=[m['name'] for m in rows])
    print('Verifying preservation again after all probes',flush=True)
    after = observe_current_inputs() if args.observe_current else preserve(player_observation)
    if args.observe_current:
        assert baseline == after, 'Source, player saves or sibling inputs changed during observation'
    elif args.implementation:
        assert baseline['files']==after['files'] and baseline['player_slots']==after['player_slots'], 'Frozen evidence drift during census'
        write(args.output/'preservation-observation.json',dict(before=baseline['siblings'],after=after['siblings']))
    else:
        assert baseline == after, 'Preservation/sibling drift during census'
    assert sha(library.read_bytes()) == library_hash
    result = dict(schema='ffseraph.battle-capability-census/1', date='2026-10-30',
        baseline=dict(seraph_commit=implementation_head if native_implementation else SERAPH, runtime=runtime, oracle_commit=ORACLE, oracle_version='0.32.0'),
        scope='Complete retail magic table + command table + both BSC banks, all distinct records and available hooks. Synthetic contexts; not whole-corpus live conformance or automatic admission.',
        limits=['Three fixed actor/HP/status contexts do not exhaust branches or RNG.',
            'Stop at first unavailable native owner, scene callback or scheduler yield; do not fake continuations.',
            'Returned scripts are context returns, not action/payment/render/field-return conformance.',
            'Semantic capability behind the family guard is a dependency classification, not an executed deeper failure.',
            'Alias slots are deduplicated by original record identity. Cross-surface records are not added into a misleading unique total.'],
        source_pins=pins, assets=dict(boot_sha256=sha(boot), bsc_sha256=sha(data)),
        probe_build=dict(library_sha256=library_hash, executable_sha256=sha(exe.read_bytes()),
            source_sha256=sha((R / 'tools/battle_capability_probe.cpp').read_bytes()), checkpoint_sha256=sha(checkpoint.read_bytes()),
            requests_sha256=sha(request_file.read_bytes()), raw_results_sha256=sha(raw_output.read_bytes())),
        metrics=dict(magic_records=len(spells), command_records=len(commands), bsc_distinct_records=len(scripts),
            bsc_slots=sum(len(x) for x in bsc.records.values()), reachable_instructions=sum(s['reachable_instructions'] for s in scripts),
            probe_contexts=len(probes), learned_records=len(learned), admitted_learned=len(learned)-len(learned_fail), unsupported_learned=len(learned_fail),
            actual_menu_entries=survey['actual_menu_exposed_count'], magic_probe_outcomes=dict(Counter(m['probe']['status'] for m in spells)),
            script_probe_outcomes=dict(Counter(p['status'] for p in probes if p['kind']=='script')),
            command_dispatch_outcomes=dict(Counter(p['status'] for p in probes if p['kind']=='command')),
            script_boundary_classes=dict(Counter(p['boundary_class'] for p in probes if p['kind']=='script')),
            script_boundary_record_counts=dict(Counter(label for s in scripts for label in s['observed_boundaries'])),
            distinct_scripts_with_observed_unsupported=sum(any(p['status']=='unsupported' for p in s['probes']) for s in scripts),
            distinct_scripts_with_target_boundary=sum(any(p['boundary_class']=='target-selection' for p in s['probes']) for s in scripts),
            new_admissions=len(newly_admitted), genuine_re_blockers_demonstrated=0),
        failure_groups=groups, all_magic_failure_groups=all_failure_groups,
        static_script_dependency_counts=dict(Counter(dep for s in scripts for dep in s['capability_dependencies'])),
        story_route=dict(checkpoint=story_checkpoint.relative_to(R).as_posix(), checkpoint_sha256=sha(story_checkpoint.read_bytes()),
            metrics_sha256=sha(story_widths.read_bytes()), **load(args.work/'story-metrics.json')),
        failure_boundary_policy='Unsupported observed in-context is an implementation boundary; scene/yield/absent-hook is not full success. Static opcode/dependency findings are separate, not fabricated execution.',
        magic=spells, commands=commands, scripts=scripts,
        preservation=dict(files_checked=len(after['files']), manifests=after['manifests'], player_saves=len(after['player_slots']),
            all_match=not bool(after.get('player_save_updates')), observed_files_match=True,
            external_player_save_updates=after.get('player_save_updates',[]),
            sibling_states_unchanged=None if args.implementation else True, original_library_unchanged=True))
    if args.observe_current:
        result['schema'] = 'ffseraph.battle-capability-observation/1'
        result['date'] = date.today().isoformat()
        result['probe_build']['service_profile'] = 'shared-action'
        result['metrics']['learned_preflights_cleared'] = result['metrics'].pop('admitted_learned')
        result['metrics']['additional_preflights_since_0_1_150'] = result['metrics'].pop('new_admissions')
        result['metrics']['historical_menu_entries'] = result['metrics'].pop('actual_menu_entries')
        for spell in result['magic']:
            spell['learned_preflight_cleared'] = spell.pop('admitted_learned')
        result['observation_tool_sha256'] = sha(Path(__file__).read_bytes())
    elif args.implementation:
        result['date']=args.implementation_date
        result['metrics']['raw_unsupported_script_contexts']=sum((p.get('native_status') or p['status'])=='unsupported' for s in scripts for p in s['probes'])
        result['metrics']['original_null_precondition_contexts']=sum(p['status']=='original-null-precondition' for s in scripts for p in s['probes'])
        original=load(R/'reports/battle-capability-census.json')
        old={(s['bank'],s['id']):s for s in original['scripts']}
        frontier=[s for s in scripts if 'target-selection' in old[s['bank'],s['id']]['observed_boundaries']]
        result['target_owner_delta']=dict(previous_target_frontier_scripts=len(frontier),
            scripts_with_target_frontier_remaining=sum('target-selection' in s['observed_boundaries'] for s in frontier),
            newly_admitted_learned=newly_admitted)
    write(args.output / 'battle-capability-census.json', result)
    write(args.work / 'preservation.json', after)
    runtime_summary = ('shared Curse application enabled.' if reviewed_admissions else
                       'generic BSC target owner enabled; admission predicates and historical outputs unchanged.')
    runtime_label = ('Runtime '+runtime+' observed through isolated native entry probes.' if args.observe_current else
                     'Runtime '+runtime+': '+runtime_summary if args.implementation else
                     'Runtime remains 0.1.150. No predicates, gameplay, expected outputs or admissions changed.')
    learned_scope = ('Classifications below describe decoded dependencies behind observed boundaries.' if args.observe_current else
                     'All 144 stop at the existing family guard before payment/RNG. Categories below describe decoded dependencies behind that guard, not deeper executed failures.')
    lines = ['# Battle capability census — '+result['date'], '',
        runtime_label, '',
        '## Coverage and evidence tiers', '',
        '| Metric | Count |', '|---|---:|']
    for k, v in result['metrics'].items():
        if isinstance(v, int):
            lines.append(f'| {k} | {v} |')
    lines += ['', '## Learned-record implementation gaps', '',
        learned_scope, '',
        '| Capability | Records | IDs |', '|---|---:|---|']
    for label, row in groups.items():
        lines.append(f'| {label} | {row["count"]} | ' + ', '.join(map(str, row['ids'])) + ' |')
    for title, counts in [(f'Magic entry probes (all {len(spells)} records, spell context)', result['metrics']['magic_probe_outcomes']),
                          ('Command dispatch probes (all 50 commands; no full-command completion claim)', result['metrics']['command_dispatch_outcomes']),
                          ('BSC first boundary across entry contexts', result['metrics']['script_boundary_classes'])]:
        lines += ['', '## ' + title, '', '| Outcome | Contexts |', '|---|---:|']
        lines += [f'| {k} | {v} |' for k, v in sorted(counts.items())]
    lines += ['', '## Limits', ''] + ['- ' + s for s in result['limits']]
    lines += ['', '## All magic-table failures (spell context; includes enemy/command records)', '', '| Capability | Records | IDs |', '|---|---:|---|']
    for label, ids in all_failure_groups.items():
        lines.append(f'| {label} | {len(ids)} | ' + ', '.join(map(str,ids)) + ' |')
    route=result['story_route']
    lines += ['', '## Replayed live route', '', f'Exact existing Castle Lux journal: frame {route["frame"]}, map {route["map"]}, generation {route["generation"]}; player motion action {route["player_motion_action"]}. Field menu available at this exact frame: {route["field_menu_available_at_exact_frame"]} (the saved frame is during walking). Retained boundary: {route["retained_boundary"]!r}.', '',
        f'Observed maps: {route["field_maps"]}; battle formations: {route["battle_formations"]}; active command IDs: {route["observed_active_command_ids"]}; active magic IDs: {route["observed_active_magic_ids"]}. These are observations in this journal, not proof of all branches of those families.', '',
        'Every magic, command and distinct script record, its references, dependency sites and individual observed first boundaries are in `battle-capability-census.json`.', '',
        '## Reproduction', '',
        'Run `tools/battle_capability_census.py` with the Python recorded in `build/CMakeCache.txt`. Requires the existing Release library, local retail archives and the original Visual Studio compiler. Use `--output build/census-repeat --no-build` for an independent rerun; compare the JSON byte-for-byte. The baseline HEAD assertions intentionally require review when HEAD changes.', '',
        (f'Preservation: {len(after["player_slots"])} current save files, source and sibling states matched before and after.' if args.observe_current else
         f'Preservation: {len(after["files"])} file hashes, {after["manifests"]} manifests and four real player saves verified. '+('External sibling observations are recorded separately in preservation-observation.json; immutable Oracle blobs are consumed.' if args.implementation else 'Sibling HEADs, dirty diffs and untracked-file hashes unchanged.')), '']
    (args.output / 'battle-capability-census.md').write_text('\n'.join(lines), encoding='utf-8', newline='\n')
    print(json.dumps(result['metrics'], indent=2))

if __name__ == '__main__':
    main()
