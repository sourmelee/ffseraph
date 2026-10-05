"""NameInputFunc and MenuFunc timer/input branches; explicit C-string/UI seams."""
from pathlib import Path
import hashlib,json,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest();assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('13NameInputFuncEv','8MenuFuncEv','14SoundCtrlClass9ReserveSE'),null_guard=True)
game,menu,backup,touch=[h.alloc(n) for n in (0x60000,0x2000,128,64)];h.set_applet(game)
def cstr(at):
    out=bytearray()
    while h.r8(at+len(out)):out.append(h.r8(at+len(out)))
    return bytes(out)
def strcpy(a):
    b=cstr(a[1]);assert len(b)<a[2];h.write(a[0],b+b'\0');return a[0]
h.retval['__strcpy_chk']=strcpy;h.retval['strlen']=lambda a:len(cstr(a[0]))
symbols=list(h.fstarts.values());find=lambda s:next(n for n in symbols if s in n)
h.retval['_Z12GetTouchInfov']=touch
rows=[];seams=set()
for case in range(256):
    h.write(game+0xb0,bytes(64));h.w32(game+0xb0+0x14,99);h.write(menu,bytes(0x2000))
    target=case%21;action=(case//4)%3;status=(0,0,0,2)[case%4]
    text=('', 'Sol', 'Custom', 'Aigis')[case//12%4];fallback='Dusk';before='Old';h.write(backup,fallback.encode()+b'\0')
    h.write(menu+0x5b0,text.encode()+b'\0');h.w64(menu+0x5d8,backup);h.w32(menu+0x5e0,target);h.w32(menu+0x40,status)
    h.w32(menu+0xba8,(0,0x162,0x163)[action]);h.write(game+0x1a180+target*0x4c4,before.encode()+b'\0')
    kind='N' if case<128 else 'M';stage=(case//4)%3;elapsed=(0,4,5,6)[case%4];frames=13
    h.w32(menu+0x10,15);h.w32(menu+0x14,15);h.w32(menu+4,stage);h.w32(menu+8,elapsed);h.w32(menu+0x18,frames)
    ticks=1 if kind=='N' else 1+(case//12)%8;done=0;calls=0
    for _ in range(ticks):
        h.null_hits.clear();done=h.call(find('13NameInputFuncEv' if kind=='N' else '8MenuFuncEv'),menu)&1
        assert not h.null_hits,(case,h.call_names(),h.null_hits)
        for name,args in h.calls:
            assert name=='__strcpy_chk' or name=='strlen' or 'GetTouchInfo' in name or 'MoveWidget' in name,(name,args)
            seams.add(name)
        calls+=1
        if kind=='M' and done:break
    rows.append([kind,action,target,status,stage,elapsed,frames,calls,text,fallback,before,cstr(menu+0x5b0).decode(),cstr(game+0x1a180+target*0x4c4).decode(),done,h.r32(menu+4),h.r32(menu+8),h.r32(menu+0x18),h.r32(game+0xb0+0x14),h.r8(game+0xb0+1),h.r8(game+0xb0+0x1d),h.r32(game+0xb0+8)])
payload=('SERAPH_FIELD_NAME_ARM_V1\n'+'\n'.join(' '.join(json.dumps(v) if isinstance(v,str) and len(v)!=1 else str(v) for v in row) for row in rows)+'\n').encode()
(p/'tests/fixtures/field_name_arm.txt').write_bytes(payload)
(p/'reports/field-name-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=256,name_func=128,menu_func=128,native=['NameInputFunc','MenuFunc','ReserveSE'],prescribed_services=sorted(seams),scope='All name/member mutations, return, MenuFunc stage/timer/frame and sound reservation. libc strlen/checked-copy semantics, no touched input and unchanged widget input prescribed. No menu initialization/render/model allocation or platform editor claimed; NULL guard clean.'),indent=2)+'\n')
print('Exported256 name/menu ARM records')
