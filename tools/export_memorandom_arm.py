"""Original EndBattleMenu and SetCommand memory images; external list/pose seams recorded."""
from pathlib import Path
import hashlib,json,random,struct,sys
R=Path(__file__).resolve().parents[1];OUT=Path(sys.argv[1])if len(sys.argv)>1 else R
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=R/'build/disabled-layer-arm-source/arm_harness.py';binary=R.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so';decompile=R.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decompile)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(R/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
h=ArmHarness(str(binary),native=('SetCommandER','CalcMyTimer','MATH_','GetCharacterParam','AddCommandQueueER'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values()if token in n)
game,battle,member,command,lists=[h.alloc(n)for n in(0x50000,0x8bc8,0x4c4,0x30,6*0x120)]
h.set_applet(game);actor=lambda k:battle+0x1a8+k*0x840;slot=lambda p:(p-actor(0))//0x840
events=[]
def event(tag,value):events.append([tag,int(value)]);return 0
h.retval[find('GetCommandAbilityDataEi')]=lambda a:command
h.retval[find('ClsWaitEffectER')]=lambda a:event(1,slot(a[1]))
h.retval[find('SetChrWaitAnimER')]=lambda a:event(2,slot(a[1]))
h.retval[find('JobsMenuListControl7ReleaseEv')]=lambda a:event(3,(a[0]-lists)//0x120)
def fnv(raw):
 v=14695981039346656037
 for b in raw:v=((v^b)*1099511628211)&0xffffffffffffffff
 return v
boot=(R.parent/'Android/proper_obb/boot_data.dat').read_bytes();assert hashlib.sha256(boot).hexdigest()=='000631b91f5461ce61eb3faad41881b07b995ee334b4fc523ca05582059a6b1d'
p=struct.unpack_from('<I',boot,0x10)[0]+2;commands={}
for ident in range(struct.unpack_from('>H',boot,p-2)[0]):
 for _ in range(2):n=boot[p];p+=1+n
 b=boot[p:p+25];p+=25;raw=bytearray(0x30)
 for off,src,n in[(0x10,0,2),(0x12,2,1),(0x14,3,2),(0x16,5,1),(0x18,6,2),(0x1a,8,2),(0x1c,10,1),(0x1e,11,2),(0x20,13,4),(0x24,17,2),(0x26,19,1),(0x28,20,2),(0x2a,22,1),(0x2b,23,1),(0x2c,24,1)]:raw[off:off+n]=int.from_bytes(b[src:src+n],'big').to_bytes(n,'little')
 commands[ident]=bytes(raw)
rows=['SERAPH_MEMORANDOM_ARM_V1'];profiles={};executions=0
def bw(off,value,width=4):rows.append(f'B {off} {width} {value}');getattr(h,'w'+str(width*8))(battle+off,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def ptr(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def norm():
 raw=bytearray(h.read(battle,0x8bc8));raw[0x6e50:0x6e58]=(1).to_bytes(8,'little')
 for off in [0x6e20,*range(0x8060,0x80c8,8),*[0x1a8+k*0x840+0x4a0+j*8 for k in range(13)for j in range(4)]]:
  p=int.from_bytes(raw[off:off+8],'little')
  if actor(0)<=p<actor(13)and(p-actor(0))%0x840==0:raw[off:off+8]=(slot(p)+1).to_bytes(8,'little')
 for k in range(13):
  off=0x1a8+k*0x840+8
  if int.from_bytes(raw[off:off+8],'little')==member:raw[off:off+8]=(1).to_bytes(8,'little')
 return raw
for i in range(768):
 k=[0,1,4][i%3];confirmed=(i//4)%2;config=[1,0,2,-1][i//8%4];memo=(i//2)%2;cmd=[1,3,4][i//3%3];depth=[0,1,2,3,4][i//32%5]
 if memo and i%13==0:depth=[-1,5,0x7fffffff][i//13%3];cmd=3
 on=int(i%17!=0);phase=3 if i%19==0 else 2;null=int(not confirmed and i%16==0)
 rows.append(f'C {k} {cmd} {confirmed} {config}');key=f'memory{config}/memo{memo}/confirm{confirmed}';profiles[key]=profiles.get(key,0)+1
 for base,n in[(game,0x50000),(battle,0x8bc8),(member,0x4c4),(command,0x30),(lists,6*0x120)]:h.write(base,bytes(n))
 raw=bytearray(random.Random(202614900+i).randbytes(0x4c4));struct.pack_into('<i',raw,0x14c,[-100,0,25,100,0x7fffffff][i%5]);h.write(member,raw);rows.append('M '+raw.hex())
 h.write(command,commands[cmd]);rows.append('D '+commands[cmd].hex());h.w32(game+0x1a158,config);h.w64(battle+0x6e50,lists)
 bw(0x6e0d,on,1);bw(0x6dfc,phase);bw(0x6e28,cmd);bw(0x6e14,0x12345678);bw(0x7c4c,1,1);bw(0x7dec,0xabcfffff);bw(0x7de0,[0,1,5,100][i%4]);bw(0x7e8c,100)
 if not null:ptr(0x6e20,k)
 for j in range(13):aw(j,4,j)
 rows.append('MP '+str(k));h.w64(actor(k)+8,member)
 for off,value,width in[(0,1,1),(0x14,0,4),(0x68,20,4),(0x138,16,4),(0x478,depth,4),(0x4d0,i%5,4),(0xc0,(0x40000000 if memo else 0)|(0x20000000 if i&64 else 0)|0x100100,4),(0xbc,0x80000,4),(0xb8,0x13b00000 if i&32 else 0,4)]:aw(k,off,value,width)
 for j in range(4):
  aw(k,0x47c+4*j,0x12340000+i+j);aw(k,0x48c+j,(i+j)&255,1);aw(k,0x490+4*j,0x87650000+i+j);aw(k,0x4c0+4*j,0x32100000+i+j)
  if(i+j)%3:ptr(0x1a8+k*0x840+0x4a0+j*8,(i+j)%13)
 h.calls.clear();h.null_hits.clear();events.clear();used=h.rand_sequence([]);h.call(find('EndBattleMenuEb'),battle,confirmed);executions+=1
 assert not h.null_hits,(i,h.null_hits)
 allowed=('GetCommandAbilityData','ClsWaitEffect','SetChrWaitAnim','JobsMenuListControl7Release')
 assert all(any(x in n for x in allowed)for n,_ in h.calls),(i,h.calls)
 assert not used
 rows.append('E '+' '.join(map(str,[fnv(norm()),fnv(h.read(member,0x4c4)),len(events),*[v for e in events for v in e]])))
fixture=OUT/'tests/fixtures/memorandom_arm.txt';fixture.parent.mkdir(parents=True,exist_ok=True);fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(original_top_level_invocations=executions,null_hits=0,profiles=profiles,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(decompile),boot_sha256=hashlib.sha256(boot).hexdigest(),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),scope='Complete original EndBattleMenu with native SetCommand, timer and queue; all battle/member bytes, RNG and ordered external list/pose/wait calls.',seams=['Allocated original-layout lists; six Release calls are observed, their widget internals are separately owned by the live menu. No live, whole-GPU or general Auto-battle claim.'])
(OUT/'reports').mkdir(parents=True,exist_ok=True);(OUT/'reports/memorandom-arm-149.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps(manifest,indent=2))
