"""Inventory exact retail Dragoon records using only an immutable decoder."""
from pathlib import Path
import ast,hashlib,json,struct,subprocess,sys,types
ROOT=Path(__file__).resolve().parents[1]
sys.stdout.reconfigure(encoding='utf-8')
commit='f2b061fcabb7b15fe212040406983e415ed1e5f7'
sha=lambda b:hashlib.sha256(b).hexdigest()
boot=(ROOT.parent/'Android/proper_obb/boot_data.dat').read_bytes()
data=(ROOT.parent/'Android/proper_obb/bsc.dat').read_bytes()
assert sha(boot)=='000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d'
assert sha(data)=='2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1'
env={};pins=[]
for path in ['ffd/bsc/opcodes.py','ffd/bsc/disasm.py']:
 raw=subprocess.check_output(['git','--no-optional-locks','-C',str(ROOT.parent/'Python'),'show',commit+':'+path])
 pins.append(dict(commit=commit,path=path,sha256=sha(raw)))
 tree=ast.parse(raw);tree.body=[n for n in tree.body if not isinstance(n,ast.ImportFrom)or n.level==0]
 name='_dragoon_pinned_'+Path(path).stem;m=types.ModuleType(name);m.__dict__.update(env);sys.modules[name]=m
 exec(compile(tree,path,'exec'),m.__dict__);env.update(m.__dict__)
def records(header,size):
 p=struct.unpack_from('<I',boot,header)[0];count=struct.unpack_from('>H',boot,p)[0];p+=2;out=[]
 for i in range(count):
  strings=[]
  for _ in range(2):n=boot[p];p+=1;strings.append(boot[p:p+n]);p+=n
  out.append((strings,boot[p:p+size]));p+=size
 return out
commands=records(0x10,25);jobs=records(0x18,126);abilities=records(0xc,24)
for j,(names,b) in enumerate(jobs):
 innate=list(b[18:24]);cmds=[abilities[a][1][6] for a in innate if a]
 print('JOB',j,names[0].decode('cp932',errors='replace'),'innate',innate,'commands',cmds)
out=[]
for id in (22,23,47):
 strings,body=commands[id];script=struct.unpack_from('>H',body,20)[0]-1
 base=struct.unpack_from('<I',data,8)[0];lo=base+struct.unpack_from('>I',data,base+4*script)[0];hi=base+struct.unpack_from('>I',data,base+4*(script+1))[0]
 ins=[];pc=lo+8
 print('COMMAND',id,'action',body[19],'script',script,'record',lo,hi,'body',body.hex())
 while pc<hi:
  i=env['decode_instruction'](data,pc);print(i.pc,i.name,i.args)
  ins.append(dict(pc=i.pc,next=i.next_pc,opcode=i.op,name=i.name,args=i.args,raw=i.raw.hex(),target=i.target));pc=i.next_pc
 out.append(dict(id=id,body_hex=body.hex(),body_sha256=sha(body),strings_hex=[s.hex()for s in strings],action=body[19],script=script,record_start=lo,record_end=hi,record_hex=data[lo:hi].hex(),record_sha256=sha(data[lo:hi]),instructions=ins))
report=dict(scope='Exact retail command and script inventory; no execution claim.',boot_sha256=sha(boot),bsc_sha256=sha(data),decoder_pins=pins,commands=out)
(ROOT/'reports/dragoon-jump-retail-records-148.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
