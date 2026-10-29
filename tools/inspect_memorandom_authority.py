"""Pin committed Memorandom memory authority without importing a sibling worktree."""
from pathlib import Path
import ast,hashlib,json,subprocess
R=Path(__file__).resolve().parents[1]
COMMIT='f2b061fcabb7b15fe212040406983e415ed1e5f7'
def git(repo,*args):return subprocess.check_output(['git','--no-optional-locks','-C',str(repo),*args])
def digest(data):return hashlib.sha256(data).hexdigest()
pins=[];blobs={}
for path in ['ffd/battle/auto.py','ffd/battle/menu.py','docs/formats/battle_menu.md','tests/fixtures/battle_menu_vectors.json']:
 raw=git(R.parent/'Python','show',COMMIT+':'+path);blobs[path]=raw
 pins.append(dict(repository='FFOracle',commit=COMMIT,path=path,git_blob=git(R.parent/'Python','rev-parse',COMMIT+':'+path).decode().strip(),sha256=digest(raw)))
source=R/'build/memorandom-committed-source-149';source.mkdir(parents=True,exist_ok=True)
for path,raw in blobs.items():
 target=source/path;target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(raw)
data=json.loads(blobs['tests/fixtures/battle_menu_vectors.json'])
assert data['so_sha256']=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
old=git(R.parent/'Python','show','35d1207868f7ef3b072d0d529b5b08a56b4bdb96:ffd/battle/auto.py')
outside=lambda raw:[ast.dump(n,include_attributes=False)for n in ast.parse(raw).body if not(isinstance(n,ast.FunctionDef)and n.name=='record_last_command')]
assert outside(old)==outside(blobs['ffd/battle/auto.py'])
print('Fixture top-level shape:',{k:type(v).__name__ for k,v in data.items()})
families={}
for c in data.get('vectors',data.get('cases',[])):
 key=c.get('routine','unknown');families[key]=families.get(key,0)+1
print('Committed family inventory:',families)
siblings=[]
for name,folder in [('FFOracle','Python'),('FFSmith','Engine')]:
 repo=R.parent/folder;siblings.append(dict(name=name,head=git(repo,'rev-parse','HEAD').decode().strip(),status=git(repo,'status','--porcelain').decode().splitlines()))
review=dict(baseline_commit='7337847d829a2256edfb4d1e7e65af1edfc22d4d',starting_tree='clean',gameplay_pin='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',presentation_pin='c0cc6681b255aace4c8695688b418df374d21897',menu_pin='b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b',memorandom_memory_pin=COMMIT,source_pins=pins,adopted_newer_updates=[dict(commit=COMMIT,scope='Only the EndBattleMenu/record_last_command Memorandom remembered-record reset correction; other newer menu, field and automatic-command work is not adopted.')],committed_fixture_inventory=families,reviewed_end_menu_case_indices=[i for i,c in enumerate(data['cases'])if c['routine']=='BattleClass::EndBattleMenu'],automatic_command_code_outside_record_helper_unchanged=True,fixture_binary_hash_matches_original=True,fixture_review_only=True,siblings=siblings,sibling_writes=0,moving_worktree_consumed=False)
(R/'reports/upstream-review-0.1.149.json').write_text(json.dumps(review,indent=2)+'\n',encoding='utf-8',newline='\n')
