"""Pin the original scheduler startup path at the existing FFOracle checkpoint."""
from pathlib import Path
import hashlib
import json

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
STARTING_HEAD = 'bb0229fa168569f2cc54393cef6c49a7c9db45bc'
FIXTURE = 'build/map-transition-oracle-source/battle_oracle_vectors.json'
FIXTURE_PIN = '110ecec1b9354f9f135f8e462fff848668a112ce884fd52f5de4e87fecb166ae'
MODEL = 'ffd/battle/scheduler.py'
MODEL_PIN = '9ed627e9827a481553586d8f0d31c1cb8c0ee86aa018f302e93c23832f652762'
MODEL_BYTES = 19356
FUNCTIONS = (
    'BattleClass::BattleScadule()',
    'BattleClass::CheckActionWait()',
    'BattleClass::DamageActionExec()',
    'BattleClass::ReflectionDamage()',
    'BattleClass::StartTopMessage(char const*, int)',
    'BattleClass::TopMessageExec()',
    'BattleClass::TopMessageDraw(MtxGraphics3D*)',
    'BattleClass::SetChrWaitAnim(BTLACT&)',
    'BattleClass::SetChrStatusDisp(BTLACT&)',
    'BattleClass::SetChrStatusNoDisp(BTLACT&)',
    'MtxAnmCtrl::SetAnimeID(int)',
    'BattleClass::BattleMain()',
    'BattleClass::CheckEscape()',
    'GameClass::GetSystemMessage(int)',
    'GameClass::StrParseMessageOneLine(char const*)',
    'BattleClass::BattleMenuExec()',
)


def ordered(body, snippets, name):
    position = 0
    for snippet in snippets:
        position = body.find(snippet, position)
        if position < 0:
            raise ValueError(f'{name}: missing or reordered original source: {snippet}')
        position += len(snippet)


def source_checks(bodies):
    driver = bodies['BattleClass::BattleScadule()']
    ordered(driver, (
        'uVar5 = DamageActionExec(this);',
        'this[0x7db4]',
        'uVar5 = ReflectionDamage(this)',
        'this + lVar9 + 0x8138',
        'this + 0x81c0',
        'this + 0x81d4',
        'if (iVar7 < *(int *)(this + 0x8130))',
        '*(int *)(this + 0x8130) = iVar7;',
        'uVar5 = ChrActionExec(this);',
        'uVar5 = BattleScriptExec(this);',
        '*(uint *)(this + 0x7dec) & 0xffffbfff',
        'switch(*(uint *)(this + 0x6dfc))',
    ), 'Damage/apply/sequence/phase driver order')
    ordered(bodies['BattleClass::CheckActionWait()'], (
        'iVar4 = -1;',
        'this + lVar6 + 0x8138',
        'this + (ulong)uVar2 * 0x840 + 0x7b0',
        '* 0x20 +',
        '(ulong)uVar2 * 0x840 + 0x6b4',
        'lVar6 != 0x34',
        'this + 0x81c0',
        'this + 0x81d4',
        'pBVar7 = pBVar7 + 0x2c;',
        'if (iVar4 < *(int *)(this + 0x8130))',
        '*(int *)(this + 0x8130) = iVar4;',
        'return bVar3;',
    ), 'Pure query covers all pending and script sequences; only lowers current')
    ordered(driver, (
        'uVar2 = *(uint *)(this + 0x7de8);',
        'if ((uVar2 & 1) == 0)',
        'iVar7 = 0x10a;',
        'iVar7 = 0x10b;',
        'iVar7 = 0x109;',
        'GameClass::GetSystemMessage((GameClass *)*g_myApplet,iVar7)',
        'StartTopMessage(this,pcVar6,0x1e);',
        '*(uint *)(this + 0x7df4) | 0x100',
        'if (*(int *)(this + 0x7d70) == -1)',
        '*(int *)(this + 0x7de4) * 0x28',
        '*(undefined8 *)(this + 0x6e04) = 0;',
        '*(undefined8 *)(this + 0x6dfc) = uVar11;',
    ), 'Phase0 message priority, real duration30, fallback40 and wide phase stores')
    phase1 = driver[driver.index('case 1:'):driver.index('case 2:')]
    if phase1.count('SetChrWaitAnim(') != 13:
        raise ValueError('Phase1 no longer visits exactly thirteen present-actor slots')
    ordered(phase1, tuple(
        f'SetChrWaitAnim(this,(BTLACT *)(this + 0x{offset:x}));'
        for offset in (0x1a8, 0x9e8, 0x1228, 0x1a68, 0x22a8, 0x2ae8,
                       0x3328, 0x3b68, 0x43a8, 0x4be8, 0x5428, 0x5c68, 0x64a8)
    ) + ('uVar11 = 2;',), 'Phase1 present-actor order and phase2 request')
    ordered(bodies['BattleClass::StartTopMessage(char const*, int)'], (
        'this[0x7c6c] = (BattleClass)0x1;',
        '__strcpy_chk(this + 0x7c6d,param_1,0x100);',
        '*(int *)(this + 0x7d70) = param_2;',
        '*(undefined4 *)(this + 0x7d74) = 0xffffffff;',
        'if (0 < param_2)',
        '*(int *)(this + 0x7de4) * param_2',
        'MATH_MAX(1,iVar1 >> 4)',
    ), 'Bounded owned message with positive-duration signed scaling')
    ordered(bodies['BattleClass::BattleMain()'], (
        'uVar4 = CheckEscape();',
        'uVar4 = IsBtlWait(in_x0)',
        'BattleScadule(in_x0);',
        'in_x0[0x7c6c]',
        'iVar3 = *(int *)(in_x0 + 0x7d70)',
        '*(int *)(in_x0 + 0x7d70) = iVar3 + -1',
        'StatusDispExec(in_x0);',
    ), 'Main wait before scheduler; same-frame message timer before ownership tail')
    ordered(bodies['BattleClass::BattleMain()'], (
        'if (in_x0[0x7d78] == (BattleClass)0x0)',
        '(in_x0[0x6e0c] != (BattleClass)0x0)',
        '*(int *)(in_x0 + 0x6dfc) == 2',
        'if (in_x0[0x6e0d] == (BattleClass)0x0)',
        'iVar3 = *(int *)(in_x0 + 0x7fe8);',
        'if (iVar3 != *(int *)(in_x0 + 0x7fec))',
        'pBVar7 = *(BTLACT **)(in_x0 + (long)iVar3 * 8 + 0x7ff0);',
        '*(undefined8 *)(in_x0 + (long)iVar3 * 8 + 0x7ff0) = 0;',
        '*(int *)(in_x0 + 0x7fe8) = (iVar3 + 1) % 0xd;',
        'StartBattleMenu(in_x0,pBVar7);',
        'BattleMenuExec(in_x0);',
    ), 'Main phase2 inactive command menu skips an equal empty queue without a pop')
    ordered(bodies['BattleClass::CheckEscape()'], (
        'if (*(int *)(in_x0 + 0x6dfc) != 2)',
        'return 0;',
        '*(long *)(*(long *)(*(long *)(in_x0 + 0x6e40) + 0xb0) + 0x18)',
        "*(char *)(lVar11 + 0x12) == '\\0'",
        'if ((uVar10 & 1) == 0)',
        'return 0;',
    ), 'Phase2 escape button is an inlined owned-list query; neutral off guard')
    ordered(bodies['MtxAnmCtrl::SetAnimeID(int)'], (
        '*(int *)(this + 0x84) = param_1;',
        '*(undefined4 *)(this + 0x88) = 0;',
    ), 'Wait-pose selection resets phase without changing animation rate')
    ordered(bodies['BattleClass::TopMessageDraw(MtxGraphics3D*)'], (
        'GameClass::DrawWindow((GameClass *)*g_myApplet,param_1,0,0,0x280,0x20,0xa0);',
        'GameClass::SetColor((GameClass *)*g_myApplet,-1);',
        'iVar2 = *(int *)(this + 0x7d74);',
        'if (iVar2 < 1)',
        'iVar2 = 0x140;',
        'iVar3 = 0x12;',
        'GameClass::DrawString(this_00,param_1,(char *)(this + 0x7c6d),iVar2,0x10,iVar3);',
    ), 'Plain top-message window/white color/centered text; icon branch remains separate')
    return [
        'Damage/apply gates precede sequence arbitration and phase dispatch',
        'CheckActionWait scans thirteen pending entries and all declared frames; '
        'no present/count gate and current sequence only lowers',
        'Phase0 uses preemptive/sneak/back priority; actual StartTopMessage duration30 '
        'is separate from the unset-timer duration40 fallback',
        'Phase1 calls original wait animation for present actors in slot0..12 order '
        'before its phase2/step0 wide store',
        'StartTopMessage owns a bounded NUL string, active byte and timer marker; '
        'only positive durations scale by message unit',
        'Main polls wait before scheduling, then updates a newly started top message '
        'later on the same frame before the existing ownership tail',
        'Main command menus are gated by bottom message, enable and phase2; '
        'inactive/equal queue heads skip the pop, while active/nonempty paths '
        'retain before BattleMenuExec or native pop/StartBattleMenu',
        'CheckEscape neutral phase2 returns from the actual unselected button/clear '
        'control flag path; no nonexistent GetListItem function is fabricated',
        'SetAnimeID changes sequence and phase only; phase1 reuses the original owner',
        'Plain TopMessageDraw uses window0,0,640,32 alpha160 and white centered '
        'text at320,16; icon-marker>=1 and desktop font rasterization remain separate',
    ]


def fixture_classification():
    raw = (ROOT / FIXTURE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != FIXTURE_PIN:
        raise ValueError('Previously frozen battle fixture changed')
    records = json.loads(raw)['cases']
    query = [(i, row) for i, row in enumerate(records) if row['case'] == 'actwait']
    driver = [(i, row) for i, row in enumerate(records) if row['case'] == 'scadule']
    if [i for i, _ in query] != list(range(522, 530)) or len(driver) != 16:
        raise ValueError('Existing isolated query/frame-driver inventory changed')
    for _, row in query:
        expected = row['expect']
        if (row['routine'] != 'BattleClass::CheckActionWait' or
                expected['rand_used'] != 0 or expected['hooks'] or
                expected.get('hook_args', []) or expected['queues'] is not None or
                expected['extra'] or set(expected['bcx']) - {'seq'}):
            raise ValueError('Action-wait query gained a non-query output')
        for actor in expected['actors'].values():
            if actor['b'] or actor['member'] not in (None, []):
                raise ValueError('Action-wait query unexpectedly mutates an actor/member')
    if any('StartTopMessage' in row['expect']['hooks'] for _, row in driver):
        raise ValueError('Existing frame-driver startup coverage changed')
    return dict(
        source=FIXTURE, sha256=FIXTURE_PIN,
        isolated_query=dict(family='actwait', records=8, case_indices=[i for i, _ in query],
                            scope='Complete native image query with return/RNG/hooks/ownership comparisons'),
        frame_driver=dict(family='scadule', records=16, promoted=0, pending=16,
                          scope='These cases require damage/apply/action/script/phase2/result handlers; '
                          'none reaches an initiative message. Keep all sixteen pending.'),
    )


def main():
    raw = (ROOT.parent / SOURCE).read_bytes()
    if hashlib.sha256(raw).hexdigest() != PIN:
        raise ValueError('Pinned original decompile changed')
    lines = raw.splitlines(keepends=True)
    functions, bodies = [], {}
    for name in FUNCTIONS:
        marker = ('// ' + name).encode('utf-8')
        matches = [i for i, line in enumerate(lines) if line.strip() == marker]
        if len(matches) != 1:
            raise ValueError(f'Expected exactly one original function marker: {name}')
        first = matches[0]
        last = next(i for i in range(first + 1, len(lines))
                    if lines[i].rstrip(b'\r\n') == b'}')
        body = b''.join(lines[first:last + 1])
        functions.append(dict(name=name, first_line=first + 1, last_line=last + 1,
                              sha256=hashlib.sha256(body).hexdigest()))
        bodies[name] = body.decode('utf-8')
    checks = source_checks(bodies)
    # Reuse the exact previously frozen scheduler model. There is no sibling
    # read, snapshot overwrite, model intake or expected-output transformation.
    authority = json.loads((ROOT / 'reports/battle-timing-source-manifest.json').read_text(encoding='utf-8'))
    expected_model = dict(source=MODEL, bytes=MODEL_BYTES, sha256=MODEL_PIN)
    model = next((row for row in authority['files'] if row['source'] == MODEL), None)
    if authority['frozen_oracle_checkpoint'] != COMMIT or model != expected_model:
        raise ValueError('Previously frozen scheduler authority changed')
    model_raw = (ROOT / authority['source_snapshot'] / MODEL).read_bytes()
    if len(model_raw) != MODEL_BYTES or hashlib.sha256(model_raw).hexdigest() != MODEL_PIN:
        raise ValueError('Previously frozen committed scheduler.py changed')
    classification = fixture_classification()
    manifest = dict(
        source=SOURCE, sha256=PIN, functions=functions,
        starting_head=STARTING_HEAD, frozen_oracle_checkpoint=COMMIT,
        reused_model_authority='reports/battle-timing-source-manifest.json',
        reused_contract_authority='reports/battle-core-contract-0.13.0-manifest.json',
        reused_main_authority='reports/battle-main-source-manifest.json',
        reused_appearance_authority='reports/battle-appearance-source-manifest.json',
        reused_render_authority='reports/battle-render-source-manifest.json',
        reused_model=dict(source_snapshot=authority['source_snapshot'], file=expected_model),
        files=[], source_checks=checks, vector_classification=classification,
        arm_scope=dict(existing_query_records=8, new_vectors=0,
                       frame_driver_promoted=0, whole_scheduler_verified=False),
        native_scope=dict(starting_frame=4290, phase_handlers=[0, 1],
                          damage_gate='Only the original BC+7db0==0 immediate idle branch',
                          reflection_gate='Unexecuted while actual BC+7db4==0; otherwise retain',
                          busy_action_script_execution='Retain before the original callee',
                          phase2_scheduler='Retain before BattleScaduleMain',
                          full_battle_hud_draw_verified=False),
        evidence='Original idle startup driver, bounded message duration/timer, '
        'phase1 native wait owners and neutral phase2 escape/list guards. '
        'Eight existing isolated ARM CheckActionWait records are the only query '
        'promotion; all sixteen frame-driver records and all150 whole actions '
        'remain pending. Source-derived startup contracts do not constitute '
        'whole-scheduler ARM verification. No new sibling/model/vector intake '
        'or expected-output changes; BattleMenuExec is caller/boundary evidence, '
        'not a full command-menu port. Plain TopMessageDraw window/color/geometry '
        'is source-derived; desktop font is a presentation seam and icon drawing '
        'remains an explicit boundary. BattleDraw caller authority is reused, '
        'not a new whole HUD/Android raster parity claim.')
    (ROOT / 'reports/battle-scheduler-start-source-manifest.json').write_bytes(
        (json.dumps(manifest, indent=2) + '\n').encode('utf-8'))
    print(f'Pinned {len(functions)} original startup/query/message/wait-owner/caller '
          f'function slices and {len(checks)} source checks; reused frozen 0.13.0 '
          'scheduler.py. Classified 8 existing actwait queries and 16 still-pending '
          'scadule records; no new vectors, models or expected-output changes.')


if __name__ == '__main__':
    main()
