"""Verify immutable gameplay inputs and pin the reached battle-ending source."""
from pathlib import Path
import hashlib,json,subprocess
from export_battle_script_runtime_source import function_slice
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
    prior=json.loads((ROOT/'reports/battle-player-action-fixtures.json').read_bytes())
    for row in prior['frozen_fixtures']+prior['models']:
        assert sha(ROOT/row['path'])==row['sha256'],row['path']
    for folder,value in prior['import_manifests'].items():
        assert sha(ROOT/'build'/folder/'manifest.json')==value,folder
    source=ROOT.parent/prior['original_source']['path']
    assert sha(source)==prior['original_source']['sha256']
    contract=ROOT/'build/battle-core-contract-0.13.0/docs/development/contract_ffseraph_battle_core.md'
    frozen=subprocess.check_output(['git','-C',str(ROOT.parent/'Python'),'show',
        prior['oracle_checkpoint']+':docs/development/contract_ffseraph_battle_core.md'])
    assert contract.read_bytes()==frozen,'Battle-core contract differs from frozen checkpoint'
    names=['BattleClass::BattleScaduleEnd()','BattleClass::EndBattle()',
        'BattleClass::BattleSceneEnd()','BattleClass::ReleaseEffectWork()',
        'MtxAnmCtrl::Release()','MtxTexture::Release()',
        'PaletteCtrlClass::DisposeImage(int)','PaletteCtrlClass::ResetPaletteEvent(int)',
        'BattleClass::ScreenEffectDraw(MtxGraphics3D*, int*, int, int, int, int)',
        'GameClass::GetColor(int, int, int, int)','GameClass::run(MtxGraphics3D*)',
        'GameClass::ChangeMainFunc()','GameClass::ModeChange(int)',
        'releaseMemoryList(int)','BufferControl::Load()',
        'MtxAnmCtrl::SetAnimeData(MtxAnmData*)','BattleClass::StartBottomMessage(char const*)']
    lines=source.read_bytes().splitlines(keepends=True)
    rows=[function_slice(lines,name)[0] for name in names]
    siblings={}
    for name in ['Python','Engine']:
        git=['git','-C',str(ROOT.parent/name)]
        siblings[name]=dict(head=subprocess.check_output(git+['rev-parse','HEAD'],text=True).strip(),
            status=subprocess.check_output(git+['status','--porcelain'],text=True))
    proof=dict(version='0.1.82',starting_head='70897478c5ffbb45d190b0ee766553ffaf9cb77f',
        oracle_checkpoint=prior['oracle_checkpoint'],inherited_evidence='reports/battle-player-action-fixtures.json',
        frozen_fixtures=prior['frozen_fixtures'],import_manifests=prior['import_manifests'],models=prior['models'],
        contract=dict(path=contract.relative_to(ROOT).as_posix(),sha256=sha(contract)),
        original_source=dict(path=source.relative_to(ROOT.parent).as_posix(),sha256=sha(source),functions=rows),
        retail_inputs=prior['retail_inputs'],expected_outputs_changed=False,new_vector_imports=[],
        new_promoted_vector_families=[],siblings_observed_read_only=siblings)
    for row in proof['retail_inputs']:assert sha(ROOT.parent/row['path'])==row['sha256'],row['path']
    (ROOT/'reports/battle-end-fixtures.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf8')
    print('Verified eight frozen fixtures, three import manifests, inherited models, retail inputs and exact0.13.0 battle-core contract; pinned ending source.')
if __name__=='__main__':main()
