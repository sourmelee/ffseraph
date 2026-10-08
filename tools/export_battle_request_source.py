"""Pin native target/request leaves against the existing original and frozen model."""
from pathlib import Path
import json
import subprocess
from export_battle_script_runtime_source import digest,function_slice,ordered
ROOT=Path(__file__).resolve().parents[1]
COMMIT='35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
FUNCTIONS=('BattleClass::BSC_SetTarget(int)','BattleClass::SetAtkTargetBuf(int, BTLACT*, BTLACT*, int)',
 'BattleClass::SetRandomTarget(int, int)','BattleClass::SetTarget(BTLACT&, int)',
 'BattleClass::CheckEquipFlag(BTLACT&, int)','BattleClass::BSC_SetAction(int, int)',
 'BattleClass::BSC_SetAttackStatus(BTLACT&, int)','BattleClass::SetStartAction(BTLACT&, int, bool)',
 'BattleClass::SetChrStatusNoDisp(BTLACT&)','GameClass::LoadCommandAbility(char*)')
def main():
 old=json.loads((ROOT/'reports/battle-turn-source-manifest.json').read_bytes())
 raw=(ROOT.parent/old['source']).read_bytes();assert digest(raw)==old['sha256']
 rows=[];bodies={}
 for name in FUNCTIONS:
  row,body=function_slice(raw.splitlines(keepends=True),name);rows.append(row);bodies[name]=body
 ordered(bodies[FUNCTIONS[7]],('this + 0x7df4','this + 0x8134','param_1 + 0x608','param_1 + 0x508','this + 0x8130','SetChrStatusNoDisp'), 'StartAction ownership order')
 ordered(bodies[FUNCTIONS[2]],('SetTarget(this','CheckEquipFlag','GameClass::Rand','iVar3 = GameClass::Rand','if (iVar3 < 1)'), 'Eligibility/equipment/weighted draw')
 model=ROOT/'build/battle-targets-0.13.0/ffd/battle/auto.py'
 expected='fbeedd4c9e0578e06fca4b907301d2ca0057610ab77c5a9dc236aec5aad436df'
 if not model.exists():
  # Read an immutable commit object, never the sibling's concurrent working tree.
  sibling=ROOT.parent/'Python'
  frozen=subprocess.check_output(['git','-c','safe.directory='+sibling.as_posix(),'-C',str(sibling),'show',COMMIT+':ffd/battle/auto.py'])
  if digest(frozen)!=expected:raise ValueError('Committed target model differs from the pinned hash')
  model.parent.mkdir(parents=True,exist_ok=True);model.write_bytes(frozen)
 if digest(model.read_bytes())!=expected:raise ValueError('Frozen target snapshot changed; do not silently replace it')
 models=[]
 for manifest,name in (('battle-actors-source-manifest.json','ffd/battle/physical.py'),('battle-timing-source-manifest.json','ffd/battle/action.py'),('battle-timing-source-manifest.json','ffd/battle/scheduler.py'),('battle-state-source-manifest.json','ffd/battle/commands.py')):
  data=json.loads((ROOT/'reports'/manifest).read_bytes());row=next(x for x in data['files'] if x['source']==name)
  assert digest((ROOT/data['source_snapshot']/name).read_bytes())==row['sha256'];models.append(dict(authority='reports/'+manifest,snapshot=data['source_snapshot'],**row))
 new=dict(starting_head='7c4ff3d57057b40aba77291057ec3ca7844f9770',source=old['source'],sha256=old['sha256'],frozen_oracle_checkpoint=COMMIT,functions=rows,
  source_snapshot='build/battle-targets-0.13.0',files=[dict(source='ffd/battle/auto.py',sha256=digest(model.read_bytes()),bytes=len(model.read_bytes()))],reused_models=models,
  source_checks=['Original target eligibility/equipment/weighted RNG order, including single target draw','Pending queue identity/free scan, stack reset, shared sequence then status hide'],
  retail_turn=old['retail_turn'],scope='Reached TARGET2 and enemy command ACTION0. Whole target/action/scheduler families remain pending. Other target modes, default targets, party/magic/item requests and owned status effect teardown retain explicit native boundaries.')
 (ROOT/'reports/battle-request-source-manifest.json').write_text(json.dumps(new,indent=2)+'\n',encoding='utf-8')
 print('Pinned10 source functions and2 order checks; exact committed0.13.0 auto.py; no new vectors.')
if __name__=='__main__':main()
