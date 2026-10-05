"""Original far accumulator, deferred view request and minimap pixel generation."""
from pathlib import Path
import hashlib,json,random,struct,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),null_guard=True)
f,g,c,ctrl,scroll=h.alloc(0x10000),h.alloc(0x60000),h.alloc(512),h.alloc(256),h.alloc(48)
h.set_applet(g);h.w64(g+0x44c90,c);h.w64(f+0xdb00,ctrl);h.w64(f+0xdba8,scroll)
rng=random.Random(20261001);rows=[]
for case in range(128):
    n=case%4;factor=(0,1,3,16,128,255)[case%6];cells=[1+case%31,1+case%49]
    base=[rng.randint(-2000,2000),rng.randint(-2000,2000)];previous=[rng.randint(-2000,2000),rng.randint(-2000,2000)]
    before=[rng.randint(-2147483648,2147483647) for _ in range(12)]
    before[4],before[5]=[(0,120),(640,120),(-9,15),(2147483647,-2147483648)][case%4]
    h.w32(ctrl+0xa8,n);h.w8(c+0x98,factor);h.w32(f+0xdc18,cells[0]);h.w32(f+0xdc1c,cells[1])
    for i in range(2):h.w32(scroll+i*4,base[i]);h.w32(scroll+32+i*4,previous[i])
    h.write(f+0xdb18,struct.pack('<12i',*before));snapshot=h.read(f,0x10000)
    h.null_hits.clear();h.call('_ZN10FieldClass13MoveFarScrollEv',f)
    assert not h.calls and not h.null_hits,(h.call_names(),h.null_hits)
    out=struct.unpack('<12i',h.read(f+0xdb18,48));copy=bytearray(h.read(f,0x10000));copy[0xdb18:0xdb48]=snapshot[0xdb18:0xdb48];assert copy==snapshot
    rows.append(' '.join(map(str,('F',n,factor,*cells,*base,*previous,*before,*out))))
for case in range(32):
    old=(-1,0,1,2)[case%4];pending=case-9;h.w32(f+0xaf0,old);h.w32(f+0xaf4,pending)
    h.null_hits.clear();h.call('_ZN10FieldClass14ChangeViewModeEv',f)
    assert not h.calls and not h.null_hits
    rows.append(' '.join(map(str,('V',old,pending,h.r32(f+0xaf0,True),h.r32(f+0xaf4,True)))))
# Native CreateMiniMapImage owns palette/class/tile/padding loops. Platform
# allocation and GPU texture methods are prescribed, with pixels captured at upload.
q=ArmHarness(str(library),native=('MATH_',),null_guard=True)
field,game,constants,layer,sheets,texture=q.alloc(0x10000),q.alloc(0x60000),q.alloc(512),q.alloc(40),q.alloc(16),q.alloc(256)
q.set_applet(game);q.w64(game+0x44c90,constants);q.w64(field+0xdc40,layer);q.w64(field+0xdaf0,sheets)
palette=bytearray(512);palette[0xab]=4
palette[0xac:0xb8]=bytes((i*19+11)%256 for i in range(12))
palette[0xb8:0xc8]=bytes(i%4 for i in range(16));q.write(constants,palette)
for group in range(2):
    sheet=q.alloc(256*8);q.w64(sheets+group*8,sheet)
    for i in range(256):
        chip=q.alloc(44);q.w64(sheet+i*8,chip);q.w32(chip+36,(i+group*3)%16)
uploads=[];wraps=[]
def create(args):
    q.w32(texture+0x40,1<<(args[1]-1).bit_length());q.w32(texture+0x44,1<<(args[2]-1).bit_length());return 1
def upload(args):
    uploads.append(q.read(args[1],q.r32(texture+0x40)*q.r32(texture+0x44)*4));return 0
allowed=[]
for name in q.syms:
    if name.startswith('_Z') and ('_MALLOC' in name or '_FREE' in name):
        q.retval[name]=(lambda a:q.alloc(a[0])) if '_MALLOC' in name else 0;allowed.append(name)
    elif name=='_Z10GetTexturei':q.retval[name]=texture;allowed.append(name)
    elif name.startswith('_ZN10MtxTexture'):
        if '13CreateTextureEii' in name:q.retval[name]=create;allowed.append(name)
        elif '10SetImage2D' in name:q.retval[name]=upload;allowed.append(name)
        elif '11SetWrapMode' in name:q.retval[name]=lambda a:wraps.append(a[1:3]) or 0;allowed.append(name)
        elif '7ReleaseEv' in name or '10InitializeEv' in name:q.retval[name]=0;allowed.append(name)
for case in range(24):
    width=(1,3,5,9)[case%4];height=(1,5,7)[case//4%3];enabled=case%5!=0;wrapX=case%2;wrapY=case//2%2
    tiles=[((i+case)%2)*256+(i*7+case)%256 for i in range(width*height)]
    data=q.alloc(len(tiles)*2);q.write(data,struct.pack('<'+'H'*len(tiles),*tiles));q.w64(layer+16,data)
    q.w8(layer,int(enabled));q.w8(layer+3,wrapX);q.w8(layer+4,wrapY)
    q.w32(field+0xdc18,width);q.w32(field+0xdc1c,height);q.w32(field+0xdc38,1)
    uploads.clear();wraps.clear();q.null_hits.clear();ret=q.call('_ZN10FieldClass18CreateMiniMapImageEv',field)
    assert ret==110 and not q.null_hits,(ret,q.null_hits)
    assert len(uploads)==1 and wraps==[[0x2901 if wrapX else 0x812f,0x2901 if wrapY else 0x812f]],(q.call_names(),wraps,len(uploads))
    assert all(name in allowed for name,args in q.calls),q.call_names()
    rows.append(' '.join(map(str,('M',case,width,height,int(enabled),wrapX,wrapY,uploads[0].hex()))))
payload=('SERAPH_VIEW_TAIL_ARM_V1\n'+'\n'.join(rows)+'\n').encode()
(p/'tests/fixtures/field_view_tail_arm.txt').write_bytes(payload)
(p/'reports/field-view-tail-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),far_cases=128,view_cases=32,minimap_cases=24,far_view_prescribed_services=[],minimap_prescribed_services=sorted(set(allowed)),scope='Native far/view scalar behavior without stubs; native minimap palette/tile/class/padding loops with prescribed platform memory and GPU texture allocation/upload. CPU pixels and wrap arguments captured. Not whole SceneMain, renderer or frame verification.'),indent=2)+'\n')
print('Exported',len(rows),'view-tail ARM cases')
