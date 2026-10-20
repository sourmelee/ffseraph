"""Lossless transport of the existing 0.13.0 producer fixture, for zoom projections only."""
from pathlib import Path
import hashlib,json
from import_oracle_vectors import encode,unique_object
ROOT=Path(__file__).resolve().parents[1]
source=ROOT/'build/field-runtime-0.13.0/tests/fixtures/field_producers_vectors.json'
raw=source.read_bytes();digest=hashlib.sha256(raw).hexdigest()
assert digest=='4e92f9ff57f088aef831dc74f7cba4a363af669037fd96bf1fc4e144ddbe8671'
doc=json.loads(raw,object_pairs_hook=unique_object);assert len(doc['vectors'])==300
payload=b'FOV1'+encode(dict(source=source.name,sha256=digest,document=doc))
folder=ROOT/'build/zoom-oracle';folder.mkdir(parents=True,exist_ok=True)
(folder/'field_producers_vectors.fov').write_bytes(payload)
print('300 existing producer records transported unchanged; zoom-word projections only; full family remains pending.')
