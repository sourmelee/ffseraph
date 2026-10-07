"""Audit the reached BSC init/runtime seam against already frozen authority.

This exporter never reads the FFOracle working tree or changes a fixture.  The
retail bsc.dat record/slice pins are input evidence, not new ARM vector cases.
"""
from pathlib import Path
import hashlib
import json
import struct

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
STARTING_HEAD = '6978348dfc1d1371cbd5e27e400cc087bcf9dfde'
FIXTURE = 'build/map-transition-oracle-source/battle_oracle_vectors.json'
FIXTURE_PIN = '110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae'
RETAIL = 'Android/proper_obb/bsc.dat'
RETAIL_PIN = '2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1'
FUNCTIONS = (
    'BattleClass::BattleScaduleMain()',
    'BattleClass::StartBattleScript(int, BTLACT&, int, int)',
    'BattleClass::BattleScriptExec()',
    'BattleClass::ChrActionExec()',
    'BattleClass::BSC_GetFlag(int, int)',
    'BattleClass::BSC_SetFlag(int, int, bool)',
    'BattleClass::BSC_SearchCharacter(int, int)',
    'BattleClass::BSC_GetValue(int, int)',
    'BattleClass::BSC_GetParamValue(BTLACT&, int)',
)
REUSED_FUNCTIONS = (
    ('reports/battle-scheduler-start-source-manifest.json', 'BattleClass::BattleScadule()'),
    ('reports/battle-scene-source-manifest.json', 'BufferControl::Get()'),
)
# These are existing immutable snapshots; no additional Git/model intake.
REUSED_FILES = (
    ('reports/battle-timing-source-manifest.json', 'ffd/battle/scheduler.py', 19356,
     '9ed627e9827a481553586d8f0d31c1cb8c0ee86aa018f302e93c23832f652762'),
    ('reports/battle-state-source-manifest.json', 'ffd/battle/vectors.py', 49175,
     'decf2ee734566d7d3031def49c3dc122029c0a797bc362889ea4edf72a2165ed'),
    ('reports/battle-actors-source-manifest.json', 'tools/battle_oracle.py', 110804,
     '6dae868ff589341331b2f89a7032365de7fd3ad2b94b49c326dcbdc4b706443f'),
    ('reports/battle-core-contract-0.13.0-manifest.json',
     'docs/development/contract_ffseraph_battle_core.md', 24883,
     '212e9d2043644a4080c5ea019b2fe2b1f7e7dd75d37ed3afc9484ff83c1e4d4e'),
    ('reports/battle-core-contract-0.13.0-manifest.json',
     'docs/formats/battle_scripts.md', 42367,
     '8e9dcccbad519e99e0f1b80078c51afca1531aba21a7fcdeed8ffa23a6d3e517'),
    ('reports/battle-core-contract-0.13.0-manifest.json',
     'docs/formats/battle_resolution.md', 190416,
     'd27d1374cf733b601a5dc3616b54698e46b15e7ffcf60155f6c892781f6b8246'),
)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def ordered(body, snippets, name):
    position = 0
    for snippet in snippets:
        position = body.find(snippet, position)
        if position < 0:
            raise ValueError(f'{name}: missing or reordered original source: {snippet}')
        position += len(snippet)


def function_slice(lines, name):
    marker = ('// ' + name).encode('utf-8')
    matches = [i for i, line in enumerate(lines) if line.strip() == marker]
    if len(matches) != 1:
        raise ValueError(f'Expected exactly one original function marker: {name}')
    first = matches[0]
    last = next(i for i in range(first + 1, len(lines))
                if lines[i].rstrip(b'\r\n') == b'}')
    body = b''.join(lines[first:last + 1])
    return dict(name=name, first_line=first + 1, last_line=last + 1,
                sha256=digest(body)), body.decode('utf-8')


def source_checks(bodies):
    scheduler = bodies['BattleClass::BattleScaduleMain()']
    ordered(scheduler, (
        'if (BVar1 == (BattleClass)0x0)',
        'in_x0[lVar17 + 0x8b8d] == (BattleClass)0x0',
        'in_x0[lVar17 + 0x8b8d] = (BattleClass)0x1',
        '*(BTLACT *)pBVar9 != (BTLACT)0x0',
        'StartBattleScript(in_x0,0,(BTLACT *)pBVar9,0,*(int *)(pBVar9 + 0x18))',
        '*(uint *)(in_x0 + 0x7df0) | 1;',
        'return;',
        'lVar17 = lVar17 + 1;',
        'lVar17 != 0xd',
    ), 'Init hook marks once before presence/push and returns without execution')
    ordered(scheduler, (
        'if (0 < *(int *)(in_x0 + 0x8bc0) && !bVar4)',
        'in_x0[0x1a8] == (BattleClass)0x0',
        'StartBattleScript(in_x0,0,(BTLACT *)pBVar9,100,*(int *)(in_x0 + 0x8bc0))',
        '*(uint *)(in_x0 + 0x7df0) | 4;',
        'uVar7 = BattleScriptExec(in_x0);',
        '*(uint *)(in_x0 + 0x7df0) & 0xfffffffb;',
        'CalcBattleFieldParam(in_x0);',
    ), 'Formation monitor selects first present owner and executes before field calculation')
    start = bodies['BattleClass::StartBattleScript(int, BTLACT&, int, int)']
    ordered(start, (
        'if (*(int *)(this + 0x81c0) < 0x1f)',
        'BufferControl::Get((BufferControl *)(*g_myApplet + 0x4df38))',
        '*(char **)(this + 0x81b8) = pcVar5;',
        'if (param_4 != -1)',
        'pcVar5 + (param_1 * 4 + 4)',
        'GetBuffToLong(pcVar5,iVar2 + param_4 * 4)',
        '((byte)param_2[0xb5] & 4)',
        'if (param_3 != 4)',
        'if ((iVar4 == 100) || (iVar4 == 4))',
        'iVar3 = iVar3 + 8;',
        'if ((param_1 == 0) && (iVar4 == 4))',
        '*(int *)(param_2 + 0x19c) + 1;',
        'GetBuffToWord(*(char **)(this + 0x81b8),iVar3)',
        'if (iVar4 < 0)',
        'return 0;',
    ), 'Stack and buffer guards precede signed-hook/effective-mode entry parsing')
    ordered(start, (
        '*(int *)(this + 0x81c0) = (int)((long)iVar4 + 1);',
        '0x81e0) = iVar3;',
        '*(int *)pBVar6 = param_1;',
        '*(int *)(pBVar6 + 4) = param_3;',
        '*(undefined4 *)(pBVar6 + 0xc) = *(undefined4 *)(param_2 + 4);',
        '*(undefined4 *)(pBVar6 + 0x18) = 0xff;',
        '*(undefined4 *)(pBVar6 + 0x10) = uVar1;',
        '*(undefined4 *)(pBVar6 + 0x1c) = *(undefined4 *)(param_2 + 4);',
        '*(undefined4 *)(pBVar6 + 0x20) = *(undefined4 *)(param_2 + 4);',
        'iVar3 = iVar3 + 1;',
        '*(int *)(this + 0x8130) = iVar3;',
        '0x81f0) = 0xffffffffffffffff;',
        '0x81d4) = iVar3;',
        '*(undefined4 *)(this + 0x81c8) = 0;',
        '*(undefined4 *)(param_2 + 0x174) = 0xffffffff;',
        'return 1;',
    ), 'Packed frame preserves requested mode and initializes physical sequence/owner fields')
    ordered(bodies['BattleClass::BattleScadule()'], (
        'uVar5 = ChrActionExec(this);', 'if ((uVar5 & 1) != 0)',
        'uVar5 = BattleScriptExec(this);', 'if ((uVar5 & 1) != 0)',
        '*(uint *)(this + 0x7df0) = uVar2 & 0xfffeffff;',
        'if ((uVar2 >> 0x11 & 1) == 0)', 'return;',
        'CheckBattleEnd(this);',
    ), 'Busy driver dispatches action before script and stops after completion')
    ordered(bodies['BattleClass::ChrActionExec()'], (
        'if (*(int *)(this + 0x8134) < 1)', 'uVar7 = 0;', 'else {',
        'this + lVar9 + 0x8138', 'return uVar7;',
    ), 'Only the original pending-count<1 immediate idle action return is reached')
    executor = bodies['BattleClass::BattleScriptExec()']
    ordered(executor, (
        'pBVar2 = this + 0x81c0;',
        'if ((-1 < (int)*(uint *)pBVar2)',
        '*(int *)(this + 0x8130) <= *(int *)(this + uVar39 * 0x2c + 0x81d4)',
        'uVar42 = (ulong)*(uint *)(this + uVar39 * 0x2c + 0x81e0);',
        'while( true )', '0x81e4) = uVar36;',
        'case 7:', 'GetBuffToWord((char *)pBVar27,iVar32 + 2)',
        'BSC_GetFlag(this,(uint)(byte)BVar14,iVar24)',
        'BSC_SetFlag(this,(uint)(byte)BVar14,iVar24,(bool)(bVar22 & 1))',
        'case 0xb:', 'BSC_SearchCharacter(this,(uint)(byte)BVar15,iVar24)',
        'uVar23 = 0xffffffff;', 'uVar23 = *(undefined4 *)(lVar43 + 4);',
        '0x81dc) = uVar23;',
    ), 'Top frame sequence admission and original flag/SELECT dispatch')
    ordered(bodies['BattleClass::BSC_SearchCharacter(int, int)'], (
        'switch(param_1)', 'case 0:', '0x81d8)',
        'case 1:', 'g_ActivePartyCount',
        '*pBVar1 != (BattleClass)0x0', '*(int *)(pBVar1 + 0x10) == param_2',
        'case 2:', 'this[0x2ae8] != (BattleClass)0x0',
        'case 3:', 'param_2 < *(int *)(this + 0x7e9c)',
    ), 'SELECT owner and present-ID lookup preserve original partitions and target-list bounds')
    ordered(bodies['BattleClass::BSC_GetFlag(int, int)'], (
        '0x81dc)', 'case 1:', 'if (0xc < uVar5)', 'return 0;',
        '((uint)param_2 >> 0xf & 1)', 'switch(param_2 & 0xfff)',
        'BVar4 = pBVar1[0x62f];', 'BVar4 = pBVar1[0x630];',
        'BVar4 = pBVar1[0x631];', 'BVar4 = pBVar1[0x15c];',
    ), 'Encoded bank1 bit15 reads selected special bytes, with invalid-slot guard')
    ordered(bodies['BattleClass::BSC_SetFlag(int, int, bool)'], (
        '0x81dc)', 'case 1:', 'if (uVar2 < 0xd)',
        'uVar2 = param_2 & 0xfff;', '((uint)param_2 >> 0xf & 1)',
        'pBVar1[0x631] = (BattleClass)param_3;',
        'pBVar1[0x630] = (BattleClass)param_3;',
        'pBVar1[0x62f] = (BattleClass)param_3;',
    ), 'Bank1 no-death writes selected actor+62f; read-only8003 remains unwritten')
    ending = executor[executor.index('case 0xfe:'):executor.index('LAB_0048e8a0:')]
    ordered(ending, (
        '0x344) = 0;', 'case 0xff:', '0x81d0)', 'if (uVar26 != 100)',
        '0x81d8)', '0x81cc) == 0', '1 < uVar26',
        'InitATBWait(this,', 'if (uVar26 == 3)', 'DeadBtlCharacter(this,',
        'goto switchD_0048c604_caseD_12;',
    ), 'Real FE/FF EndAction uses owner, bank/mode gates before the shared pop')
    ordered(executor, (
        'LAB_0048e8a0:', 'if (((uVar25 & 1) == 0) || (uVar26 == 0))',
        'goto LAB_0048e8e4;', 'switchD_0048c604_caseD_12:',
        'if (-1 < (int)uVar25)', 'local_cc = 0;',
        '*(uint *)pBVar2 = uVar25 - 1;', 'goto LAB_0048e8f8;',
    ), 'End pops without saving local PC or clearing physical frame words')
    if ending.count('0x81e0') or executor.count('0x81e0) = ') != 1:
        raise ValueError('Original saved PC store/pop shape changed')
    ordered(bodies['BattleClass::BSC_GetValue(int, int)'], (
        '0x81dc) < 0xd)', 'if (param_1 == 2)',
        'uVar4 = BSC_GetParamValue(this,', '0x81dc) * 0x840 + 0x1a8),param_2)',
        'return uVar4;',
    ), 'Valid selected type2 delegates to the original actor parameter reader')
    ordered(bodies['BattleClass::BSC_GetParamValue(BTLACT&, int)'], (
        '(&switchD_004ab640::switchdataD_004186cc)[(uint)param_2]',
        'case 0x4ab644:', 'uVar2 = (ulong)*(uint *)(param_1 + 0x19c);', 'break;',
    ), 'Verified parameter0 dispatch reads the real turn-count word')
    # Reuse the previously recorded machine-code dispatch table, which maps
    # parameter0 to this source case. No new binary or model execution occurs.
    binary = json.loads((ROOT / 'reports/binary-audit.json').read_bytes())
    if (binary['sha256'] != '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e' or
            binary['inputs'][SOURCE] != PIN or
            binary['parameter_jump_table'][0] != dict(
                key=0, elf_target='0x3ab644', decompile_target='0x4ab644')):
        raise ValueError('Previously verified parameter0 binary dispatch changed')
    return [
        'Init hook once-byte store precedes presence/push; successful push returns before execution',
        'Formation main uses the first present owner and executes in the same pass before field calculation',
        'StartBattleScript full-stack guard precedes BufferGet; sid-1 and negative hooks reject without a frame',
        'Effective mode chooses entry; packed frame retains requested mode, real owners and wrapping sequence',
        'Busy driver runs original action then script, clears flags16/17 in source order and stops',
        'ChrActionExec implements only the real pending-count<1 idle return for this corridor',
        'BattleScriptExec admits top sequence, reads a local cursor and dispatches original flag/SELECT handlers',
        'Party/enemy SELECT requires presence and ID; owner/target selectors follow their own original guards',
        'Bank1 encoded bit15 reads no-death and other special bytes on the selected physical actor',
        'Bank1 special writes include62f/630/631;8003 is read-only, invalid selection ignores write',
        'FE clears owner turn count; FF mode0 has no ATB/death call and performs the real stack pop',
        'Frame end preserves stored entry PC and stale packed words; unsupported native commands retain before execution',
        'Type2 valid-selection delegation uses parameter0 turn-count+19c; existing binary table proves key0 dispatch',
    ]


def reused_files():
    files = []
    for authority_path, source, size, pin in REUSED_FILES:
        authority = json.loads((ROOT / authority_path).read_bytes())
        if authority.get('frozen_oracle_checkpoint', authority.get('commit')) != COMMIT:
            raise ValueError(f'Frozen checkpoint changed: {authority_path}')
        record = next(row for row in authority['files'] if row['source'] == source)
        if record['bytes'] != size or record['sha256'] != pin:
            raise ValueError(f'Frozen authority metadata changed: {source}')
        snapshot = authority['source_snapshot']
        raw = (ROOT / snapshot / source).read_bytes()
        if len(raw) != size or digest(raw) != pin:
            raise ValueError(f'Frozen snapshot changed: {source}')
        files.append(dict(authority=authority_path, source_snapshot=snapshot, file=record))
    return files


def retail_records():
    data = (ROOT.parent / RETAIL).read_bytes()
    if len(data) != 146178 or digest(data) != RETAIL_PIN:
        raise ValueError('Previously used retail bsc.dat changed')
    count = struct.unpack_from('<I', data, 0)[0]
    sections = struct.unpack_from('<III', data, 4)
    if count != 2 or sections != (16, 109875, 146178):
        raise ValueError('Retail bank/end header changed')
    bank = sections[0]
    if int.from_bytes(data[bank:bank + 4], 'big') != 4100:
        raise ValueError('Retail BE1025-entry table changed')
    rows = []
    for sid, expected_first, expected_end, expected_pin in (
        (48, 6787, 6902, 'b77ceccfdd551b88dafe1bc0411621090464668e960855fafc8908ac229f00ca'),
        (1000, 108010, 108121, '1504002370cbbad442af6fc15d4c196f88f05a3fe415076f113484ac2d885c00'),
    ):
        first = bank + int.from_bytes(data[bank + sid * 4:bank + sid * 4 + 4], 'big')
        end = bank + int.from_bytes(data[bank + (sid + 1) * 4:bank + (sid + 2) * 4], 'big')
        raw = data[first:end]
        if first != expected_first or end != expected_end or digest(raw) != expected_pin:
            raise ValueError(f'Retail record changed: {sid}')
        hooks = list(struct.unpack_from('>hhhh', data, first))
        rows.append(dict(bank=0, script_id=sid, first_offset=first, end_offset=end,
                         bytes=len(raw), sha256=expected_pin, hooks=hooks, main_pc=first + 8))
    init = data[6854:6875]
    if (rows[0]['hooks'] != [67, 86, -1, -1] or
            rows[1]['hooks'] != [-1, -1, -1, -1] or
            init.hex() != '07018000000b0100000007018000000b00000000ff' or
            data[108018:108026].hex() != '090401000000001c'):
        raise ValueError('Reached init/formation instructions changed')
    return dict(source=RETAIL, sha256=RETAIL_PIN, bytes=len(data), records=rows,
                reached_init=dict(bank=0, script_id=48, mode=0, hook_word_offset=6787,
                                  hook=67, pc=6854, end_offset=6875, bytes=len(init),
                                  sha256=digest(init), code=init.hex()),
                formation_entry=dict(bank=0, script_id=1000, mode=100, pc=108018,
                                     opcode=9, packet=data[108018:108026].hex()))


def fixture_classification():
    raw = (ROOT / FIXTURE).read_bytes()
    if digest(raw) != FIXTURE_PIN:
        raise ValueError('Previously frozen battle fixture changed')
    records = json.loads(raw)['cases']
    family = lambda name: [(i, row) for i, row in enumerate(records) if row['case'] == name]
    start = family('startscript')
    if [i for i, _ in start] != list(range(630, 638)):
        raise ValueError('Existing StartBattleScript inventory changed')
    summaries = []
    for index, row in start:
        expected = row['expect']
        if (row['routine'] != 'BattleClass::StartBattleScript' or
                expected['rand_used'] != 0 or row['args']['native'] or
                expected['hooks'] != ([] if index in (633, 635) else ['BufferControl::Get'])):
            raise ValueError('StartBattleScript isolated guard/RNG/hook scope changed')
        if expected['ret'] != (64 if index == 636 else -1):
            raise ValueError('StartBattleScript PC return projection changed')
        if index == 636:
            if expected['bcx'] != {'script_top': 2, 'seq': 1}:
                raise ValueError('Successful isolated stack/sequence output changed')
        elif expected['bcx'] or expected['extra']:
            raise ValueError('Rejected push unexpectedly changes control state')
        summaries.append(dict(case_index=index, args=row['args'], return_pc=expected['ret'],
                              outcome='push main frame' if index == 636 else
                              'full stack' if index in (633, 635) else
                              'sid-1' if index in (631, 637) else 'negative hook'))
    pending = []
    for name, size in (('endaction', 8), ('scadule', 16), ('sched', 24), ('schedauto', 16)):
        rows = family(name)
        if len(rows) != size:
            raise ValueError(f'Existing pending family count changed: {name}')
        pending.append(dict(family=name, records=size, promoted=0, pending=size,
                            case_indices=[index for index, _ in rows]))
    return dict(source=FIXTURE, sha256=FIXTURE_PIN,
                isolated_startscript=dict(family='startscript', records=8, cases=summaries,
                    scope='Native replay must validate all eight existing records before promotion; '
                    'success returns PC64, not native boolean1. Packed frame fields are separate source contracts.'),
                portable_projection='Existing exports include stack top/current sequence and frame_seq; '
                    'they omit buffer address and packed bank/mode/owner/selected/PC/op/target fields. '
                    'Preserve all expected outputs; compare unexported stores in focused source-derived tests. '
                    'Loot is stolen pools7e10/7e14, not reward pools7e04/7e08.',
                pending_families=pending, whole_action_records_pending=150)


def main():
    raw = (ROOT.parent / SOURCE).read_bytes()
    if digest(raw) != PIN:
        raise ValueError('Pinned original decompile changed')
    lines = raw.splitlines(keepends=True)
    functions, bodies, reused = [], {}, []
    for name in FUNCTIONS:
        record, body = function_slice(lines, name)
        functions.append(record)
        bodies[name] = body
    for path, name in REUSED_FUNCTIONS:
        record, body = function_slice(lines, name)
        authority = json.loads((ROOT / path).read_bytes())
        if authority['source'] != SOURCE or authority['sha256'] != PIN:
            raise ValueError(f'Reused original source authority changed: {path}')
        previous = next(row for row in authority['functions'] if row['name'] == name)
        if previous != record:
            raise ValueError(f'Reused original source function changed: {name}')
        reused.append(dict(authority=path, function=record))
        bodies[name] = body
    manifest = dict(
        source=SOURCE, sha256=PIN, functions=functions, starting_head=STARTING_HEAD,
        frozen_oracle_checkpoint=COMMIT, reused_functions=reused,
        reused_binary_authority=dict(source='reports/binary-audit.json',
            sha256='184e44ca37589c325685f05b09844dc85598828429d79e42c37d0a39af75413f',
            binary='Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so',
            binary_sha256='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'),
        reused_files=reused_files(), files=[], source_checks=source_checks(bodies),
        retail_input=retail_records(), vector_classification=fixture_classification(),
        native_scope=dict(starting_frame=4351, starting_boundary='before BattleScaduleMain',
            enemy_init='Physical hook0 once bytes, real packed push and deferred next-frame execution; '
                'bank1 no-death/SELECT/mode0 FF owner pop only',
            action_executor='Only pending_count<1 immediate idle branch; actions retain',
            formation_monitor='Push from actual formation request; complete10instructions '
                'using real selected turn count and HP percent; retain before CalcBattleFieldParam',
            full_battle_scheduler_verified=False, full_battle_hud_draw_verified=False),
        arm_scope=dict(existing_startscript_records=8, new_vectors=0,
            whole_scheduler_verified=False, endaction_family_promoted=0),
        evidence='Original source and previously frozen0.13.0 scheduler/spec/portable adapter. '
            'Nine new source slices and retail input hashes are not new ARM vectors. '
            'The narrow live init sequence does not verify whole BattleScriptExec, full '
            'EndAction/death lifecycle or BattleScaduleMain. All action/endaction/frame-driver '
            'and whole scheduler families remain pending. No sibling working-tree/model '
            'intake, fixture expectation mutation or manual unique-count claim.')
    target = ROOT / 'reports/battle-script-runtime-source-manifest.json'
    target.write_bytes((json.dumps(manifest, indent=2) + '\n').encode('utf-8'))
    print(f'Pinned {len(functions)} original BSC runtime function slices, '
          f'{len(manifest["source_checks"])} source checks and two retail records; '
          'reused frozen0.13.0 authority. Classified eight existing StartBattleScript '
          'records; broader lifecycle/scheduler/action families remain pending.')


if __name__ == '__main__':
    main()
