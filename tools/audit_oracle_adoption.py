"""Generate a per-subsystem intake review from immutable Oracle Git objects."""
from pathlib import Path
import json
import sys
sys.dont_write_bytecode=True
from battle_capability_census import R, ORACLE, SERAPH, git, sha, write

GAME = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
PRESENT = 'c0cc6681b255aace4c8695688b418df374d21897'
MENU = 'b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b'

# Decisions are reviewed integration recommendations, not automatic pin moves.
# ALREADY EQUIVALENT always names a bounded implemented slice.
ROWS = [
 ('Battle action layer', 'ADOPT NOW', GAME, 'ffd/battle/action.py', 'action_oracle_vectors', 'battle_resolution',
  'Core action model is unchanged since gameplay pin; consume existing whole-action contracts for missing child/reaction paths, rather than rediscovering each ability.'),
 ('Scheduler', 'ALREADY EQUIVALENT', GAME, 'ffd/battle/scheduler.py', 'battle_oracle_vectors', 'battle_resolution',
  'Existing ordinary ATB/sequence/wait route is integrated. No new upstream model delta; this does not certify all death/counter/monitor compositions.'),
 ('Status lifecycle', 'ADOPT NOW', GAME, 'ffd/battle/status.py', 'battle_oracle_vectors', 'battle_resolution',
  'Lifecycle authority already existed at gameplay pin. Missing song, dance, resistance/enchant and remaining status application paths are implementation gaps.'),
 ('Death / revival / result', 'ADOPT NOW', GAME, 'ffd/battle/death.py', 'battle_oracle_vectors', 'battle_resolution',
  'Existing KO/revive specimens remain valid; use established death scripts, transform and result contracts for the remaining generic branches.'),
 ('BSC VM and AI', 'ADOPT NOW', GAME, 'ffd/battle/bsc_exec.py', 'action_oracle_ai_vectors', 'battle_scripts',
  'Whole-action gameplay authority predates pin; many Seraph op/services are still bounded. Presentation hooks in ai vectors are recorded/idle, not GPU or live-resource proof. Live BG-effect stopping is not modelled here; inspect effect lifecycle contract before adoption.'),
 ('BSC ATTACK', 'ADOPT NOW', GAME, 'ffd/battle/script_attack.py', 'battle_oracle_vectors', 'battle_scripts',
  'Subops 0..5, target-copy prologue, formulas, modifiers and result flags are specified. Seraph only binds selected subpaths in exact scripts. Use corpus-attack and tnphys/tnmagic/tacast/bscatk vectors.'),
 ('Fusion', 'ADOPT NOW', GAME, 'ffd/battle/fusion.py', 'action_oracle_fusion_vectors', 'battle_resolution',
  'ARM whole-action Fusion authority already in gameplay pin. Learning F-Ability entries is not complete native Fusion execution; intake separately after shared action owners.'),
 ('Songs / dances', 'ADOPT NOW', GAME, 'ffd/battle/status.py', 'battle_oracle_vectors', 'battle_resolution',
  'CalcBattleFieldParam is ARM verified; sustained slots and interruption/payment must be integrated as a family. Count 15 direct records separately from five script-dependent records.'),
 ('Automatic actions', 'ADOPT NOW', GAME, 'ffd/battle/auto.py', 'battle_oracle_vectors', 'battle_resolution',
  'Confuse/Berserk ordinary owner is implemented. General Auto-battle and remembered targeting remain gaps. Only record_last_command was separately corrected at HEAD in 0.1.149.'),
 ('Battle start', 'ALREADY EQUIVALENT', GAME, 'ffd/battle/start.py', 'action_oracle_initbtl_vectors', 'battle_resolution',
  'Ordinary formation/start/initiative flow exercised by real route. Existing authority unchanged; no all-formation or whole-init vector promotion inferred.'),
 ('Battle end / rewards', 'ADOPT NOW', GAME, 'ffd/battle/victory.py', 'action_oracle_win_vectors', 'battle_resolution',
  'Ordinary victory/AP/EXP/item/result/field return integrated; defeat, Teleport and script-end branches should consume existing spec, not new RE.'),
 ('Battle menu', 'ADOPT NOW', MENU, 'ffd/battle/menu.py', 'battle_menu_vectors', 'battle_menu',
  'Native 0.22.1 menu authority supplies remembered targets, actor switching and Auto-battle. HEAD EndBattleMenu Memorandom delta is already adopted; submenu/cancel work since old contract must not be counted as still missing blindly.'),
 ('Equipment', 'ALREADY EQUIVALENT', PRESENT, 'ffd/menus/equip.py', 'menu_equip_vectors', 'equipment',
  'Existing field/battle equipment, auto equip and derive owners cover active route; compare any new branch against contract_equipment. No model delta from presentation pin.'),
 ('Field item / magic use', 'ALREADY EQUIVALENT', GAME, 'ffd/menus/use.py', 'menu_use_vectors', 'field_use',
  '0.20 authority postdates frozen gameplay, and is separately consumed by current item/magic menus. Equivalent only for admitted field-use slices; general menu coverage remains separate.'),
 ('Ability / Job / Formation menus', 'ADOPT NOW', GAME, 'ffd/menus/ability.py', 'menu_ability_vectors', 'menus_ability',
  '0.21 native menu contracts available. Live journal exercises equipment, not a completed Job/Ability/Formation UI. Implement existing rules when returning to progression integration.'),
 ('Help screen', 'ALREADY EQUIVALENT', MENU, 'ffd/menus/help.py', 'menu_help_vectors', 'help',
  'Native help contract already consumed to pass earlier live Map301 boundary. Keyboard widget/font seams remain explicit.'),
 ('Field event VM', 'ADOPT NOW', GAME, 'ffd/field/flow_ops.py', 'field_flow_vectors', 'events',
  'Most VM authority frozen at 0.13. New committed 0x96 SetScreenFilter has 22-byte payload, replacing stale 11-byte AnimConfig. Adopt as its own field batch with screen owner; do not globally move gameplay pin.'),
 ('Battle / field handoff', 'ALREADY EQUIVALENT', GAME, 'ffd/field/handover.py', 'field_handover_vectors', 'battle_resolution',
  'Ordinary event/random encounter and result/reload route is active. Model unchanged; script-end/Teleport composition not covered by ordinary victory proof.'),
 ('Field chip flags', 'ADOPT NOW', GAME, 'ffd/field/chips.py', 'field_chips_vectors', 'maps',
  '0.23 chip block, attribute overrides, terrain battle background and palette animation replace old assumptions. Review local imported subsets before replacing collision/draw owners.'),
 ('Field draw order', 'ADOPT NOW', PRESENT, 'ffd/field/draw_order.py', 'draw_order_vectors', 'maps',
  '0.26 SortIndexOfChara gives exact cell/actor weights. Consume separately from BSC actor-order handling; retain PC render evidence.'),
 ('Field map drawing', 'REVIEW ONLY', PRESENT, 'ffd/field/map_draw.py', 'map_draw_vectors', 'maps',
  '0.28 exact DrawMapChips/DrawPrimitive GL stream exists. Whole adoption needs shared PC renderer integration; no battle census prerequisite.'),
 ('Field character drawing', 'REVIEW ONLY', PRESENT, 'ffd/field/chara_draw.py', 'chara_draw_vectors', 'maps',
  '0.29 DrawChara authority adds culling/shadows/wading/trails. Plan a separate field rendering intake, preserving active PC font/scaling behavior.'),
 ('Field view / camera', 'REVIEW ONLY', PRESENT, 'ffd/field/field_view.py', 'field_view_vectors', 'maps',
  '0.32 perspective/look-at/fog and 3D far-plane rules are mature GL-call authority; integrate separately from current integer-scaled PC world view.'),
 ('Backdrop', 'REVIEW ONLY', PRESENT, 'ffd/field/backdrop.py', 'field_view_vectors', 'maps',
  '0.32 far tiling, scroll unwrap and BG-layer animation are mature. Requires view/object draw integration, not unrelated battle changes.'),
 ('Full-screen field effects', 'ADOPT NOW', PRESENT, 'ffd/field/screen_draw.py', 'field_view_vectors', 'maps',
  '0.32 fades/wipes/filter/flash/encounter draw contracts can replace scoped approximations. Pair 0x96 flow and filter drawing in a separate field milestone.'),
 ('Effect object drawing', 'REVIEW ONLY', PRESENT, 'ffd/effects/obj_draw.py', 'field_view_vectors', 'effects',
  '0.32 object trails/alpha/order/controller GL draw available. Not proof that all current PC raster/effect orientations match Android GPU; separate renderer adoption.'),
 ('Battle presentation / party models', 'REVIEW ONLY', PRESENT, 'ffd/battle/player_model.py', 'player_model_vectors', 'battle_presentation',
  '0.25 playback/model authority plus texture/GL work can replace further local approximations. Existing per-family native/render evidence remains valid and untouched.'),
 ('Save / progression / shops', 'ALREADY EQUIVALENT', GAME, 'ffd/jobs/progression.py', 'job_oracle_vectors', 'job_progression',
  'EXP/AP/job and shop models unchanged; live route uses native persistence and deterministic PC journals. Android save format authority exists, but original save.bin I/O is not equivalent to PC replay saves and remains REVIEW ONLY.'),
 ('Original Android save interchange', 'REVIEW ONLY', GAME, 'ffd/formats/android_save.py', 'save_record_vectors', 'saves',
  'Record/suspend/slot-summary contracts mature since 0.12. Preserve real PC saves; no need to switch formats for census. Unnamed system-header fields are genuine nonblocking original residue.'),
]

def main():
    repo=R.parent/'Python'
    assert git(repo,'rev-parse','HEAD').decode().strip()==ORACLE
    pins={}
    rows=[]
    def pin(path):
        if path not in pins:
            raw=git(repo,'show',ORACLE+':'+path)
            pins[path]=dict(path=path,commit=ORACLE,git_blob=git(repo,'rev-parse',ORACLE+':'+path).decode().strip(),sha256=sha(raw))
        return path
    available=set(git(repo,'ls-tree','-r','--name-only',ORACLE).decode().splitlines())
    for name,decision,base,model,fixture,spec,note in ROWS:
        paths=[model,'tests/fixtures/'+fixture+'.json','docs/formats/'+spec+'.md']
        # Some menu specifications use a distinct documented filename.
        if name=='Ability / Job / Formation menus':paths[-1]='docs/formats/ability_job.md'
        paths=[pin(p) for p in paths if p in available]
        assert model in paths and len(paths)>=2,(name,paths)
        old=git(repo,'ls-tree',base,'--',model).decode().strip()
        old_blob=old.split()[2] if old else None
        rows.append(dict(subsystem=name,decision=decision,comparison_pin=base,model_changed=old_blob!=pins[model]['git_blob'],
            current_model_blob=pins[model]['git_blob'],previous_model_blob=old_blob,evidence=paths,assessment=note))
    for path in ['docs/development/contract_ffseraph_battle_core.md','docs/development/contract_ffseraph_event_vm.md',
        'docs/development/contract_ffseraph_saves.md','docs/development/contract_battle_menu.md','docs/development/contract_equipment.md',
        'docs/development/contract_field_use.md','docs/development/contract_ability_job.md','docs/development/contract_battle_handover.md',
        'docs/reverse_engineering/unresolved_questions.md','ffd/bsc/vm.py','ffd/bsc/opcodes.py','ffd/bsc/disasm.py',
        'ffd/battle/physical.py','ffd/battle/magic.py','ffd/shops/model.py','tools/battle_census.py','ffd/bsc/census.py',
        'ffd/field/census.py','tools/battle_oracle.py','tools/action_oracle.py','docs/development/conformance_vectors.md']:
        pin(path)
    result=dict(date='2026-10-30',seraph_head=SERAPH,oracle_head=ORACLE,oracle_version='0.32.0',
        policy='Committed Git objects only; dirty 0.33.0 tree excluded. Decisions authorize proposed consumption, not pin replacement or implemented coverage.',
        current_pins=dict(gameplay=GAME,presentation=PRESENT,menu=MENU,memorandom=ORACLE,map_name='scoped multiple committed blobs; upstream-review-0.1.150.json'),
        subsystems=rows,source_pins=list(pins.values()),
        blockers=dict(selected_target_owner=[],nonblocking_residue=['Some system-save header fields remain unnamed.',
            'Normal entry point for command47 is not established by retail static census; no need to admit it.',
            'Original specification and fixture seams must be preserved: AI presentation callbacks are not full rendering conformance.']))
    write(R/'reports/oracle-adoption-audit.json',result)
    lines=['# FFOracle adoption audit — 2026-10-30','',
        f'FFSeraph `{SERAPH}` (0.1.150), FFOracle committed `{ORACLE}` (0.32.0). Uncommitted 0.33.0 work is excluded. No pins move in this audit.','',
        'Most battle mechanics are already present at the frozen 0.13.0 gameplay commit. The main gap is consumption/integration, not newer combat RE. Newer committed work concentrates on menus and presentation.','',
        '| Subsystem | Decision | Authority delta and integration scope |','|---|---|---|']
    for row in rows:
        delta='Changed/new model since comparison pin. ' if row['model_changed'] else 'Same model as comparison pin. '
        lines.append(f'| {row["subsystem"]} | {row["decision"]} | {delta}{row["assessment"]} |')
    lines += ['', 'ALREADY EQUIVALENT is scoped to the named active slices; it is not a full subsystem certification. ADOPT NOW means ready for bounded implementation, not adopted by this review. REVIEW ONLY denotes integration scope/cost, never uncertainty about already-verified original rules. No selected capability is BLOCKED by original behavior.', '',
        'Exact model/spec/vector Git blob IDs and SHA-256, comparison commits and all decisions are in `oracle-adoption-audit.json`. Fixture authority is reviewed here; no new fixture execution or ARM-call totals are claimed.', '',
        'Existing gameplay/presentation/menu pins stay separate. The later Memorandom correction and map-name intake remain scoped exceptions. Preserve desktop keyboard, pixel font, integer scaling and original saved journal metrics when comparing newer UI/GL contracts.', '']
    (R/'reports/oracle-adoption-audit.md').write_text('\n'.join(lines),encoding='utf-8',newline='\n')
    print(f'{len(rows)} subsystem decisions; {len(pins)} immutable source/spec/fixture pins')

if __name__=='__main__':main()
