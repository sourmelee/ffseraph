"""Export flash setup, coupled lifecycle/waits and drawing from immutable models.

The original-vector subset and synthetic scalar projections contain no retail
packets, dialogue or images. Every ffd dependency is loaded from the same git pin.
"""
import sys
sys.dont_write_bytecode=True
import json
from collections import Counter
from dialog_control_contract import Pinned, ORACLE
from battle_capability_census import R,git,sha,write

def main():
    pin=Pinned();sys.meta_path.insert(0,pin)
    from ffd.field import vm_vars as vm, flow_ops as flow, screen, scheduler, screen_draw
    raw=git(R.parent/'Python','show',ORACLE+':tests/fixtures/field_flow_vectors.json')
    doc=json.loads(raw);pin.pins['tests/fixtures/field_flow_vectors.json']=sha(raw)
    rows=['SERAPH_FIELD_FLASH_MODEL_V1'];counts=Counter();frames_total=0
    def row(kind,values):rows.append(kind+' '+' '.join(map(str,values)));counts[kind]+=1
    def mem_fade(m,kind):
        if kind:screen.set_fade(m,1 if kind==1 else 0,0,0x112233ff if kind==1 else 0x223344ff,1)
    offsets=list(range(0x1c,0x40,4))
    for v in doc['vectors']:
        s=v['state'];op=bytes.fromhex(s['op'])
        if op[0]!=0x2b:continue
        m=vm.FieldMem()
        for off,val in s['fcw'].items():m.w32(int(off,0),val)
        frame=[0x5a5a5a5a]*17;hooks=[]
        flow.run_flow_op(m,op,frame,hooks)
        assert frame==v['expect']['frame'] and hooks==v['expect']['hooks']==[]
        assert {off:m.r32(int(off,0)) for off in v['expect']['fcw']}==v['expect']['fcw']
        assert frame[11:17]==[1,12,0,1,0x20100,0] and not m.prints
        row('O',[*op[1:],m.r32(0x38),vm._s32(m.r32(0x3c))])
    def digest(values,h):
        for value in values:
            n=value&0xffffffff
            for _ in range(4):h=((h^(n&255))*1099511628211)&0xffffffffffffffff;n>>=8
        return h
    for operand in range(256):
      for fade in range(3):
       for size in [0,31,32]:
        m=vm.FieldMem();mem_fade(m,fade);frame=[0]*17
        flow.run_flow_op(m,bytes([0x2b,0x67,0x89,0xab,operand]),frame,[])
        sched=scheduler.Scheduler(m,[],0,None);wi=[0,frame[12],frame[13]]
        ticks=max(vm._s32(m.r32(0x3c)),0)+3;h=14695981039346656037
        waiting=1;sched.triggers=[(6,7)]*size
        for tick in range(ticks):
            if tick:
                waiting=sched.move_wait(wi);sched.triggers=[(6,7)]*size
            screen.move_fade(m,sched.add_trigger)
            h=digest([waiting,*[m.r32(o) for o in offsets],len(sched.triggers),
                *[v for t in sched.triggers for v in t],m.prints],h)
        frames_total+=ticks;row('L',[operand,fade,size,ticks,h])
    for trigger in range(36):
     for parameter in [0,99]:
        m=vm.FieldMem();sched=scheduler.Scheduler(m,[],0,None);sched.triggers=[(trigger,parameter)]
        wi=[0,12,0];result=sched.move_wait(wi);assert sched.triggers==[(trigger,parameter)]
        row('W',[trigger,parameter,result])
    class Graphics:
        colour=0
        def __init__(self):self.layers=[]
        def fill_rect(self,x,y,w,h):
            assert (x,y,w,h)==(0,0,640,384);self.layers.append(self.colour&0xffffffff)
    for fade in [0,1]:
     for count in [-1,0,1,2,3,254]:
      for mask in [0,1,2,3,128,255]:
        rec=[2,2,0,0,0x112233ff,2,4,0x6789abff,count] if fade else [0]*7+[0x6789abff,count]
        c=bytearray(256);c[0x69]=mask;g=Graphics();ss=screen_draw.ScreenState(g)
        screen_draw.draw_fade(ss,g,rec,c);row('D',[fade,count,mask,len(g.layers),*g.layers])
    path=R/'tests/fixtures/field_flash_model.txt';path.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
    for p in ['docs/formats/events.md','docs/development/contract_ffseraph_event_vm.md']:
        pin.pins[p]=sha(git(R.parent/'Python','show',ORACLE+':'+p))
    write(R/'reports/field-flash-authority-154.json',dict(oracle_commit=ORACLE,
        sources=[dict(path=p,sha256=h) for p,h in sorted(pin.pins.items())],
        original_binary_sha256=doc['so_sha256'],portable_schema=doc['schema'],
        cases=dict(counts),coupled_frames=frames_total,fixture_sha256=sha(path.read_bytes()),
        new_original_binary_calls=0,classification='IMPLEMENTATION GAP',genuine_re_blockers=[],
        scope='Original setup vectors, exhaustive signed-byte duration lifecycle/wait projections, trigger mapping and named draw-hook layers',
        adoption='Scoped flow/scheduler/screen/screen_draw consumption; wider global pins unchanged'))
    print(dict(counts),'coupled frames',frames_total)

if __name__=='__main__':main()
