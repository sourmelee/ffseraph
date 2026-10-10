"""Pin the damage milestone to unchanged gameplay fixtures and original sources."""
from pathlib import Path
import hashlib,json,subprocess
from export_battle_script_runtime_source import function_slice
ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 prior=json.loads((ROOT/'reports/battle-attack-fixtures.json').read_bytes())
 for row in prior['frozen_fixtures']+prior['frozen_models']:
  assert sha(ROOT/row['path'])==row['sha256'],row['path']
 for folder,value in prior['import_manifests'].items():assert sha(ROOT/'build'/folder/'manifest.json')==value
 source=ROOT.parent/prior['original_source']['path'];assert sha(source)==prior['original_source']['sha256']
 names=['BattleClass::DamageActionExec()','BattleClass::ReflectionDamage()',
  'BattleClass::ReflectionDamageOne(BTLACT&)','BattleClass::PlayDamageEfc(BTLACT&, bool)',
  'BattleClass::ChrActionMoveBasePos(BTLACT&)','BattleClass::MoveBasePos(BTLACT&, int, bool)',
  'BattleClass::MovePos(BTLACT&, int, int, int, int)','BattleClass::CalcActivateParam(bool)',
  'MtxEfcManager::IsNotCheckPlaying()','MtxAnmCtrl::Draw(MtxGraphics3D&)',
  'MtxEfcCtrl::SetBaseObj(MtxObjCtrl*)','MtxObjCtrl::SetMove(float, float, float, int, int)']
 rows=[function_slice(source.read_bytes().splitlines(keepends=True),name)[0] for name in names]
 death=ROOT/'build/battle-damage-0.13.0/ffd/battle/death.py'
 assert sha(death)=='3f8ee0ecdffd24ceb416d6481bd4c45df5d775f1b31113c0f20ed5cc5068c5ae'
 lib=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
 assert sha(lib)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
 siblings={}
 for name in ['Python','Engine']:
  git=['git','-C',str(ROOT.parent/name)]
  siblings[name]=dict(head=subprocess.check_output(git+['rev-parse','HEAD'],text=True).strip(),status=subprocess.check_output(git+['status','--porcelain'],text=True))
 proof=dict(version='0.1.78',starting_head='28e50b3274857d269054451789169ca7a8974bd4',
  oracle_checkpoint=prior['oracle_checkpoint'],inherited_evidence='reports/battle-attack-fixtures.json',
  frozen_fixtures=prior['frozen_fixtures'],import_manifests=prior['import_manifests'],
  models=prior['frozen_models']+[dict(path=death.relative_to(ROOT).as_posix(),sha256=sha(death),origin='git show 35d1207868f7ef3b072d0d529b5b08a56b4bdb96:ffd/battle/death.py')],
  original_source=dict(path=source.relative_to(ROOT.parent).as_posix(),sha256=sha(source),functions=rows),
  sine=dict(library=lib.relative_to(ROOT.parent).as_posix(),sha256=sha(lib),offset='0x317480',float32_words=721,native_table_sha256=sha(ROOT/'src/effect_sine_table.h')),
  retail=[dict(path='Android/proper_obb/'+n,sha256=sha(ROOT.parent/'Android/proper_obb'/n)) for n in ['sysimg1_0.png','btlefc_sp.dat','btlanm_sp.dat','bsc.dat']],
  expected_outputs_changed=False,new_vector_imports=[],new_promoted_vector_families=[],siblings_observed_read_only=siblings)
 (ROOT/'reports/battle-damage-fixtures.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf8')
 print('Verified eight frozen fixtures and three import manifests; pinned damage model, twelve source functions and original sine words.')
if __name__=='__main__':main()
