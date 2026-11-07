"""Run original collision/interaction chains with explicit appearance/destination seams."""
import argparse
from pathlib import Path
import hashlib
import json
import random
import struct
import sys

project=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--wrap-output',type=Path)
wrap_output=parser.parse_args().wrap_output
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness

library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('CheckMovePass','GetAppearEventDataOfPosition','GetBuffToWordPci',
    'GetEventID','GetCharaOfEventID','CompressToCell','CompressToLayer'))
def symbol(fragment):
    names=[s for s in h.syms if s.startswith('_ZN10FieldClass') and fragment in s]
    assert len(names)==1,names
    return names[0]
PASS=symbol('13CheckMovePass');ACTIVE=symbol('18MoveCharaActiveHit');PASSIVE=symbol('19MoveCharaPassiveHitEPii')
SELECT=symbol('15IsSelectedEvent');AT=symbol('18GetCharaOfPosition');EVENT=symbol('28GetAppearEventDataOfPosition')
SELECTED=symbol('13SelectedEvent')
AFTER='_ZN10FieldClass16GetAfterPositionEPi';APPEAR=symbol('16CheckEventAppearEPc')
field=h.alloc(0x10000);layer=h.alloc(0x28);tiles=h.alloc(50);plane=h.alloc(25)
slots=h.alloc(16);chip_table=h.alloc(24);chip_data=[h.alloc(16) for _ in range(3)]
event_table=h.alloc(32);event_data=[h.alloc(64) for _ in range(4)]
h.w32(field+0xdc18,5);h.w32(field+0xdc1c,5);h.w32(field+0xdc38,1);h.w64(field+0xdc40,layer)
h.w8(layer,1);h.w8(layer+2,1);h.w64(layer+0x10,tiles);h.w64(layer+0x20,plane)
h.w64(field+0xdaf0,slots);h.w64(slots,chip_table)
for i,ptr in enumerate(chip_data): h.w64(chip_table+i*8,ptr)
h.w64(field+0xf3e0,event_table)
for i,ptr in enumerate(event_data): h.w64(event_table+i*8,ptr)
base=field+0xc68
rng=random.Random(20260928);rows=[];totals={};outcomes=[0,0,0];active_count=passive_count=selected_count=talk_count=look_count=0
for case in range(128 if wrap_output else 768):
    d=case%4;dx,dy=[(0,-1),(0,1),(-1,0),(1,0)][d]
    x,y=(2,2) if case<512 else (rng.randrange(5),rng.randrange(5))
    if wrap_output:
        h.w8(layer+3,d>=2);h.w8(layer+4,d<2)
        x,y=((2,0),(2,4),(0,2),(4,2))[d]
        if case>=96:x,y=x-dx,y-dy  # Step past a counter at the seam.
    target=(x+dx,y+dy)
    terrain=(target[0]%5,target[1]%5) if wrap_output else target
    pass_dir=d^1 if wrap_output and case<96 else d
    source_a=rng.choice([0,15,1<<pass_dir]);destination_a=rng.choice([0,15,1<<(pass_dir^1)])
    source_b=rng.choice([0,2,32,512]);destination_b=rng.choice([0,0,1,2,3,32,512,514])
    source_effect=rng.choice([0,0,1,2,8,11]);destination_effect=rng.choice([0,0,1,2,8,11])
    n=rng.choice([1,2,3,4]);player=rng.randrange(n)
    actors=[]
    for i in range(n):
        if i==0: cell=(0,x,y);flags=rng.choice([0xc40,0xc40,0xc40,0x840,0x440,0xc00]);action=1
        else:
            cell=rng.choice([(0,*terrain),(0,*terrain),(0,x,y),(1,*terrain),(0,4,4)])
            flags=rng.choice([0xc40,0xc40,0x800,0x840,0x440,0xc00,0]);action=rng.randrange(10)
        end=rng.choice([(0,max(0,min(4,target[0])),max(0,min(4,target[1]))),(0,1,1),(1,2,2)])
        if i==0: end=cell
        actors.append([100+i,flags,*cell,*end,d,action,rng.randrange(6),rng.choice([0,3,6])])
    events=[]
    for i in range(rng.randrange(5)):
        kind=rng.randrange(2)
        event_id=rng.choice(actors)[0] if kind==0 else rng.choice([100,200+i])
        ex,ey=rng.choice([terrain,(x+2*dx,y+2*dy),(x,y),(0,0)])
        events.append([event_id,kind,rng.randrange(2),rng.choice([0,0,16,1]),max(0,ex),max(0,ey),rng.choice([1,2]),rng.choice([1,2]),rng.randrange(2)])
    # Ensure all branches are exercised on clear map data as well as mixed priorities.
    if case<(32 if wrap_output else 96):
        source_a=destination_a=15;source_b=destination_b=source_effect=destination_effect=0
        n=2;player=case%2;events=[]
        actors=[[100,0xc40,0,x,y,0,x,y,d,1,0,3],
                [101,0xc40,0,*terrain,0,*terrain,d,(case//2)%10,(case//20)%6,3]]
    if wrap_output and case>=96:
        destination_a,destination_b,destination_effect=15,32,0
        events=[[200,1,0,0,(x+2*dx)%5,(y+2*dy)%5,1,1,1]]
    for i,a in enumerate(actors):
        # Talk-facing flags do not change collision eligibility.
        a[1]|=[0,1,0x101][(case+i)%3]
    h.write(base,bytes(64*200))
    for i in range(64): h.w32(base+i*200,-1)
    for i,a in enumerate(actors):
        ptr=base+i*200
        event_id,flags,al,ax,ay,el,ex,ey,face,action,elapsed,duration=a
        for off,value in [(0,event_id),(0x48,flags),(8,al),(12,ax),(16,ay),(24,face),(0x5c,d),(0x60,face),(0x64,face^1),(0x78,action),(0x44,elapsed),(0x68,duration)]: h.w32(ptr+off,value)
    h.w64(field+0x9a68,base+player*200)
    cells=[0]*25;cells[y*5+x]=1
    if 0<=terrain[0]<5 and 0<=terrain[1]<5: cells[terrain[1]*5+terrain[0]]=2
    h.write(tiles,struct.pack('<25H',*cells));effects=[0]*25;effects[y*5+x]=source_effect
    if 0<=terrain[0]<5 and 0<=terrain[1]<5: effects[terrain[1]*5+terrain[0]]=destination_effect
    h.write(plane,bytes(effects))
    for ptr,a,b in zip(chip_data,[15,source_a,destination_a],[0,source_b,destination_b]): h.w32(ptr+4,a);h.w32(ptr+8,b)
    h.w32(field+0xf3d8,len(events))
    for ptr,event in zip(event_data,events):
        event_id,kind,flags,el,ex,ey,ew,eh,appear=event
        data=bytearray(64);data[:2]=event_id.to_bytes(2,'big');data[2:9]=bytes([ex,ey,ew,eh,flags,kind,0]);data[46]=el
        h.write(ptr,data)
    def after(args):
        index=(args[1]-base)//200
        assert 0<=index<len(actors) and args[1]==base+index*200
        el,ex,ey=actors[index][5:8]
        return (el<<20)|(ey<<8)|ex
    def appear(args):
        index=event_data.index(args[1]);assert index<len(events)
        return events[index][-1]
    h.retval[AFTER]=after;h.retval[APPEAR]=appear
    before=h.read(base,64*200)
    def run(name,*args):
        result=h.call(name,field,*args)
        assert set(h.call_names())<={AFTER,APPEAR},h.call_names()
        assert h.read(base,64*200)==before
        for call in h.call_names(): totals[call]=totals.get(call,0)+1
        return result
    result=h.s32(run(PASS,base,0,x,y,dx,dy));outcomes[result]+=1
    found=run(AT,0,*target);found_index=-1 if not found else (found-base)//200
    event_ptr=run(EVENT,0,*target);found_event=-1 if not event_ptr else events[event_data.index(event_ptr)][0]
    selected=h.s32(run(SELECT,base,d));selected_count+=int(selected!=0)
    triggers=[]
    for name in (ACTIVE,PASSIVE):
        h.w32(field+0xf2cc,0);run(name,base,d)
        count=h.r32(field+0xf2cc);assert count in (0,1)
        triggers.extend([h.r32(field+0xf2d0),h.r32(field+0xf2d4,True)] if count else [-1,0])
    active_count+=int(triggers[0]!=-1);passive_count+=int(triggers[2]!=-1)
    h.w32(field+0xf2cc,0);h.call(SELECTED,field,base)
    assert set(h.call_names())<={AFTER,APPEAR},h.call_names()
    for call in h.call_names(): totals[call]=totals.get(call,0)+1
    count=h.r32(field+0xf2cc);assert count in (0,1)
    talk=[h.r32(field+0xf2d0),h.r32(field+0xf2d4,True)] if count else [-1,0]
    talk_count+=count;changed=[]
    expected=bytearray(before)
    for i,a in enumerate(actors):
        look=h.r32(base+i*200+0x60);old=h.r32(base+i*200+0x64)
        if (look,old)!=(a[8],a[8]^1):
            changed.append([i,look,old]);struct.pack_into('<II',expected,i*200+0x60,look,old)
    assert len(changed)<=1 and h.read(base,64*200)==bytes(expected)
    look_count+=len(changed);look=changed[0] if changed else [-1,0,0]
    rows.append(['V',5,5,d,player,source_a,source_b,destination_a,destination_b,source_effect,destination_effect,len(actors),
                 *[v for a in actors for v in a],len(events),*[v for e in events for v in e],result,found_index,found_event,selected,*triggers,*talk,*look])

if wrap_output:
    assert all(outcomes) and talk_count>=32
    payload=('SERAPH_COLLISION_WRAP_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
    wrap_output.write_bytes(payload)
    print('Exported',len(rows),'wrapped ARM collision cases',hashlib.sha256(payload).hexdigest())
    sys.exit(0)
assert all(outcomes) and active_count and passive_count and selected_count and talk_count and look_count
payload=('SERAPH_COLLISION_ARM_V1\n'+'\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(project/'tests/fixtures/field_collision_arm.txt').write_bytes(payload)
report={'binary_sha256':digest,'seed':20260928,'cases':len(rows),'direct_calls':len(rows)*7,
        'fixture_sha256':hashlib.sha256(payload).hexdigest(),'native_helpers':list(h.native),
        'prescribed_service_calls':totals,'pass_outcomes':outcomes,'active_hits':active_count,'passive_hits':passive_count,'selected_events':selected_count,'talk_triggers':talk_count,'look_changes':look_count,
        'scope':'Original flat cardinal collision, actor lookup, event-position lookup, selected-event/counter, active/passive hit and talk-selection chains. Appearance booleans and decoded actor destinations are explicit seams; no actor/script lifecycle or movement execution.'}
(project/'reports/field-collision-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(f'Exported {len(rows)} original collision/interaction cases; pass outcomes {outcomes}, active/passive hits {active_count}/{passive_count}, selected events {selected_count}.')
