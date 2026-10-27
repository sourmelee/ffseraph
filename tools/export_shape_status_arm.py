"""Original ARM shape/status removal, application and model/palette requests."""
from pathlib import Path
import hashlib,json,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
decompile=ROOT.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decompile)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness,ARG_REGS
h=ArmHarness(str(binary),native=('ClsDeadChrStatusER','MATH_','GetCharacterParam','CalcMyTimer','ClearCommandER','ClsChrGuardER','AddCommandQueueER','AddMenuQueueER','GameClass4RandEi'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values()if token in n)
game,battle=h.alloc(0x50000),h.alloc(0x8bc8);h.set_applet(game)
actor=lambda k:battle+0x1a8+k*0x840
rows=['SERAPH_SHAPE_STATUS_ARM_V1'];counts={};calls=[];executions=0
def hook(token,fn):h.retval[find(token)]=fn
def record(code,*values):calls.extend([code,*map(int,values)]);return 0
hook('ResetPaletteEventEi',lambda a:record(1,a[1]))
hook('SetOriginalPaletteEi',lambda a:record(2,a[1]))
hook('SetPaletteColorEiiiiii',lambda a:record(3,*[h.uc.reg_read(reg)&0xffffffff for reg in ARG_REGS[1:7]]))
hook('FlushPaletteEi',lambda a:record(4))
hook('SetBtlPlayerModelER',lambda a:record(5,(a[1]-actor(0))//0x840))
hook('ReserveSE2Ei',lambda a:record(6,a[1]))
hook('ClsWaitEffectER',lambda a:record(7,(a[1]-actor(0))//0x840))
hook('SetMagicStatusER',lambda a:record(8,(a[1]-actor(0))//0x840,a[2],a[3]))
for name in h.fstarts.values():
 if name in('memcpy','memmove','memset'):h.retval[name]=lambda a,n=name:h.write(a[0],bytes(a[2])if n=='memset'else h.read(a[1],a[2]))or 0
def bw(off,value,width=4):rows.append(f'B {off} {width} {int(value)}');getattr(h,'w'+str(width*8))(battle+off,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def pointer(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def begin(kind,k):
 h.write(game,bytes(0x50000));h.write(battle,bytes(0x8bc8));calls.clear();h.calls.clear();h.null_hits.clear();rows.append(f'C {kind} {k}');counts[kind]=counts.get(kind,0)+1
def fnv(data):
 n=14695981039346656037
 for x in data:n=((n^x)*1099511628211)&0xffffffffffffffff
 return n
def normalized():
 data=bytearray(h.read(battle,0x8bc8))
 for off in[*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8),*range(0x7ff0,0x8058,8),*range(0x8060,0x80c8,8),*range(0x80c8,0x8130,8)]:
  ptr=int.from_bytes(data[off:off+8],'little')
  if actor(0)<=ptr<actor(13)and(ptr-actor(0))%0x840==0:data[off:off+8]=((ptr-actor(0))//0x840+1).to_bytes(8,'little')
 for k in range(13):data[0x1a8+k*0x840+0x648:0x1a8+k*0x840+0x650]=bytes(8)
 return data
def finish(kind,k):
 global executions
 calls.clear();h.calls.clear();h.null_hits.clear();raw=[0,1,31,9999,10000,2147483647,4294967295,1234,9876,4000,72,500,900,700,42];rows.append('R '+' '.join(map(str,raw)));used=h.rand_sequence(raw)
 result=h.call(find({'A':'AddStatusER','C':'ClsStatusER','T':'SetPlayerTransformER','L':'SetStatusPalER'}[kind]),battle,actor(k))&1
 if kind!='A':result=0
 executions+=1;assert not h.null_hits,(kind,k,h.null_hits)
 assert all(any(t in name for t in('ResetPaletteEvent','SetOriginalPalette','SetPaletteColor','FlushPalette','SetBtlPlayerModel','ReserveSE2','ClsWaitEffect','SetMagicStatus','memcpy','memmove','memset'))for name,_ in h.calls),(kind,h.calls)
 rows.append('E '+' '.join(map(str,[result,len(used),fnv(normalized()),len(calls),*calls])))
def rings(i,k):
 for base,head in((0x7ff0,0x7fe8),(0x8060,0x8058)):
  start=i%13;length=i%5;bw(head,start);bw(head+4,(start+length)%13)
  for j in range(length):
   other=[k,1,5,k][j];aw(other,4,other);pointer(base+8*((start+j)%13),other)
for kind in('A','C'):
 for i in range(512):
  k=(0,6)[i%2];begin(kind,k);aw(k,0,1,1);aw(k,4,k);aw(k,0x14,i%2)
  statuses=[0,3,4,8,15,0x10,0x20,0x30,0x40,0x100,0x140,0x170,0x597f,0x4000,0x580f,0x2000,0x2080]
  aw(k,0xb4,statuses[i//2%len(statuses)])
  aw(k,0xe4 if kind=='A'else 0xdc,([0x10,0x20,0x30,0x40,0x50,0x70,0x1f,0x2f,0x1810,0x1828,0x187f][i//3%11]if kind=='A'else[0x140,0x40,0x100,0x10,0x20,0x30,0x170,0xdf7f,0x5f7f][i//3%9]))
  bw(0x7de0,5);bw(0x7e8c,200);aw(k,0x68,31);aw(k,0x138,16);aw(k,0x2c,1010);aw(k,0x30,876)
  aw(k,0xb8,[0,0x3140000,0x10200000,0x430000][i//4%4]);aw(k,0xc0,[0,0x100104,0x18][i//5%3]);aw(k,0x9c,[0,0x10,0x506][i//6%3])
  for off in(0x638,0x500,0x1c4,0x22c,0x230,0x234,0x1d8,0x1fc,0x208,0x250,0x1f4,0x1f8):aw(k,off,123)
  rings(i,k);finish(kind,k)
for i in range(128):
 k=(0,6)[i%2];begin('T',k);aw(k,0,i//2%2,1);aw(k,4,k);aw(k,0x14,i//4%3);aw(k,0xbc,[0,0x4000,0xc000,0xffffffff][i//8%4]);finish('T',k)
object=h.alloc(0x200);images=h.alloc(16);image=[h.alloc(0x80),h.alloc(0x80)]
for j in range(2):h.w64(images+8*j,image[j]);h.w32(image[j]+0x58,14+j)
for i in range(128):
 k=(0,6)[i%2];begin('L',k);aw(k,0,i//2%2,1);aw(k,4,k);aw(k,0x14,i%2);aw(k,0x628,i//4%2,1);aw(k,0x62a,255,1);aw(k,0xb4,[0x40,0x50,0x70,0x140,0xc0,0x8040][i//8%6]);count=i//3%3;rows.append(f'O {count}')
 h.w64(actor(k)+0x648,object);h.w64(object+0x98,images);h.w32(object+0xa0,count);finish('L',k)
fixture=ROOT/'tests/fixtures/shape_status_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(profiles=counts,original_top_level_invocations=executions,null_hits=0,binary_sha256=sha(binary),decompile_sha256=sha(decompile),harness_sha256=sha(helper),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Original AddStatus/ClsStatus full images with Stone/shape priority, form toggles, signed cure masks, actual-bit intersection, command/ready-ring cleanup, SetPlayerTransform and Stone palette service requests.',seams=['Native ClsDeadChrStatus, ClsChrGuard and ClearCommand run unchanged. Auto-status, wait-effect, sound and model services are recorded; live runtime adapters cover the real model/images.','Palette cases compare original SetStatusPal requests and full battle images; C++ palette adapters validate resulting channels. No original GPU/pixel or gradual-stone addition/interval claim.'])
(ROOT/'reports/shape-status-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(report,indent=2))
