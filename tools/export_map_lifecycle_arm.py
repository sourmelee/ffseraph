"""Isolated InitPlayer state and lifecycle call ordering, not full InitInit parity."""
from pathlib import Path
import hashlib,json,struct,sys
project=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness
library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('CompressPosition','SetCharaCommand','CommandTo','SetCharaAction',
    'CalcCharaAnimeSpeed','MtxAnmCtrl10SetAnimeID','MATH_'),null_guard=True)
field=h.alloc(0x10000);game=h.alloc(0x60000);constants=h.alloc(256);types=h.alloc(64)
h.set_applet(game);h.w64(game+0x44c90,constants);h.w64(field+0xfbc8,types)
actor=field+0xc68;ctrl=field+0x3e68;h.w64(field+0x9a68,actor)
c=bytearray(256);c[11]=125;c[0x35]=3;c[0x36]=4;c[0x41]=2;c[0x59]=16;c[0x49]=1;c[0x51]=4
c[0x42:0x49]=bytes([0,3,7,12,19,31,45]);c[0x4a:0x50]=bytes([8,16,24,32,40,48])
t=bytes([0,1,0,1,5,9,13,0,1,2,3]);h.write(constants,c);h.write(types,t)
h.call('_ZN10FieldClass9InitCharaEv',field)
assert not h.calls and not h.null_hits
initial=list(struct.unpack('<50i',h.read(actor,200)));rows=[]
for case in range(64):
    before=initial[:];before[18]|=[0,0x100,0x200,0x10][case%4]
    before[29]=[0,3,4,5][(case//4)%4];before[28]=19;before[33]=2;before[34]=7
    h.write(actor,struct.pack('<50i',*before));h.w32(ctrl+0x84,0);h.write(ctrl+0x88,struct.pack('<f',0));h.write(ctrl+0x94,struct.pack('<f',1))
    params=[case%3,[-7,0,1,127][case%4],[-3,1,12,255][(case//4)%4],case%8]
    h.null_hits.clear();h.call('_ZN10FieldClass10InitPlayerEiiii',field,*params)
    assert not h.calls,h.call_names()
    assert not h.null_hits,h.null_hits
    output=struct.unpack('<50i',h.read(actor,200))
    seq=h.r32(ctrl+0x84,True);phase,=struct.unpack('<f',h.read(ctrl+0x88,4));rate,=struct.unpack('<f',h.read(ctrl+0x94,4))
    rows.append([*params,*before,*output,seq,phase,rate])
payload=('SERAPH_MAP_LIFECYCLE_ARM_V1\n'+' '.join(map(str,c))+'\n'+' '.join(map(str,t))+'\n'+
    '\n'.join(' '.join(map(str,r)) for r in rows)+'\n').encode()
(project/'tests/fixtures/field_map_lifecycle_arm.txt').write_bytes(payload)

# Call-order probes deliberately leave callees as recorded seams. No synthetic
# return here is evidence that the corresponding service has been implemented.
q=ArmHarness(str(library),native=('GetBuffToWord',),null_guard=True)
f=q.alloc(0x10000);g=q.alloc(0x60000);k=q.alloc(256)
q.set_applet(g);q.w64(g+0x44c90,k);q.w64(f+0xfbc0,k)
order={}
for name in ['ReleaseProcess','InitInit','ModeInit']:
    q.w32(f+0xc18,0x10000)
    if name=='ModeInit':
        touch=q.alloc(32);q.retval['_Z12GetTouchInfov']=touch
    q.null_hits.clear();q.call('_ZN10FieldClass'+str(len(name))+name+'Ev',f)
    assert not q.null_hits,(name,q.null_hits)
    order[name]=[]
    for n,args in q.calls:
        if order[name] and order[name][-1]['symbol']==n:order[name][-1]['count']+=1
        else:order[name].append(dict(symbol=n,count=1))

# Actual far parent2 GetAnimeRect: native scalar routine, native MATH helpers.
from unicorn.arm64_const import UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3
v=ArmHarness(str(library),native=('MATH_',),null_guard=True)
blob=(project.parent/'Android/proper_obb/feanm.dat').read_bytes()
base=struct.unpack_from('<I',blob,12)[0];sections=struct.unpack_from('<6I',blob,base)
data=v.alloc(len(blob));v.write(data,blob);anm=v.alloc(0x50)
count,frames,images=struct.unpack_from('<IHH',blob,base+sections[0])
v.w32(anm+8,count);v.w32(anm+12,frames);v.w32(anm+16,images)
for dst,section in [(0x20,1),(0x28,2),(0x38,4),(0x40,5)]:v.w64(anm+dst,data+base+sections[section])
v.call('_ZN10MtxAnmData12GetAnimeRectEi',anm,0)
assert not v.calls and not v.null_hits,(v.call_names(),v.null_hits)
rect=[struct.unpack('<f',struct.pack('<I',v.uc.reg_read(reg)))[0] for reg in [UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3]]

# Verify LoadMapInfo forwards the far palette despite the decompiler's truncated
# LoadFar signature. ROM byte reading/allocation are prescribed seams.
idx=(project.parent/'Android/proper_obb/mpkh0.dat').read_bytes();cw,iw,sw,packs=idx[4:8];at=8;destination=None
def integer(width):
    global at
    n=int.from_bytes(idx[at:at+width],'big',signed=True);at+=width;return n
for pack in range(packs):
    offset=0
    for _ in range(integer(cw)):
        ident,size=integer(iw),integer(sw)
        if ident==101:destination=(pack,offset,size)
        offset+=size
assert destination
pack,offset,size=destination
chunk=(project.parent/f'Android/proper_obb/mpk0_{pack}.dat').read_bytes()[offset:offset+size]
r=ArmHarness(str(library),native=('GameClass8GetColor',),null_guard=True)
rf=r.alloc(0x10000);rg=r.alloc(0x60000);rp=r.alloc(len(chunk));r.write(rp,chunk);r.set_applet(rg)
cursor=4
def read_number(width,signed=False):
    def read(args):
        global cursor
        n=int.from_bytes(chunk[cursor:cursor+width],'big',signed=signed);cursor+=width;return n
    return read
def copy_bytes(args):
    global cursor
    count=args[3];r.write(args[1]+args[2],chunk[cursor:cursor+count]);cursor+=count;return 0
def skip(args):
    global cursor
    cursor+=args[1];return 0
for name in r.syms:
    if 'RomReadUByteEv' in name or 'RomReadBooleanEv' in name:r.retval[name]=read_number(1)
    elif 'RomReadByteEv' in name:r.retval[name]=read_number(1,True)
    elif 'RomReadShortBigEv' in name:r.retval[name]=read_number(2,True)
    elif 'RomReadIntBigEv' in name:r.retval[name]=read_number(4,True)
    elif '7RomReadE' in name:r.retval[name]=copy_bytes
    elif 'RomReadSkipEi' in name:r.retval[name]=skip
    elif 'GetRomPointEv' in name:r.retval[name]=lambda args:cursor-4
    elif '_MALLOC' in name:r.retval[name]=lambda args:r.alloc(args[0])
r.call('_ZN10FieldClass11LoadMapInfoEPci',rf,rp+4,0)
assert not r.null_hits,r.null_hits
far_calls=[args[1:3] for name,args in r.calls if '7LoadFarEii' in name]
assert far_calls==[[2,0]],far_calls
(project/'reports/field-map-lifecycle-arm.json').write_text(json.dumps(dict(
    binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),init_player_cases=len(rows),
    native_player_helpers=list(h.native),player_prescribed_services=[],null_guard=True,
    lifecycle_scope='Top-level original ReleaseProcess, InitInit and ModeInit call ordering only; callees are recorded seams, NOT whole-lifecycle verification.',
    call_order=order,far_parent2_rect=rect,far_rect_scope='Native GetAnimeRect on actual feanm.dat parent2; parsed native data pointers, native MATH helpers; no controller allocation/rendering claim.',
    map101_sha256=hashlib.sha256(chunk).hexdigest(),load_map_info_far_arguments=far_calls,
    map_info_scope='Native LoadMapInfo with actual Map101 bytes; prescribed ROM reading and allocation; child image/far/encounter services recorded, not executed.'),indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'native InitPlayer cases and three isolated lifecycle call-order probes')
