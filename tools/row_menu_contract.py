"""Consume verified formation/opening vectors and sweep the shared eight-slot owner."""
import json,sys
sys.dont_write_bytecode=True
from battle_capability_census import R,git,sha,write
from import_oracle_vectors import encode
ORACLE='10d02645de06db1880a7a95488c8aeeff42ece88'
def main():
 root=R.parent/'Python';paths=['ffd/menus/ability.py','ffd/menus/ability_vectors.py','ffd/menus/equip.py','ffd/menus/use_vectors.py',
  'tests/fixtures/menu_ability_vectors.json','docs/formats/ability_job.md','docs/development/contract_ability_job.md']
 evidence=[]
 for p in paths:
  raw=git(root,'show',ORACLE+':'+p);assert (root/p).read_bytes().replace(b'\r\n',b'\n')==raw.replace(b'\r\n',b'\n'),p
  evidence.append(dict(path=p,git_sha256=sha(raw)))
 sys.path.insert(0,str(root));from ffd.menus import ability as A,ability_vectors as V,equip as E
 def state(w):
  return dict(menu=bytes(w.gc[A.MENU:A.MENU+0xc70]).hex(),party=[[E._i32(w.gc,E.PARTY+32*side+4*k) for k in range(8)] for side in range(3)],
   side=E._i32(w.gc,E.PARTY_NO),members=[bytes(w.gc[A.MEMBER_BASE+k*A.MEMBER_SIZE:A.MEMBER_BASE+(k+1)*A.MEMBER_SIZE]).hex() for k in range(24)],
   form=w.form.to_json() if w.form else None)
 originals=[];vectors=json.loads((root/paths[4]).read_bytes())['cases']
 for index,c in enumerate(vectors):
  if c['case']!='formfunc' and not(c['case']=='open' and c['args']['mode']==7):continue
  ok,problems=V.replay(c);assert ok,problems
  before=V.decode_world(c['state']);after,_=V.run(c)
  # The complete upstream GC diff is checked above; ensure only owned menu,
  # member and party regions change before projecting it for the native image.
  for off,hx in c['expect']['gc']:
   for k in range(off,off+len(hx)//2):assert A.MENU<=k<A.MENU+0xc70 or A.MEMBER_BASE<=k<A.MEMBER_BASE+24*A.MEMBER_SIZE or E.PARTY<=k<E.PARTY+96,k
  originals.append(dict(source_index=index,kind=c['case'],args=c['args'],before=state(before),after=state(after),hooks=c['expect']['hooks']))
 base=next(c for c in vectors if c['case']=='formfunc');sweep=[]
 # Every cursor/pick pair and occupied/empty combination; rows follow members,
 # including noncanonical bit patterns. The model is already ARM-verified.
 for cursor in range(8):
  for picked in range(8):
   for mask in range(4):
    for row in [0,1,0x12345678,-1]:
     w=V.decode_world(base['state']);w.form=A.FormWidget(1,cursor,-1,-1,[0]*8)
     for side in range(3):
      for k in range(8):E._w32(w.gc,E.PARTY+32*side+4*k,-1)
     E._w32(w.gc,E.PARTY_NO,0)
     if mask&1:E._w32(w.gc,E.PARTY+4*cursor,0)
     if mask&2 and picked!=cursor:E._w32(w.gc,E.PARTY+4*picked,1)
     E._w32(w.gc,w.m(0)+A.M_ROW,row);E._w32(w.gc,w.m(1)+A.M_ROW,row^1)
     for k in range(8):w.set_menu32(0x54+4*k,k)
     w.set_menu32(A.MN_STATE,1);w.set_menu32(A.MN_JOB_MODE,cursor);w.set_menu32(A.MN_CUR,picked);w.hooks=[]
     A.formation_func(w,A.Input(),w.form)
     sweep.append(dict(cursor=cursor,picked=picked,mask=mask,row=row,
      party=[w.party_member(k) for k in range(8)],rows=[E._i32(w.gc,w.m(k)+A.M_ROW) for k in range(2)],
      menu=[[off,w.menu32(off)] for off in [0x24,0x28,0x40,0x48,0x4c,*range(0x54,0x74,4)]],hooks=[list(h) for h in w.hooks]))
 target=R/'tests/fixtures/row_menu_oracle_158.fov';target.write_bytes(b'FOV1'+encode(dict(originals=originals,sweep_before=state(V.decode_world(base['state'])),sweep=sweep)))
 write(R/'reports/row-menu-authority-158.json',dict(oracle_commit=ORACLE,evidence=evidence,
  binary_sha256='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e',
  original_formation_cases=sum(c['kind']=='formfunc' for c in originals),original_open_cases=sum(c['kind']=='open' for c in originals),model_sweep_contexts=len(sweep),
  fixture_sha256=sha(target.read_bytes()),new_original_executions=0,
  scoped_adoption='FormationFunc, InitMenuMode(7), SetPartyMember and SwapPartyMember; existing original vectors consumed directly',
  pc_seams=['Five playable positions; the original eight-cell table is internal',
   'Enter chooses the cursor row as prescribed by the engine contract','PC window/font and immediate list rearrangement; original model/animation metadata retained','Touch dragging excluded; the existing Oracle model explicitly does not implement it'],
  quirks=['Two empty picks buzz and retain the current pick','Raw Swap resets rows; FormationFunc restores them','No PartyMemberAway healing during formation'],global_pins_moved=False,genuine_re_blockers_for_keyboard_scope=[]))
 write(R/'reports/row-menu-priority-158.json',dict(baseline_commit=git(R,'rev-parse','HEAD').decode().strip(),menu_entries_before=7,
  ranking=[dict(rank=1,capability='Row / generic formation',adoption='ADOPT NOW',value='Current-party order, rows, field leader and battle-slot handoff; five playable positions using the original eight-cell table',authority='34 ARM formation vectors and10 opening vectors'),
   dict(rank=2,capability='Job + Ability',adoption='REVIEW ONLY for this batch',value='Mature authority, but intertwined cells/list/equipment/stat/preview/progression ownership; separate larger batch')],
  implementation_gaps=['Row','Job','Ability'],genuine_re_blockers_for_next_batch=[]))
 print('Consumed',len(originals),'original cases and generated',len(sweep),'formation contexts')
if __name__=='__main__':main()
