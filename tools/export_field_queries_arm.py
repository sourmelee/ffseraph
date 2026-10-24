"""Frozen original ARM64 EventInfo/header/coordinate/image query executions."""
from pathlib import Path
import hashlib,json,random,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('_ZN10FieldClass','GetBuffToWord','MATH_'),null_guard=True)
game,field,constants,table,headers,counts,roots,stacks,records,layers=[h.alloc(n) for n in (0x50000,0x10000,256,24,192,12,24,3*16*8,3*16*40,80)]
h.set_applet(game);h.w64(game+0x44c90,constants);h.w8(constants+11,125)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
r=random.Random(20261023);edge=[-2147483648,-257,-2,-1,0,1,2,7,255,256,2147483647];rows=[]
for case in range(1200):
 typ=case%4;idx=r.choice(range(-1,25)) if typ==1 else r.choice(range(-1,14)) if typ==0 else r.choice([-2147483648,-1,0,1,2,3,4,2147483647])
 # Activity already has512 complete leaf/wrapper fixtures; retain their owner.
 if typ==0 and idx==4:idx=3
 eid=[8,125,256,-1][(case//4)%4];eventType=r.choice([0,1,2,255]);header=[r.randrange(256) for _ in range(64)]
 header[7]=eventType;header[8]=r.randrange(8)
 x,y,layer,direction,flags,anime,animeBase=[r.choice(edge) for _ in range(7)];layer=r.choice([-1,0,1,2]);image=r.randrange(64)
 imageId,palette=r.choice(edge),r.choice(edge);w,hgt=r.choice([0,1,7,255]),r.choice([0,1,9,256]);wrap=[r.randrange(2) for _ in range(4)]
 depths=[r.randrange(15) for _ in range(3)];executing=r.choice([-1,0,1,2]);running=r.randrange(3)
 if executing>=0:depths[executing]=max(1,depths[executing])
 recs=[[(r.randrange(3),r.randrange(120)) for j in range(16)] for i in range(3)]
 # Counts model the already-popped current record. CPP still owns that top frame.
 if executing>=0:recs[executing][depths[executing]-1]=(running,recs[executing][depths[executing]-1][1])
 h.write(field,bytes(0x10000));h.write(headers,bytes(192));h.write(records,bytes(3*16*40))
 h.w32(field+0xf3d8,2);h.w32(field+0xf3f8,1);h.w64(field+0xf3e0,table);h.w64(field+0xf418,roots);h.w64(field+0xf420,counts)
 h.w32(field+0xf428,running if executing>=0 else -1);h.w32(field+0xf42c,executing)
 for i,event in enumerate([-1 if eid==-1 else 8,9,256]):
  p=headers+i*64;h.w64(table+8*i,p);h.write(p,bytes(header));h.write(p,event.to_bytes(2,'big',signed=True))
  h.w64(roots+8*i,stacks+128*i);h.w32(counts+4*i,depths[i]-(i==executing))
  for j,(ev,line) in enumerate(recs[i]):
   p=records+640*i+40*j;h.w64(stacks+128*i+8*j,p);h.w32(p+20,ev);h.w32(p+24,line)
 for i in range(64):h.w32(field+0xc68+200*i,-1)
 # Literal -1 first-match is the same actor slot for that query.
 physical=0 if eid==-1 else r.choice([0,7,63]);actor=field+0xc68+200*physical
 for off,v in [(0,eid),(4,image),(8,layer),(12,x),(16,y),(0x60,direction),(0x48,flags),(0x1c,anime),(0xac,animeBase)]:h.w32(actor+off,v)
 h.w32(field+0x9a78+12*image,imageId);h.w32(field+0x9a7c+12*image,palette)
 h.w32(field+0xdc18,w);h.w32(field+0xdc1c,hgt);h.w32(field+0xdc38,2);h.w64(field+0xdc40,layers)
 for i in range(2):h.w8(layers+40*i+3,wrap[2*i]);h.w8(layers+40*i+4,wrap[2*i+1])
 before=h.read(game,h._brk-game);h.calls.clear();h.null_hits.clear()
 result=h.call(find('GetReferenceEventEiii'),field,eid,typ,idx)&0xffffffff
 calls=[name for name,args in h.calls]
 assert all('_sprintf' in name for name in calls),(case,calls)
 assert not h.null_hits,(case,h.null_hits)
 assert before==h.read(game,h._brk-game),(case,'mutated owner')
 rows.append([eid,typ,idx,eventType,physical,x,y,layer,direction,flags,anime,animeBase,image,imageId,palette,w,hgt,*wrap,*header,*depths,executing,running,*[v for rr in recs for pair in rr for v in pair],result,len(calls)])
fixture=ROOT/'tests/fixtures/field_queries_arm.txt'
fixture.write_bytes(('SERAPH_FIELD_QUERIES_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode())
report=dict(binary_sha256=sha(binary),helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),cases=len(rows),original_executions=len(rows),null_hits=0,mutated_heap_images=0,services='Only invalid-parameter _sprintf diagnostics intercepted; all query/stack/movement/header/image helpers execute natively.',scope='Target6 types0/1/2/3, excluding previously verified type0/index4. Collision type4 retains an explicit boundary. Known event IDs, loaded registry entries; absent unsafe native pointers remain explicit boundaries.')
(ROOT/'reports/field-queries-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8',newline='\n')
print('Exported',len(rows),'original event queries; zero NULL hits or heap mutations.')
