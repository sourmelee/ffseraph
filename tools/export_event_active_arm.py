"""Original GetEventActiveState and GetReferenceEvent(_,0,4), frozen harness."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('_ZN10FieldClass','GetBuffToWord','MATH_'),null_guard=True)
game,field,constants,table,headers,counts,roots,stacks,records=[h.alloc(n) for n in (0x50000,0x10000,256,24,192,12,24,48,240)]
h.set_applet(game);h.w64(game+0x44c90,constants);h.w8(constants+11,125)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
r=random.Random(20261020);edge=[-2147483648,-2,-1,0,1,2,7,2147483647];rows=[];returns={}
for case in range(512):
    eid=[8,125,256,-1][case%4];typ=r.choice([0,0,1,2,255]);appear=r.randrange(2);live=r.randrange(3)
    physical=r.choice([7,63]);slot=r.choice([-1,0,1,7,63,125]);step,steps,ps,pt=[r.choice(edge) for _ in range(4)]
    triggers=[(r.choice([0x13,0x14,0x15,1]),r.choice([-1,0,1,7,63,125])) for _ in range(r.choice([0,1,2,30,31]))]
    if case%4==0:triggers.append((0x13,0) if eid==125 else (0x14,slot))
    h.write(field,bytes(0x10000));h.write(headers,bytes(192));h.write(counts,bytes(12));h.write(records,bytes(240))
    h.w32(field+0xf3d8,2);h.w32(field+0xf3f8,1);h.w64(field+0xf3e0,table);h.w64(field+0xf418,roots);h.w64(field+0xf420,counts)
    for i,event in enumerate([-1 if eid==-1 else 8,9,256]):
        p=headers+i*64;h.w64(table+8*i,p);h.write(p,event.to_bytes(2,'big',signed=True));h.w8(p+7,typ if event==eid else 1)
        if event==eid:h.write(p+9,bytes([1,0,0,0,1]))
        h.w64(roots+8*i,stacks+16*i)
        for j in range(2):h.w64(stacks+16*i+8*j,records+80*i+40*j)
    h.w32(field+0xe478,appear)
    h.w32(counts+4,1);h.w32(records+80,live);h.w32(records+80+20,0 if eid in (8,-1) else 2)
    h.w32(counts+8,1);h.w32(records+160,1);h.w32(records+160+20,1)
    for i in range(64):h.w32(field+0xc68+200*i,-1);h.w32(field+0xc68+200*i+0x50,i)
    player=field+0xc68;actor=field+0xc68+200*physical;h.w64(field+0x9a68,player)
    for p,event,a,b,s in [(player,125,ps,pt,0),(actor,eid if eid!=125 else 8,step,steps,slot)]:
        for off,value in [(0,event),(0x44,a),(0x68,b),(0x50,s)]:h.w32(p+off,value)
    h.w32(field+0xf2cc,len(triggers))
    for i,(t,p) in enumerate(triggers):h.w32(field+0xf2d0+8*i,t);h.w32(field+0xf2d4+8*i,p)
    before=h.read(game,h._brk-game);h.null_hits.clear()
    direct=h.call(find('GetEventActiveStateEi'),field,eid)&0xffffffff
    assert not h.calls and not h.null_hits,(case,h.calls,h.null_hits)
    wrapped=h.call(find('GetReferenceEventEiii'),field,eid,0,4)&0xffffffff
    assert not h.calls and not h.null_hits,(case,h.calls,h.null_hits)
    assert before==h.read(game,h._brk-game),(case,'query mutated heap owners')
    rows.append([eid,typ,appear,live,physical,slot,step,steps,ps,pt,len(triggers),*[v for pair in triggers for v in pair],direct,wrapped])
    returns[direct]=returns.get(direct,0)+1
assert set(returns)=={0,1,2,3,4},returns
fixture=ROOT/'tests/fixtures/field_event_active_arm.txt'
fixture.write_bytes(('SERAPH_EVENT_ACTIVE_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),
    exporter_sha256=sha(Path(__file__)),fixture='tests/fixtures/field_event_active_arm.txt',fixture_sha256=sha(fixture),cases=len(rows),original_executions=1024,prescribed_services=[],null_hits=0,mutated_heap_images=0,returns=returns,
    native_callees='FieldClass helpers, event ID/table lookup, appearance flags, stack activity and buffer/math helpers execute natively; no stubbed services.',
    scope='Event active-state leaf and target6/type0/index4 wrapper only. Known local/common IDs and actual player pointer; missing/unbounded original lookups remain explicit native boundaries.')
(ROOT/'reports/event-active-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'original event-state leaf/wrapper cases; returns',returns,'; zero stubs, NULL accesses or heap mutations.')
