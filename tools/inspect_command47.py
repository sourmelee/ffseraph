"""Review command 47 using immutable Git decoders and exact retail asset hashes.

Inventory only: no runtime family, command, callback or expected output changes.
An optional output folder keeps regeneration away from frozen evidence.
"""
from pathlib import Path
import ast,hashlib,json,struct,subprocess,sys,types
R=Path(__file__).resolve().parents[1]
OUT=Path(sys.argv[1])if len(sys.argv)>1 else R/'build/command47-review-regenerated'
COMMIT='f2b061fcabb7b15fe212040406983e415ed1e5f7'
def sha(raw):return hashlib.sha256(raw).hexdigest()
def git(*args):return subprocess.check_output(['git','--no-optional-locks','-C',str(R.parent/'Python'),*args])
def asset(name,expected):
 raw=(R.parent/'Android/proper_obb'/name).read_bytes();assert sha(raw)==expected,name;return raw
boot=asset('boot_data.dat','000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d')
data=asset('bsc.dat','2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1')
prior=json.loads((R/'reports/boost-jump-effect-assets-147.json').read_bytes())
efc=asset('btlefc_sp.dat',prior['effect_archive_sha256'])
anm=asset('btlanm_sp.dat',prior['animation_archive_sha256'])
env={};pins=[]
for path in ['ffd/bsc/container.py','ffd/bsc/opcodes.py','ffd/bsc/disasm.py']:
 raw=git('show',COMMIT+':'+path);pins.append(dict(commit=COMMIT,path=path,git_blob=git('rev-parse',COMMIT+':'+path).decode().strip(),sha256=sha(raw)))
 tree=ast.parse(raw);tree.body=[n for n in tree.body if not isinstance(n,ast.ImportFrom)or n.level==0]
 name='_command47_pinned_'+Path(path).stem;m=types.ModuleType(name);m.__dict__.update(env);m.__name__=name;sys.modules[name]=m
 exec(compile(tree,path,'exec'),m.__dict__);env.update(m.__dict__)
bsc=env['parse_bsc'](data)
def record_table(header,width):
 p=struct.unpack_from('<I',boot,header)[0];n=struct.unpack_from('>H',boot,p)[0];p+=2;rows=[]
 for ident in range(n):
  names=[]
  for _ in range(2):size=boot[p];p+=1;names.append(boot[p:p+size]);p+=size
  raw=boot[p:p+width];p+=width;rows.append(dict(id=ident,names_cp932=[s.decode('cp932')for s in names],strings_hex=[s.hex()for s in names],body_hex=raw.hex(),body_sha256=sha(raw)))
 return rows
commands=record_table(0x10,25);magic=record_table(8,54);abilities=record_table(0xc,24)
def ins(i):return dict(pc=i.pc,next=i.next_pc,opcode=i.op,name=i.name,args=i.args,flow=i.flow,target=i.target,raw=i.raw.hex())
def script(bank,ident):
 rec,entries,instructions=env['disassemble_script'](bsc,bank,ident)
 return dict(bank=bank,id=ident,record_start=rec.offset,record_end=rec.end,record_sha256=sha(data[rec.offset:rec.end]),record_hex=data[rec.offset:rec.end].hex(),entries=entries,instructions=[ins(i)for _,i in sorted(instructions.items())])
scans=[];callers=[]
for bank in range(len(bsc.bank_offsets)):
 records=bsc.distinct_records(bank);instructions=0;bank_callers=[]
 for rec in records:
  _,entries,decoded=env['disassemble_script'](bsc,bank,rec.script_id);instructions+=len(decoded)
  for pc,i in sorted(decoded.items()):
   direct=i.op==0x68 and i.args.get('command')==47
   action=i.op==0x64 and i.args.get('type')==0 and i.args.get('id')==47
   choices=i.op==0x65 and any(k==0 and ident==47 for weight,k,ident in i.args['choices'])
   if direct or action or choices:
    bank_callers.append(dict(bank=bank,script=rec.script_id,aliases=rec.shared_ids,entries=entries,instruction=ins(i),reference_kind='COMMAND'if direct else 'ACTION'))
 scans.append(dict(bank=bank,slots=len(bsc.records[bank]),distinct_records=len(records),reachable_instructions=instructions,callers=len(bank_callers)));callers.extend(bank_callers)
related_ids=sorted({(1,847)}|{(c['bank'],c['script'])for c in callers})
related=[script(bank,ident)for bank,ident in related_ids]
related_magic=[row for row in magic if (1,struct.unpack_from('>H',bytes.fromhex(row['body_hex']),28)[0])in related_ids]
related_commands=[row for row in commands if (1,struct.unpack_from('>H',bytes.fromhex(row['body_hex']),20)[0]-1)in related_ids]
for row in related_magic:
 raw=bytes.fromhex(row['body_hex']);row.update(category=raw[0],base_mp=raw[6],casting_timer=raw[26],script=struct.unpack_from('>H',raw,28)[0])
for row in related_commands:
 raw=bytes.fromhex(row['body_hex']);row.update(action=raw[19],script=struct.unpack_from('>H',raw,20)[0]-1)
u32=lambda raw,off:struct.unpack_from('<I',raw,off)[0]
def archive_record(raw,bank,entry):
 base=u32(raw,4+4*bank);end=u32(raw,8+4*bank)if bank+1<u32(raw,0)else len(raw);count=u32(raw,base);assert entry<count
 lo=base+u32(raw,base+4+4*entry);hi=base+u32(raw,base+8+4*entry)if entry+1<count else end
 return raw[lo:hi]
def effect(bank,entry,seen=()):
 assert(bank,entry)not in seen;raw=archive_record(efc,bank,entry);offsets=[u32(raw,i*4)for i in range(24)]+[len(raw)];parts=[raw[offsets[i]:offsets[i+1]]for i in range(24)];duration,count=struct.unpack_from('<ii',parts[0]);layers=[]
 for i in range(count):
  cat,typ,bnk,ent,n,first,parent,reserved=struct.unpack_from('<8h',parts[1],i*16)
  layer=dict(index=i,category=cat,type=typ,bank=bnk,entry=ent,parent=parent,tracks=[struct.unpack_from('<h',parts[2],10*(first+j))[0]for j in range(n)])
  if cat==0 and typ==4 and bnk>=0 and ent>=0:layer['nested']=effect(bnk,ent,seen+((bank,entry),))
  if cat==0 and typ==1 and bnk>=0 and ent>=0:layer['animation_sha256']=sha(archive_record(anm,bnk,ent))
  layers.append(layer)
 return dict(bank=bank,entry=entry,record_sha256=sha(raw),duration=duration,layers=layers)
ability_bindings=[row for row in abilities if bytes.fromhex(row['body_hex'])[6]==47]
report=dict(scope='Read-only committed-decoder inventory; static reachability is not live execution or native conformance.',runtime='0.1.149',source_pins=pins,assets=dict(boot_sha256=sha(boot),bsc_sha256=sha(data),effect_archive_sha256=sha(efc),animation_archive_sha256=sha(anm)),scan=scans,command47_callers=callers,command_record_count=len(commands),magic_record_count=len(magic),passive_ability_count=len(abilities),command47_passive_bindings=ability_bindings,commands=related_commands,magic=related_magic,scripts=related,command47_effect=effect(1,86))
OUT.mkdir(parents=True,exist_ok=True);(OUT/'command47-review-inventory.json').write_text(json.dumps(report,indent=2,ensure_ascii=True)+'\n',encoding='utf-8',newline='\n')
print(json.dumps(dict(scan=scans,callers=[dict(bank=c['bank'],script=c['script'],pc=c['instruction']['pc'])for c in callers],magic=[dict(id=m['id'],name=m['names_cp932'][0],mp=m['base_mp'])for m in related_magic],effect=report['command47_effect']),ensure_ascii=True,indent=2))
