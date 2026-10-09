"""Freeze evidence for the native pending attack; never read a sibling working file."""
from pathlib import Path
import hashlib,json,subprocess
from export_battle_script_runtime_source import function_slice
ROOT=Path(__file__).resolve().parents[1]
def digest(data):return hashlib.sha256(data).hexdigest()
def main():
 prior=json.loads((ROOT/'reports/battle-request-fixtures.json').read_bytes())
 source=ROOT.parent/prior['loader_source_authority']['source'];raw=source.read_bytes()
 assert digest(raw)==prior['loader_source_authority']['sha256']
 names=['BattleClass::ChrActionExec()','BattleClass::ChrActionAttack(BTLACT&)',
  'BattleClass::ChrActionEnd(BTLACT&)','BattleClass::EneActionStart(BTLACT&)',
  'BattleClass::SetPlayAction(BTLACT&, int)','BattleClass::ResetAction(BTLACT&)',
  'BattleClass::CheckProtect(BTLACT&, BTLACT&)','BattleClass::SetUseWeaponParam(BTLACT&, int)',
  'BattleClass::PlayAttackMotion(BTLACT&)','BattleClass::PlayAttackEffect(BTLACT&, bool)',
  'BattleClass::EffectPlay(int, int, MtxObjCtrl*, MtxObjCtrl*, int, int, int)',
  'BattleClass::IsWeaponAnimeSetOK(int, int)','BattleClass::ReadWeaponImage(int, int)',
  'MtxEfcManager::Exec(MtxEfcEventCtrl*)','MtxEfcManager::IsPlaying()',
  'MtxEfcCtrl::Finalize()','MtxObjCtrl::Exec()',
  'MtxTextureManager::AllocReferenceWork(int)','MtxTextureManager::GetReferenceWork(int)',
  'MtxTextureManager::FreeReferenceWork(MtxTexture*)',
  'SoundCtrlClass::ReserveSE2(int)']
 rows=[function_slice(raw.splitlines(keepends=True),name)[0] for name in names]
 fixtures=[]
 for row in prior['battle_effect']['fixtures']:
  path=ROOT/prior['battle_effect']['source_snapshot']/row['source'];assert digest(path.read_bytes())==row['sha256'];fixtures.append(dict(path=path.relative_to(ROOT).as_posix(),sha256=row['sha256']))
 models=[]
 for path in ['build/battle-actors-0.13.0/ffd/battle/physical.py','build/battle-targets-0.13.0/ffd/battle/auto.py','build/battle-timing-0.13.0/ffd/battle/action.py','build/battle-timing-0.13.0/ffd/battle/scheduler.py','build/battle-timing-0.13.0/ffd/battle/status.py']:
  models.append(dict(path=path,sha256=digest((ROOT/path).read_bytes())))
 retail=[]
 for name in ['boot_data.dat','btlefc_sp.dat','btlanm_sp.dat','efcimg0_2_0.png','bsc.dat']:
  path=ROOT.parent/'Android/proper_obb'/name;retail.append(dict(path=path.relative_to(ROOT.parent).as_posix(),sha256=digest(path.read_bytes())))
 imports={folder:digest((ROOT/'build'/folder/'manifest.json').read_bytes()) for folder in ['oracle','effect-oracle','event-oracle']}
 siblings={}
 for directory in ['Python','Engine']:
  git=['git','-C',str(ROOT.parent/directory)];siblings[directory]=dict(head=subprocess.check_output(git+['rev-parse','HEAD'],text=True).strip(),status=subprocess.check_output(git+['status','--porcelain'],text=True))
 proof=dict(version='0.1.77',starting_head='535d31dcda635a30ebfc7c16986cd7876de85b19',oracle_checkpoint=prior['field_commit'],new_imports=[],expected_outputs_changed=False,
  frozen_fixtures=fixtures,frozen_models=models,original_source=dict(path=source.relative_to(ROOT.parent).as_posix(),sha256=digest(raw),functions=rows),retail=retail,import_manifests=imports,
  inherited_evidence='reports/battle-request-fixtures.json',siblings_observed_read_only=siblings)
 (ROOT/'reports/battle-attack-fixtures.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
 print(f'Pinned8 unchanged fixture files,5 reused frozen models,{len(rows)} original functions; no new FFOracle intake.')
if __name__=='__main__':main()
