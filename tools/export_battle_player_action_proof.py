"""Verify frozen authority and pin source for the live player-action milestone."""
from pathlib import Path
import hashlib,json,subprocess
from export_battle_script_runtime_source import function_slice
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    prior=json.loads((ROOT/'reports/battle-controls-fixtures.json').read_bytes())
    for row in prior['frozen_fixtures']+prior['models']:
        assert sha(ROOT/row['path'])==row['sha256'],row['path']
    for folder,value in prior['import_manifests'].items():
        assert sha(ROOT/'build'/folder/'manifest.json')==value,folder
    source=ROOT.parent/prior['original_source']['path']
    assert sha(source)==prior['original_source']['sha256']
    auto=ROOT/'build/battle-targets-0.13.0/ffd/battle/auto.py'
    assert sha(auto)=='fbeedd4c9e0578e06fca4b907301d2ca0057610ab77c5a9dc236aec5aad436df'
    names=['BattleClass::ChrActionStart(BTLACT&)',
        'BattleClass::CheckInvokeFusion(BTLACT&, int, int)',
        'GameClass::LoadFusionData(char*)','GameClass::IsMagicLearn(MEMBER_STATUS&, int)',
        'GameClass::IsUseMagic(MEMBER_STATUS&, int)','MenuClass::IsBothHand(int, int)',
        'BattleClass::MovePos(BTLACT&, int, int, int, int)',
        'MtxObjCtrl::SetMove(float, float, float, int, int)',
        'BattleClass::ChrActionAttack(BTLACT&)','BattleClass::CheckEnemyPosition()']
    lines=source.read_bytes().splitlines(keepends=True)
    rows=[function_slice(lines,name)[0] for name in names]
    siblings={}
    for name in ['Python','Engine']:
        git=['git','-C',str(ROOT.parent/name)]
        siblings[name]=dict(head=subprocess.check_output(git+['rev-parse','HEAD'],text=True).strip(),
            status=subprocess.check_output(git+['status','--porcelain'],text=True))
    models=list(prior['models'])
    if not any(r['path']==auto.relative_to(ROOT).as_posix() for r in models):
        models.append(dict(path=auto.relative_to(ROOT).as_posix(),sha256=sha(auto),origin='existing frozen0.13.0 targets snapshot'))
    proof=dict(version='0.1.81',starting_head='ed83887d731a77aeba145664d1692dd8c7b90313',
        oracle_checkpoint=prior['oracle_checkpoint'],inherited_evidence='reports/battle-controls-fixtures.json',
        frozen_fixtures=prior['frozen_fixtures'],import_manifests=prior['import_manifests'],models=models,
        original_source=dict(path=source.relative_to(ROOT.parent).as_posix(),sha256=sha(source),functions=rows),
        retail_inputs=[dict(path=p,sha256=sha(ROOT.parent/p)) for p in ['Android/proper_obb/boot_data.dat','Android/proper_obb/chara_set.dat','Android/proper_obb/system_message.msd','Android/proper_obb/bsc.dat']],
        expected_outputs_changed=False,new_vector_imports=[],new_promoted_vector_families=[],siblings_observed_read_only=siblings)
    (ROOT/'reports/battle-player-action-fixtures.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf8')
    print('Verified eight unchanged fixtures, three import manifests, frozen models and action/Fusion/movement/weapon source; pinned actual retail inputs.')
if __name__=='__main__':main()
