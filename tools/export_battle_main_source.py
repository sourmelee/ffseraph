"""Pin the reached BattleMain controls, wait gate and neutral ownership tail."""
from pathlib import Path
import hashlib
import json
import subprocess

ROOT = Path(__file__).resolve().parents[1]
SOURCE = 'Decomp/Functions/libjniproxy_c.c'
PIN = '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
MODEL_SNAPSHOT = 'build/battle-main-0.13.0'
MODEL_SOURCE = 'ffd/battle/screen.py'
MODEL_PIN = 'a07ee3e87546f336db5d9bee3ee93840851fc6f1a8aef08e45c34c00e274213d'
MODEL_BYTES = 5508
FUNCTIONS = (
    'BattleClass::BattleScene()',
    'GameClass::run(MtxGraphics3D*)',
    'GameClass::MainFunc()',
    'BattleClass::BattleMain()',
    'MenuWidget::Update()',
    'JobsMenuItemListControl::Update()',
    'JobsMenuButton::Update()',
    'MenuItem::CalcScrollMin()',
    'GetTouchInfo()',
    'MtxTouchPanel::CalcMoveLength(int)',
    'BattleClass::CheckEscape()',
    'BattleClass::IsBtlWait()',
    'MtxObjManager::IsObjMoving()',
    'MtxEfcManager::IsPlaying()',
    'MtxEfcManager::IsNotCheckPlaying()',
    'BattleClass::StatusDispExec()',
    'MtxAnmCtrl::Exec()',
    'MtxAnmManager::Exec()',
    'MtxObjCtrl::Exec()',
    'MtxObjManager::Exec()',
    'MtxEfcEventCtrl::Initialize()',
    'MtxEfcManager::Exec(MtxEfcEventCtrl*)',
    'MtxParticleManager::Exec()',
    'BattleClass::ShakeExec(int*)',
    'BattleClass::BtlBgExec()',
    'BattleClass::ScreenEffectExec(int*)',
    'PaletteCtrlClass::PaletteExec()',
    'PaletteCtrlClass::PaletteSync()',
)


def ordered(body, snippets, name):
    position = 0
    for snippet in snippets:
        position = body.find(snippet, position)
        if position < 0:
            raise ValueError(f'{name}: missing or reordered original source: {snippet}')
        position += len(snippet)


def source_checks(bodies):
    ordered(bodies['BattleClass::BattleMain()'], (
        '*(undefined8 *)(in_x0 + 0xd4) = 0;',
        '*(undefined8 *)(in_x0 + 0xdc) = 0;',
        'MenuWidget::Update();',
        'uVar4 = CheckEscape();',
        'uVar4 = IsBtlWait(in_x0)',
        'BattleScadule(in_x0);',
        'StatusDispExec(in_x0);',
        'MtxAnmManager::Exec(this_00);',
        'MtxObjManager::Exec(this_01);',
        'MtxEfcEventCtrl::Initialize((MtxEfcEventCtrl *)local_a0);',
        'MtxEfcEventCtrl::Initialize((MtxEfcEventCtrl *)local_a0);',
        'MtxEfcManager::Exec(pMVar5,(MtxEfcEventCtrl *)local_a0);',
        'MtxParticleManager::Exec(this_02);',
        'ShakeExec(pBVar6,(int *)(in_x0 + 0x100));',
        '*(undefined4 *)(lVar14 + 0x3c) = 0;',
        'BtlBgExec(in_x0);',
        'PaletteCtrlClass::PaletteExec((PaletteCtrlClass *)(*g_myApplet + 0x180));',
        '*(int *)in_x0 = *(int *)in_x0 + 1;',
    ), 'BattleMain controls / complete tail')
    ordered(bodies['BattleClass::CheckEscape()'], (
        'if (*(int *)(in_x0 + 0x6dfc) != 2)',
        'return 0;',
        'lVar11 = *(long *)(*(long *)(*(long *)(in_x0 + 0x6e40) + 0xb0) + 0x18);',
    ), 'CheckEscape phase gate')
    ordered(bodies['BattleClass::IsBtlWait()'], (
        'if (*(int *)(this + 0x7df8) < 1)',
        '*(uint *)(this + 0x7df4) = uVar3 & 0xfffffffd;',
        'uVar8 = 1;',
        '*(int *)(this + 0x7df8) = *(int *)(this + 0x7df8) + -1;',
        'MtxObjManager::IsObjMoving(this_00);',
        'MtxEfcManager::IsPlaying(this_01);',
    ), 'IsBtlWait timer / real manager query order')
    ordered(bodies['MenuWidget::Update()'], (
        'in_x0[8] = 0;',
        '*(undefined4 *)(in_x0 + 9) = 0;',
        '*(undefined1 *)(in_x0 + 3) = 0;',
        '(**(code **)(*(long *)plVar9[2] + 0x58))();',
    ), 'MenuWidget result reset / active-item updates')
    ordered(bodies['BattleClass::StatusDispExec()'], (
        'if (pBVar6[-0x648] != (BattleClass)0x0)',
        '*(undefined4 *)(lVar8 + 200) = 0;',
        'uVar1 = *(uint *)(lVar8 + 0x174) & 0xfffffffc;',
        '*(uint *)(lVar8 + 0x174) = uVar1;',
    ), 'StatusDisp present-owner neutral stores')
    ordered(bodies['MtxObjCtrl::Exec()'], (
        'if (this[0x1a] != (MtxObjCtrl)0x0)',
        'vector3::Add((vector3 *)(this + 0xb8),(vector3 *)(this + 0x34));',
        'uVar2 = color4f::ToRGBA((color4f *)(this + 0x44));',
        '*(undefined4 *)(this + 0xd4) = uVar2;',
        'if (this[0x178] != (MtxObjCtrl)0x0)',
        'MtxAnmCtrl::Exec((MtxAnmCtrl *)(this + 0x70));',
        '*(int *)(this + 0x1b0) = *(int *)(this + 0x1b0) + 1;',
    ), 'Object cache / embedded clock / wrapping counter')
    return [
        'BattleMain controls precede the complete neutral ownership/screen/palette/counter tail',
        'CheckEscape phase0 returns before reading the escape control',
        'IsBtlWait decrements a positive timer and still suspends that frame; manager queries follow',
        'MenuWidget resets results and invokes updates for active owned items',
        'StatusDisp writes neutral object work for every present actor before object execution',
        'Object cache precedes movement and embedded execution; object counter always increments when called',
    ]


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
    expected_files = [dict(source=MODEL_SOURCE, bytes=MODEL_BYTES, sha256=MODEL_PIN)]
    model_path = ROOT / MODEL_SNAPSHOT / MODEL_SOURCE
    manifest_path = ROOT / 'build/battle-main-model-manifest.json'
    # Restore a missing snapshot from the exact committed Git object only.
    # Existing inputs are verified below and never silently replaced.
    if not model_path.exists():
        sibling = ROOT.parent / 'Python'
        model = subprocess.check_output(['git', '-c', 'safe.directory='+sibling.as_posix(),
            '-C', str(sibling), 'show', COMMIT+':'+MODEL_SOURCE])
        if len(model) != MODEL_BYTES or hashlib.sha256(model).hexdigest() != MODEL_PIN:
            raise ValueError('Committed0.13.0 screen.py differs from the pinned release input')
        model_path.parent.mkdir(parents=True, exist_ok=True)
        model_path.write_bytes(model)
    if not manifest_path.exists():
        manifest_path.write_text(json.dumps(dict(frozen_oracle_checkpoint=COMMIT,
            source_snapshot=MODEL_SNAPSHOT, files=expected_files), indent=2)+'\n', encoding='utf-8')
    model_manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
    if (model_manifest.get('frozen_oracle_checkpoint') != COMMIT or
            model_manifest.get('source_snapshot') != MODEL_SNAPSHOT or
            model_manifest.get('files') != expected_files):
        raise ValueError('Previously frozen committed0.13.0 screen manifest changed')
    model = (ROOT / MODEL_SNAPSHOT / MODEL_SOURCE).read_bytes()
    if len(model) != MODEL_BYTES or hashlib.sha256(model).hexdigest() != MODEL_PIN:
        raise ValueError('Previously frozen committed0.13.0 screen.py changed')
    manifest = dict(
        source=SOURCE, sha256=PIN, functions=functions,
        frozen_oracle_checkpoint=COMMIT,
        reused_model_authority='reports/battle-timing-source-manifest.json',
        reused_control_authority='reports/battle-initiative-fixtures.json',
        source_snapshot=model_manifest['source_snapshot'],
        files=model_manifest['files'], source_checks=checks,
        arm_scope=dict(existing_screen_records=40, new_vectors=0,
                       whole_battle_main_verified=False),
        native_scope=dict(
            completed_main_frames=[4285, 4286, 4287, 4288, 4289],
            retained_frame=4290, retained_before='BattleScadule',
            phase=0, wait_timer=0, wait_flags=0,
            scene_counter=16, completed_main_counter=5,
            actor_clocks=[6, 6], object_executions=[6, 6],
            scheduler_passes=0, random_draws=0,
            phase0_message_executed=False, full_battle_hud_draw_verified=False),
        evidence='Original controls/wait gate and complete reached neutral BattleMain '
        'ownership tail; reuse frozen0.13.0 authority without sibling intake. '
        'The screen implementation consumes 40 existing isolated ARM screen records '
        'with their expected outputs preserved; whole BattleMain is not ARM-verified. '
        'Source-order checks are source-derived contracts, not new ARM vectors. '
        'Five Main wait frames complete; retain the sixth before BattleScadule. '
        'No phase0 message, action/script scheduler or full HUD/menu drawing parity claim.')
    (ROOT / 'reports/battle-main-source-manifest.json').write_bytes(
        (json.dumps(manifest, indent=2) + '\n').encode('utf-8'))
    print(f'Pinned {len(functions)} original caller/controls/wait/manager/screen/palette '
          'function slices, six source-order checks and the existing committed0.13.0 '
          'screen.py; 40 existing ARM screen expectations preserved, no new sibling intake, '
          'vectors or expected-output changes.')


if __name__ == '__main__':
    main()
