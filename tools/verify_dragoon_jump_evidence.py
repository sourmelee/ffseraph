"""Read-only SHA-256 audit of the frozen ordinary Jump milestone and its inputs."""
from pathlib import Path
import hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def load(path):return json.loads(path.read_bytes())
def main():
 manifest=load(ROOT/'reports/dragoon-jump-fixtures.json')
 for entry in manifest['artifacts']:
  assert sha(ROOT/entry['path'])==entry['sha256'],entry['path']
 preserved=load(ROOT/'reports/dragoon-jump-preservation-148.json')
 previous={}
 for entry in preserved['manifests']:
  path=ROOT/entry['path'];assert sha(path)==entry['sha256'],entry['path']
  for artifact in load(path)['artifacts']:
   assert sha(ROOT/artifact['path'])==artifact['sha256'],artifact['path']
   previous[artifact['path']]=artifact['sha256']
 assert len(previous)==preserved['previous_frozen_artifacts']
 for slot in preserved['player_slots']:
  assert sha(ROOT/slot['path'])==slot['sha256'],slot['path']
 review=load(ROOT/'reports/upstream-review-0.1.148.json')
 for pin in review['verified_source_pins']:
  raw=subprocess.check_output(['git','--no-optional-locks','-C',str(ROOT.parent/'Python'),'show',pin['commit']+':'+pin['path']])
  assert hashlib.sha256(raw).hexdigest()==pin['sha256'],pin['path']
 print(f"Verified {len(manifest['artifacts'])} milestone artifacts, {len(previous)} previous frozen artifacts, all four saves and {len(review['verified_source_pins'])} immutable reference sources")
if __name__=='__main__':main()
