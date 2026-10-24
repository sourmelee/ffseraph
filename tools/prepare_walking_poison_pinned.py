"""Lossless poison-only projection of the existing immutable hazard fixture."""
from pathlib import Path
import hashlib,json,subprocess
ROOT=Path(__file__).resolve().parents[1]
PIN='35d1207868f7ef3b072d0d529b5b08a56b4bdb96'
SOURCE='tests/fixtures/field_hazard_vectors.json'
raw=subprocess.check_output(['git','-C',str(ROOT.parent/'Python'),'show',PIN+':'+SOURCE])
expected=json.loads((ROOT/'reports/walking-poison-source-pins.json').read_text())
record=next(x for x in expected if x['commit']==PIN and x['path']==SOURCE)
assert hashlib.sha256(raw).hexdigest()==record['sha256']
rows=[]
for v in json.loads(raw)['vectors']:
 if v['family']!='poison':continue
 s,e=v['state'],v['expect'];fc=bytes.fromhex(s['fc']);steps=s['words'].get(str(fc[0x2f]),0)
 row=[steps,fc[0x85],fc[0x83]]
 for member in s['party']:row.extend([0,0,0,0] if member is None else [1,*member])
 row.extend([e['is'],len(e['hooks'])])
 for member in e['party']:row.extend([0,0,0,0] if member is None else [1,*member])
 assert e['null']==0 and all(x==['SoundCtrlClass::ReserveSE',12] for x in e['hooks'])
 rows.append(row)
assert len(rows)==60
out=ROOT/'tests/fixtures/walking_poison_pinned.txt'
out.write_bytes(('SERAPH_WALKING_POISON_PINNED_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode())
print('Projected60 unchanged original poison vectors from',PIN,'source SHA256',record['sha256'])
