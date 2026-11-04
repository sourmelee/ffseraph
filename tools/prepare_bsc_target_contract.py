"""Consume immutable FFOracle targeting models and original portable authority.

Generated cases are model differential cases, not new ARM calls. Retail-free.
"""
from pathlib import Path
import hashlib, io, json, random, subprocess, sys, tarfile
sys.dont_write_bytecode=True
R=Path(__file__).resolve().parents[1]
C='f2b061fcabb7b15fe212040406983e415ed1e5f7'
OUT=Path(sys.argv[1]) if len(sys.argv)>1 else R/'build/bsc-target-contract'
OUT.mkdir(parents=True,exist_ok=True)
def git(*args):return subprocess.check_output(['git','--no-optional-locks','-C',str(R.parent/'Python'),*args])
def sha(raw):return hashlib.sha256(raw).hexdigest()
snapshot=OUT/'oracle'
with tarfile.open(fileobj=io.BytesIO(git('archive',C,'ffd'))) as archive:archive.extractall(snapshot,filter='data')
sys.path.insert(0,str(snapshot))
from ffd.battle import actor as A, action as AC, auto as AU, vectors as V
sys.path.insert(0,str(R/'tools'))
from import_oracle_vectors import encode
pins=[]
for path in ['ffd/battle/action.py','ffd/battle/physical.py','ffd/battle/auto.py','ffd/battle/actor.py','ffd/battle/bsc_exec.py','ffd/battle/vectors.py','ffd/bsc/vm.py','tests/fixtures/battle_oracle_vectors.json','tests/fixtures/action_oracle_ai_vectors.json','tests/fixtures/bsc_vm_vectors.json','docs/formats/battle_scripts.md','docs/development/contract_ffseraph_battle_core.md']:
 raw=git('show',C+':'+path);pins.append(dict(commit=C,path=path,sha256=sha(raw),git_blob=git('rev-parse',C+':'+path).decode().strip()))
authority=json.loads(git('show',C+':tests/fixtures/battle_oracle_vectors.json'))
arm_targets=[row for row in authority['cases'] if row['case'] in ('tgtbuf','target','randtarget')]
for row in arm_targets:
 ok,problems=V.replay(row);assert ok,problems
cases=[];rng=random.Random(151)
modes=list(range(13))+list(range(250,256))+[13,249]
for profile in range(48):
 for mode in modes:
  bt=A.Battle(A.Rng([rng.getrandbits(32) for _ in range(32)]));bt.party_count=profile%6;bt.native=frozenset({'SetAtkTargetBuf'})
  selected=[0,1,4,5,12,-1,13][profile%7];bt.script_top=0;bt.frames[0]=dict(sel=selected,tmode=77,tslot=11)
  actor_rows=[];gear=A.Item();gear.put(0x26,0x4000,'u16');bt.items[1]=gear
  for k in range(13):
   x=A.Btlact();x.set32(4,k);x.set32(0x14,int(k>=5));x.b[0]=int(rng.randrange(5)!=0);x.set32(0xa0,rng.randrange(2));x.set32(0xb4,rng.choice([0,0,0x40,0x80,0xc0,0x1000]));x.set32(0xb8,rng.choice([0,0,0x400,0x20000,0x800,0x2000000]));
   x.set32(0x41c,profile%2);x.set32(0x434+4*(profile%2),profile%13)
   chosen=rng.randrange(14)-1;x.set_ptr(0x448+8*(profile%2),None) if chosen<0 else x.set32(0x448+8*(profile%2),chosen+1)
   x.set32(0x618,(k+3)%13+1)
   object.__setattr__(x,'obj_visible',True);object.__setattr__(x,'obj_size',(16.,24.));x.set32(0x63c,k*17);x.set32(0x640,k*9)
   equipped=k<5 and (profile+k)%3==0
   if equipped:
    member=A.Member();member.put(0x4e,1,'i16');object.__setattr__(x,'member',member)
   bt.actors[k]=x
   actor_rows.append([x.b[0],x.side,x.row,x.status,x.state,chosen,int(equipped)])
  for k,x in bt.actors.items():object.__setattr__(x,'hit_by',bt.actors[(k+7)%13])
  bt.saved_targets=[bt.actors[3],None,bt.actors[7]];bt.targets=[bt.actors[8]];bt.cur_targets=[bt.actors[9]];bt.alt_targets=[bt.actors[10]];bt.cover_count=9;bt.target_mask=123
  order=AU.create_target_id_list(bt,4,4)
  inputs=dict(profile=profile,mode=mode,party=bt.party_count,selected=selected,rand=bt.rng.raw,actors=actor_rows,cursor=order[0] if order else -1)
  ret=AC.bsc_set_target(bt,mode)
  slot=lambda x:x.party_slot if x is not None else -1
  expect=dict(ret=ret,targets=list(map(slot,bt.targets)),resolved=list(map(slot,bt.cur_targets)),alternate=list(map(slot,bt.alt_targets)),cover=bt.cover_count,mask=bt.target_mask,frame_mode=bt.frames[0]['tmode'],frame_slot=bt.frames[0]['tslot'],rng=len(bt.rng.used))
  cases.append(dict(input=inputs,expect=expect))
doc=dict(schema='ffseraph.bsc-target.model/1',scope='Pinned model differential cases, original target vectors replayed on their original model; no new ARM execution.',cases=cases)
raw=json.dumps(doc,indent=2).encode()+b'\n';(OUT/'bsc-target-model.json').write_bytes(raw)
(OUT/'bsc-target-model.fov').write_bytes(b'FOV1'+encode(doc))
metadata=dict(oracle_commit=C,source_pins=pins,original_binary_sha256=authority['so_sha256'],original_portable_target_vectors_replayed=len(arm_targets),model_cases=len(cases),json_sha256=sha(raw),fov_sha256=sha((OUT/'bsc-target-model.fov').read_bytes()))
(OUT/'authority.json').write_text(json.dumps(metadata,indent=2)+'\n',encoding='utf-8',newline='\n')
print(json.dumps({k:v for k,v in metadata.items() if k!='source_pins'},indent=2))
