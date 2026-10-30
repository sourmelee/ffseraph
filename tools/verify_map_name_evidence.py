"""Read-only map-name evidence, immutable source, earlier artifact and save audit."""
from pathlib import Path
import hashlib,json,subprocess
R=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def load(p):return json.loads(p.read_bytes())
def main():
 m=load(R/'reports/map-name-fixtures.json')
 for a in m['artifacts']:assert sha(R/a['path'])==a['sha256'],a['path']
 p=load(R/'reports/map-name-preservation-150.json');files={}
 for a in p['manifests']:
  assert sha(R/a['path'])==a['sha256'],a['path']
  for row in load(R/a['path'])['artifacts']:
   assert sha(R/row['path'])==row['sha256'],row['path'];files[row['path']]=row['sha256']
 assert len(files)==p['previous_frozen_artifacts']
 for a in p['player_slots']:assert sha(R/a['path'])==a['sha256'],a['path']
 old=p['historical_controls_authority']
 for a in old['frozen_fixtures']+old['models']:assert sha(R/a['path'])==a['sha256'],a['path']
 for folder,h in old['import_manifests'].items():assert sha(R/'build'/folder/'manifest.json')==h,folder
 for a in m['source_pins']:
  raw=subprocess.check_output(['git','--no-optional-locks','-C',str(R.parent/'Python'),'show',a['commit']+':'+a['path']]);assert hashlib.sha256(raw).hexdigest()==a['sha256'],a['path']
 print('Verified',len(m['artifacts']),'map-name artifacts,',len(files),'previous frozen files,',len(p['manifests']),'manifests, early controls authority, all four saves and exact committed references')
if __name__=='__main__':main()
