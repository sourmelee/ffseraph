"""Read-only verification of the command-47 review, earlier evidence and saves."""
from pathlib import Path
import hashlib,json,subprocess
R=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def load(p):return json.loads(p.read_bytes())
def main():
 m=load(R/'reports/command47-review-fixtures.json')
 for a in m['artifacts']:assert sha(R/a['path'])==a['sha256'],a['path']
 p=load(R/'reports/command47-review-preservation.json');files={}
 for row in p['manifests']:
  assert sha(R/row['path'])==row['sha256'],row['path']
  for a in load(R/row['path'])['artifacts']:
   assert sha(R/a['path'])==a['sha256'],a['path'];files[a['path']]=a['sha256']
 assert len(files)==p['previous_frozen_files']
 for a in p['player_slots']:assert sha(R/a['path'])==a['sha256'],a['path']
 old=p['historical_controls_authority']
 for a in old['frozen_fixtures']+old['models']:assert sha(R/a['path'])==a['sha256'],a['path']
 for folder,h in old['import_manifests'].items():assert sha(R/'build'/folder/'manifest.json')==h,folder
 for a in m['source_pins']:
  raw=subprocess.check_output(['git','--no-optional-locks','-C',str(R.parent/'Python'),'show',a['commit']+':'+a['path']]);assert hashlib.sha256(raw).hexdigest()==a['sha256'],a['path']
 print('Verified',len(m['artifacts']),'review artifacts,',len(files),'previous frozen files,',len(p['manifests']),'manifests, exact committed authority, early controls inputs and all four saves')
if __name__=='__main__':main()
