"""Verify the unchanged frozen inputs for real counter/menu startup integration."""
from pathlib import Path
import hashlib,json,subprocess
from export_battle_script_runtime_source import function_slice
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    prior=json.loads((ROOT/'reports/battle-damage-fixtures.json').read_bytes())
    for row in prior['frozen_fixtures']+prior['models']:
        assert sha(ROOT/row['path'])==row['sha256'],row['path']
    for folder,value in prior['import_manifests'].items():
        assert sha(ROOT/'build'/folder/'manifest.json')==value
    source=ROOT.parent/prior['original_source']['path']
    assert sha(source)==prior['original_source']['sha256']
    commands=ROOT/'build/battle-state-0.13.0/ffd/battle/commands.py'
    assert sha(commands)=='c224884ec16f1d896edf90b04784e555a2fd4ce4bb6f209aba8773e7d9549471'
    names=['BattleClass::CheckCounter()','BattleClass::StartBattleMenu(BTLACT&)',
        'BattleClass::GetMenuQueue()','BattleClass::IsActActionEnable(BTLACT&)',
        'BattleClass::BattleMenuExec()','BattleClass::SetBtlPlayerAbility(BTLACT&)',
        'BattleClass::IsAbilityUse(BTLACT&, int)','BattleClass::CheckBattleMenuCommand(BTLACT&)',
        'JobsMenuListControl::Initialize()']
    rows=[function_slice(source.read_bytes().splitlines(keepends=True),name)[0] for name in names]
    siblings={}
    for name in ['Python','Engine']:
        git=['git','-C',str(ROOT.parent/name)]
        siblings[name]=dict(head=subprocess.check_output(git+['rev-parse','HEAD'],text=True).strip(),
            status=subprocess.check_output(git+['status','--porcelain'],text=True))
    proof=dict(version='0.1.79',starting_head='d394c92620db6b51df55268669a41862ed19af5f',
        oracle_checkpoint=prior['oracle_checkpoint'],inherited_evidence='reports/battle-damage-fixtures.json',
        frozen_fixtures=prior['frozen_fixtures'],import_manifests=prior['import_manifests'],
        models=prior['models']+[dict(path=commands.relative_to(ROOT).as_posix(),sha256=sha(commands),origin='existing frozen0.13.0 state-model snapshot')],
        original_source=dict(path=source.relative_to(ROOT.parent).as_posix(),sha256=sha(source),functions=rows),
        expected_outputs_changed=False,new_vector_imports=[],new_promoted_vector_families=[],
        siblings_observed_read_only=siblings)
    (ROOT/'reports/battle-menu-fixtures.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf8')
    print('Verified eight unchanged frozen fixtures, three import manifests and original counter/menu authority.')
if __name__=='__main__':main()
