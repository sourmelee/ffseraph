from pathlib import Path
import ast,hashlib,json,struct,subprocess,sys,types
r=Path(__file__).resolve().parents[1];commit='f2b061fcabb7b15fe212040406983e415ed1e5f7';env={};pins=[]
for path in ['ffd/bsc/opcodes.py','ffd/bsc/disasm.py']:
 raw=subprocess.check_output(['git','--no-optional-locks','-C',str(r.parent/'Python'),'show',commit+':'+path]);pins.append(dict(commit=commit,path=path,sha256=hashlib.sha256(raw).hexdigest()))
 tree=ast.parse(raw);tree.body=[n for n in tree.body if not isinstance(n,ast.ImportFrom)or n.level==0]
 name='_pinned_scripted_physical_'+Path(path).stem;m=types.ModuleType(name);m.__dict__.update(env);m.__name__=name;sys.modules[name]=m;exec(compile(tree,path,'exec'),m.__dict__);env.update(m.__dict__)
data=(r.parent/'Android/proper_obb/bsc.dat').read_bytes();report=json.loads((r/'reports/scripted-physical-retail-records-145.json').read_text());out=[]
for record in report['records']:
 pc=record['record_start']+8;instructions=[];print('\n',record['id'],record['name'])
 while pc<record['record_end']:
  i=env['decode_instruction'](data,pc);print(i.pc,i.name,i.args);instructions.append(dict(pc=i.pc,next=i.next_pc,opcode=i.op,name=i.name,args=i.args,raw=i.raw.hex(),target=i.target));pc=i.next_pc
 out.append(dict(id=record['id'],instructions=instructions))
(r/'reports/scripted-physical-script-inventory-145.json').write_text(json.dumps(dict(scope='Read-only exact retail packets decoded by immutable reference decoder; no execution claim.',source_pins=pins,records=out),indent=2)+'\n',encoding='utf-8',newline='\n')
