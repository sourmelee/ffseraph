"""Original wait2 polling with a supplied touch-object pointer (no touch active)."""
from pathlib import Path
import hashlib,json,random,struct,sys
project=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness
library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('UpdateWait','SetTriggerKeyPush','GameClass8KeyState','GameClass11AddKeyState','SetVariable','GetBuffToLong'),null_guard=True)
field=h.alloc(0x10000);game=h.alloc(0x60000);touch=h.alloc(128);wait=h.alloc(16);registry=h.alloc(80)
h.set_applet(game);h.retval['_Z12GetTouchInfov']=touch
symbols={k:v for k,v in h.syms.items() if 'ObservedKeyStates' in k or 'IndexToScriptKeyStates' in k}
tables={k:list(struct.unpack('<8I',h.read(v,32))) for k,v in symbols.items()}
print(tables)
rng=random.Random(20260929);rows=[]
for i in range(512):
    mask=i%256;keys=0 if i%7==0 else rng.getrandbits(32);count=[0,1,3,31,32][i%5]
    # Global variable3, avoiding any external variable-bank services.
    parameter=(3<<8)|mask
    queue=[(rng.choice([2,2,3,16]),rng.randrange(256)) for _ in range(count)]
    h.write(field,bytes(0x10000));h.w32(field+0xf2cc,count);h.w32(field+0xe7b8,77)
    for j,(typ,val) in enumerate(queue):h.write(field+0xf2d0+8*j,struct.pack('<2i',typ,val))
    h.w32(game+0x17544,keys);h.write(wait,struct.pack('<3I',5,2,parameter));h.null_hits.clear()
    ret=h.call('_ZN10FieldClass8MoveWaitEPiS0_',field,wait,registry)&1
    assert not h.null_hits,h.null_hits
    unexpected=set(h.call_names())-{'_Z12GetTouchInfov','_ZN9GameClass8_sprintfEPKcz'}
    assert not unexpected,unexpected
    after=[list(struct.unpack('<2i',h.read(field+0xf2d0+j*8,8))) for j in range(h.r32(field+0xf2cc))]
    row=[parameter,keys,count,*[x for q in queue for x in q],ret,h.r32(wait+4),h.r32(wait+8),h.r32(field+0xe7b8),h.r32(game+0x17544),len(after),*[x for q in after for x in q]]
    rows.append('K '+' '.join(map(str,row)))
packet=h.alloc(16);result=h.alloc(80)
for i in range(64):
    value=rng.getrandbits(32);h.write(packet,bytes([0x67])+value.to_bytes(4,'big'));h.write(result,bytes(80));h.null_hits.clear()
    h.call('_ZN10FieldClass10MoveScriptEPcPi',field,packet,result)
    assert not h.calls,h.call_names()
    assert not h.null_hits,h.null_hits
    rows.append('P '+' '.join(map(str,[value,*struct.unpack('<6I',h.read(result+44,24))])))
payload=('SERAPH_KEY_WAIT_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(project/'tests/fixtures/field_key_wait_arm.txt').write_bytes(payload)
(project/'reports/field-key-wait-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),
    cases=len(rows),seed=20260929,tables=tables,native_helpers=list(h.native),
    prescribed_services=['GetTouchInfo returns a supplied zeroed touch object (no touch)', '_sprintf overflow logging returns zero'],
    scope='512 original MoveWait/UpdateWait/SetTriggerKeyPush/KeyState/AddKeyState/SetVariable chains plus64 original opcode67 packets. No-touch keyboard path, global variable3; all unexpected callees and NULL accesses rejected.'),indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'key wait ARM cases')
