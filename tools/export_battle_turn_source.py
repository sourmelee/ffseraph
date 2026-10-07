"""Pin the first live turn's original source without sibling-tree intake.

These source slices and retail packet hashes are evidence, not new ARM tests.
The scheduler/field-status models are the existing immutable 0.13.0 snapshots.
"""
from pathlib import Path
import json
from export_battle_script_runtime_source import digest, function_slice, ordered

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
FUNCTIONS = (
    'BattleClass::CalcBattleFieldParam()',
    'BattleClass::CheckCounter()',
    'BattleClass::CheckBattleEnd()',
    'BattleClass::CheckChrStatusInterval()',
    'BattleClass::CheckEnemyAutoAction(BTLACT&)',
    'BattleClass::CheckPlayerAutoCommand(BTLACT&)',
    'BattleClass::GetCommandQueue()',
    'BattleClass::AddCommandQueue(BTLACT&)',
    'BattleClass::AddMenuQueue(BTLACT&)',
    'BattleClass::CheckEnemyPosition()',
    'BattleClass::CheckMagicStatusInterval(BTLACT&, int)',
    'GameClass::GetMgcData(int)',
)


def main():
    raw = (ROOT.parent/SOURCE).read_bytes()
    if digest(raw) != PIN:
        raise ValueError('Original source changed')
    lines = raw.splitlines(keepends=True)
    functions, bodies = [], {}
    for name in FUNCTIONS:
        row, body = function_slice(lines, name)
        functions.append(row)
        bodies[name] = body
    ordered(bodies[FUNCTIONS[0]], ('local_68 = this + 0x11c;',
        'local_70 = this + 0x160;', 'GameClass::GetMgcData',
        'sVar8 = *(short *)(lVar12 + 0x2e);',
        'iVar11 = MATH_ABS', 'if (iVar11 < iVar16)',
        'if (iVar16 == 0 && iVar22 == 0)',
        'this + 0x14c', 'this + 0x150'), 'Song tables and timers')
    ordered(bodies[FUNCTIONS[1]], ('this + 0x7df0) & 0xfffffffe;',
        'pBVar7 + -0x14) = 100;', '0xfeffffff;',
        '0xff7fffff,', 'StartBattleScript', 'BattleScriptExec',
        'this + lVar8 + 0x34c) = 0;', '0xfffffdfe;'), 'Counter stores and guards')
    ordered(bodies[FUNCTIONS[2]], ('pBVar4[0xb4] & 0xc0',
        'pBVar4 + 0x14', 'if (iVar3 < 1)', 'EndBattleMenu',
        'else if (iVar2 < 1)', 'EndBattleMenu', 'uVar1 = 0;'), 'Living-side end query')
    ordered(bodies[FUNCTIONS[6]], ('this + 0x8058', 'this + 0x805c',
        'this + (long)iVar1 * 8 + 0x8060) = 0;',
        'this + 0x8058) = (iVar1 + 1) % 0xd;'), 'Physical queue pop')
    main_row, main_body = function_slice(lines, 'BattleClass::BattleScaduleMain()')
    # Expression order is checked separately: decompiler short-circuit syntax
    # places the held test in the same expression as the end/status calls.
    ordered(main_body, ('CalcBattleFieldParam(in_x0);',
        'CheckCounter(in_x0)', 'CheckBattleEnd(in_x0)',
        'CheckChrStatusInterval(in_x0)', 'in_x0 + (long)iVar14 * 8 + 0x8060) = 0;',
        'CheckEnemyAutoAction(in_x0,', 'StartBattleScript(in_x0,0,',
        'CheckEnemyPosition(in_x0)'), 'Main pre-turn service order')
    old = json.loads((ROOT/'reports/battle-script-runtime-source-manifest.json').read_bytes())
    if main_row != next(row for row in old['functions'] if row['name'] == main_row['name']):
        raise ValueError('Existing Main source slice changed')
    models = []
    authority = json.loads((ROOT/'reports/battle-timing-source-manifest.json').read_bytes())
    if authority['frozen_oracle_checkpoint'] != COMMIT:
        raise ValueError('Frozen timing checkpoint changed')
    for name in ('ffd/battle/scheduler.py', 'ffd/battle/status.py'):
        row = next(row for row in authority['files'] if row['source'] == name)
        if digest((ROOT/authority['source_snapshot']/name).read_bytes()) != row['sha256']:
            raise ValueError('Existing frozen model changed: '+name)
        models.append(dict(authority='reports/battle-timing-source-manifest.json',
                           snapshot=authority['source_snapshot'], **row))
    retail_source = 'Android/proper_obb/bsc.dat'
    retail = (ROOT.parent/retail_source).read_bytes()
    if digest(retail) != old['retail_input']['sha256']:
        raise ValueError('Original battle script changed')
    turn = retail[6795:6854]
    manifest = dict(source=SOURCE, sha256=PIN,
        starting_head='587b529938dd22a686f56492dc82ccdf2635c6e2',
        frozen_oracle_checkpoint=COMMIT, functions=functions, files=[], reused_models=models,
        reused_main_function=main_row,
        source_checks=['Strongest song per table, wrapping table sum, conditional regen timer reset',
            'Counter clear/reset writes precede guarded active counter work',
            'Battle end uses present/status/side, not HP as a substitute for death',
            'Physical command queue pop clears its cell and advances modulo13',
            'Main orders field calculation/death/counter/end/hold/status/tick/pop/gauge'],
        retail_turn=dict(source=retail_source, sha256=digest(retail),
            actor=5, script_id=48, bank=0, mode=4, pc=6795, end_offset=6854,
            code=turn.hex(), slice_sha256=digest(turn)),
        scope='Native first-turn corridor. Active counters, end transitions, active status '
              'and auto actions retain explicit callee boundaries. No whole scheduler/action '
              'promotion, new ARM vectors, altered expectations or moving sibling intake.')
    (ROOT/'reports/battle-turn-source-manifest.json').write_text(
        json.dumps(manifest, indent=2)+'\n', encoding='utf-8')
    print('Pinned12 original turn functions,5 source checks and enemy48 main packet; reused0.13.0 models. No new ARM vectors.')


if __name__ == '__main__':
    main()
