import argparse,hashlib,json
from pathlib import Path
from functools import lru_cache
from ffd.field.map_load import parse_map_events
ROOT=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description='Verify static retail SetMapFlags capability coverage without rewriting historical evidence.')
parser.add_argument('--assets',type=Path,default=ROOT.parent/'Android/proper_obb')
parser.add_argument('--output',type=Path,default=ROOT/'reports/map-camera-flag-census-254.json')
parser.add_argument('--write',action='store_true')
args=parser.parse_args();root=args.assets;records=[];identities=[]
for index_path in sorted(root.glob('mpkh*.dat')):
 bank=int(index_path.stem[4:]);index=index_path.read_bytes();cw,iw,sw,np=index[4:8];at=8;entries={}
 identities.append({'bank':bank,'index_sha256':hashlib.sha256(index).hexdigest()})
 def read(n):
  global at
  value=int.from_bytes(index[at:at+n],'big',signed=True);at+=n;return value
 for p in range(np):
  count=read(cw);assert count>=0,(bank,p,count)
  off=0
  for i in range(count):
   mid,size=read(iw),read(sw);assert size>=0,(bank,mid,size)
   entries[mid]=(p,off,size);off+=size
 @lru_cache
 def pack(p):return(root/f'mpk{bank}_{p}.dat').read_bytes()
 for mid,(p,off,n)in entries.items():
  b=pack(p)[off:off+n]
  for event in parse_map_events(b,int.from_bytes(b[:4],'big')):
   h=event.__dict__['header']
   for block,z in enumerate(event.__dict__['scripts']):
    if not z or z[0]!=0x64:continue
    assert len(z)==5,(bank,mid,block,z.hex())
    selectors=int.from_bytes(z[1:3],'big')&0x3ff
    old=not selectors&~0x351;new=not selectors&~0x371
    records.append(dict(bank=bank,map=mid,event=int.from_bytes(h[:2],'big',signed=True),block=block,selectors=selectors,values=int.from_bytes(z[3:5],'big'),classification='already_supported'if old else'new_camera_owner'if new else'remaining_owner_gap'))
new=[r for r in records if r['classification']=='new_camera_owner']
out={'scope':'Static Android field opcode 0x64 packets; repeated common records remain separate bank/map contexts. Supported dispatch is not event completion.','source_indexes':identities,'totals':{k:sum(r['classification']==k for r in records)for k in('already_supported','new_camera_owner','remaining_owner_gap')},'packet_count':len(records),'new_map_contexts':len({(r['bank'],r['map'])for r in new}),'new_sites':new}
if args.write:
 if args.output.exists():raise SystemExit('Refusing to overwrite existing census; verify it instead.')
 args.output.write_text(json.dumps(out,indent=2)+'\n')
else:
 if json.loads(args.output.read_text())!=out:raise SystemExit('Census differs from frozen report')
print('packets',len(records),'classifications',out['totals'],'new map contexts',out['new_map_contexts'])
