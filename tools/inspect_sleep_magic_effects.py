from pathlib import Path
import hashlib,json,struct
root=Path(__file__).resolve().parents[1];assets=root.parent/'Android/proper_obb'
data=(assets/'btlefc_sp.dat').read_bytes()
u32=lambda b,p:struct.unpack_from('<I',b,p)[0]
def record(b,bank,entry):
    base=u32(b,4+bank*4);end=u32(b,8+bank*4) if bank+1<u32(b,0) else len(b)
    count=u32(b,base);assert entry<count
    lo=base+u32(b,base+4+entry*4);hi=base+u32(b,base+8+entry*4) if entry+1<count else end
    return b[lo:hi]
def parse(bank,entry,seen=None):
    seen=set() if seen is None else set(seen);assert (bank,entry) not in seen;seen.add((bank,entry));b=record(data,bank,entry)
    offsets=[u32(b,4*i) for i in range(24)]+[len(b)];sections=[b[offsets[i]:offsets[i+1]] for i in range(24)]
    duration,count=struct.unpack_from('<ii',sections[0]);layers=[]
    for i in range(count):
        cat,typ,bnk,ent,n,first,parent,reserved=struct.unpack_from('<8h',sections[1],i*16)
        tracks=[struct.unpack_from('<h',sections[2],(first+j)*10)[0] for j in range(n)]
        layer=dict(index=i,category=cat,type=typ,bank=bnk,entry=ent,parent=parent,reserved=reserved,track_kinds=tracks)
        if cat==0 and typ==4 and bnk>=0 and ent>=0:layer['nested']=parse(bnk,ent,seen)
        layers.append(layer)
    return dict(bank=bank,entry=entry,record_sha256=hashlib.sha256(b).hexdigest(),duration=duration,layers=layers)
report=dict(scope='Read-only retail asset dependency inventory. This is not an execution, numeric-native or GPU parity claim.',effect_archive_sha256=hashlib.sha256(data).hexdigest(),animation_archive_sha256=hashlib.sha256((assets/'btlanm_sp.dat').read_bytes()).hexdigest(),spells=[])
system=(assets/'sysanm.dat').read_bytes();start=u32(system,4+3*4);end=u32(system,4+4*4)
report['system_status_animation']=dict(entry=3,archive_sha256=hashlib.sha256(system).hexdigest(),record_sha256=hashlib.sha256(system[start:end]).hexdigest(),sequences={'Sleep':2,'Paralysis':4},image='sysimg1_0.png',image_sha256=hashlib.sha256((assets/'sysimg1_0.png').read_bytes()).hexdigest())
for mid,name,entry in [(29,'Sleep',47),(10,'Basuna',39),(20,'Esuna',26),(343,'Paralysis-enemy343',117),(356,'Paralysis-enemy356',118),(373,'Sleep-enemy373',118)]:
    effect=parse(4,entry);report['spells'].append(dict(id=mid,name=name,effect=effect))
    print(mid,name,'duration',effect['duration'],'layers',[(l['category'],l['type'],l['bank'],l['entry']) for l in effect['layers']])
(root/'reports/sleep-magic-effect-assets-131.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n')
