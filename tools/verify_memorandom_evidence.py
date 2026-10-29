"""Read-only audit of the Memorandom milestone, frozen inputs and actual player saves."""
from pathlib import Path
import hashlib,json,subprocess
R=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def load(p):return json.loads(p.read_bytes())
def main():
 manifest=load(R/'reports/memorandom-fixtures.json')
 for a in manifest['artifacts']:assert sha(R/a['path'])==a['sha256'],a['path']
 previous=load(R/'reports/memorandom-preservation-149.json');files={}
 for a in previous['manifests']:
  assert sha(R/a['path'])==a['sha256'],a['path']
  for row in load(R/a['path'])['artifacts']:
   assert sha(R/row['path'])==row['sha256'],row['path'];files[row['path']]=row['sha256']
 assert len(files)==previous['previous_frozen_artifacts']
 for a in previous['player_slots']:assert sha(R/a['path'])==a['sha256'],a['path']
 old=previous['historical_controls_authority']
 for a in old['frozen_fixtures']+old['models']:assert sha(R/a['path'])==a['sha256'],a['path']
 for folder,h in old['import_manifests'].items():assert sha(R/'build'/folder/'manifest.json')==h,folder
 for pin in manifest['source_pins']:
  raw=subprocess.check_output(['git','--no-optional-locks','-C',str(R.parent/'Python'),'show',pin['commit']+':'+pin['path']]);assert hashlib.sha256(raw).hexdigest()==pin['sha256'],pin['path']
 print(f"Verified {len(manifest['artifacts'])} milestone artifacts, {len(files)} previous frozen files, early controls authority, all four saves and {len(manifest['source_pins'])} committed reference sources/fixtures")
if __name__=='__main__':main()
