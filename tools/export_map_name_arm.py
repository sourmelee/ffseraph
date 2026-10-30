"""Original map-name event, close predicate and draw call plan; no GPU claim."""
from pathlib import Path
import hashlib,json,random,struct,sys
R=Path(__file__).resolve().parents[1];OUT=Path(sys.argv[1])if len(sys.argv)>1 else R
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
helper=R/'build/disabled-layer-arm-source/arm_harness.py';binary=R.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so';decomp=R.parent/'Decomp/Functions/libjniproxy_c.c'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert sha(decomp)=='9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
sys.path[:0]=[str(R/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_X5,UC_ARM64_REG_X6
h=ArmHarness(str(binary),native=('GetBuffToWord','KeyTriggerEi','GetMapNameEi'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values()if token in n)
field,game,packet,result,constants,gfx,font,table,text,cut=[h.alloc(n)for n in (0x10000,0x60000,32,80,256,0x1000,256,8*8,128,128)]
h.set_applet(game);h.w64(game+0x44c90,constants);rows=['SERAPH_MAP_NAME_ARM_V1'];rng=random.Random(20261030);cases=0
for i in range(256):
 h.write(field,bytes([0xa5])*0x10000);h.write(result,bytes([0x5a])*80);old=rng.randrange(-2147483648,2147483648);replace=[0,1,2,127,255][i%5];ident=[-32768,-1,0,1,55,32767][i%6]
 h.w32(field+0x5b4,old);h.w8(field+0x5b1,i%2);h.write(packet,bytes([2,replace])+struct.pack('>h',ident));before=h.read(field,0x10000);h.calls.clear();h.null_hits.clear();h.call(find('10MoveScriptEPcPi'),field,packet,result);cases+=1
 assert not h.calls and not h.null_hits
 after=h.read(field,0x10000);copy=bytearray(after);copy[0x5b1]=before[0x5b1];copy[0x5b4:0x5b8]=before[0x5b4:0x5b8];assert copy==before and h.read(result,80)==bytes([0x5a])*80
 signed=lambda n:n if n<0x80000000 else n-0x100000000
 rows.append(f'S {i%2} {old} {replace} {ident} {h.r8(field+0x5b1)} {signed(h.r32(field+0x5b4))}')
moveEnd=0;steps=0;events=[]
h.retval[find('IsPlayerMoveEndEv')]=lambda a:events.append(1)or moveEnd
h.retval[find('GetReferenceVariableEiii')]=lambda a:events.append(2)or steps
for i in range(256):
 shown=i%2;moveEnd=i//2%2;limit=[0,1,3,255][i//4%4];steps=[limit,limit-1,limit+1,-1,2147483647][i//16%5];keys=[0,1,0x100000,0x20000,0x400000,0x80,0xdf0174,0x200000][i//3%8]
 h.write(field,bytes([0xa5])*0x10000);h.w8(field+0x5b1,shown);h.w8(constants+0x87,limit);h.w8(constants+0x2f,16);h.w32(game+0x17548,keys);before=h.read(field,0x10000);events.clear();h.calls.clear();h.null_hits.clear();h.call(find('MoveMapNameEv'),field);cases+=1
 assert not h.null_hits and all('IsPlayerMoveEnd' in name or 'GetReferenceVariable' in name for name,args in h.calls)
 after=h.read(field,0x10000);copy=bytearray(after);copy[0x5b1]=before[0x5b1];assert copy==before
 rows.append('M '+' '.join(map(str,[shown,keys,moveEnd,steps,limit,h.r8(field+0x5b1),len(events),*events])))
def string(p):
 raw=bytearray()
 for i in range(128):
  c=h.r8(p+i)
  if not c:break
  raw.append(c)
 return bytes(raw)
draws=[]
def cut_text(a):
 assert string(a[2])==b'\n';raw=string(a[1]).split(b'\n')[0];h.write(cut,raw+b'\0');return cut
h.retval[find('MesCutEPKcS1_')]=cut_text
draw_window=next(n for n in h.fstarts.values()if n.startswith('_ZN9GameClass10DrawWindow')and 'MtxGraphics3D' in n)
draw_string=next(n for n in h.fstarts.values()if n.startswith('_ZN13MtxGraphics3D10DrawString')and 'PKc' in n and n.endswith('iii'))
h.retval[draw_window]=lambda a:draws.append(('W',*a[2:5],h.uc.reg_read(UC_ARM64_REG_X5),h.uc.reg_read(UC_ARM64_REG_X6)))or 0
h.retval[draw_string]=lambda a:draws.append(('T',a[2],a[3],a[4],string(a[1]).hex()or '-'))or 0
for i in range(128):
 shown=i%2;ident=[-1,0,1,7,8,2147483647][i//2%6];fontOn=i//12%2
 h.write(field,bytes(0x10000));h.write(gfx,bytes(0x1000));h.w8(field+0x5b1,shown);h.w32(field+0x5b4,ident);h.w64(gfx+0x4b0,font if fontOn else 0);h.w32(gfx+0x4ac,0x12345678);h.w64(game+0x1a020,table);h.w32(game+0x1a030,8)
 h.write(text,b'First Line\nSecond Line\0')
 for k in range(8):h.w64(table+8*k,text)
 draws.clear();h.calls.clear();h.null_hits.clear();h.call(find('DrawMapNameEP13MtxGraphics3D'),field,gfx);cases+=1
 assert not h.null_hits
 allowed=('DrawWindow','DrawString','MesCut','SetSize')
 assert all(any(token in n for token in allowed)for n,args in h.calls),(i,h.calls)
 expected=int(bool(draws));assert expected==int(bool(shown and ident>0))
 if expected:assert draws[0]==('W',0,8,640,36,200)and draws[1][:4]==('T',320,26,18),(i,draws,h.calls)
 rows.append('D '+' '.join(map(str,[shown,ident,fontOn,expected,h.r32(gfx+0x4ac),draws[1][4]if expected else '-'])))
out=OUT/'tests/fixtures/map_name_arm.txt';out.parent.mkdir(parents=True,exist_ok=True);out.write_bytes(('\n'.join(rows)+'\n').encode())
metadata=dict(runtime='0.1.150',original_invocations=cases,event_cases=256,close_cases=256,draw_plan_cases=128,null_hits=0,binary_sha256=sha(binary),harness_sha256=sha(helper),decompile_sha256=sha(decomp),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(out),scope='MoveScript02 stores and unchanged field/result bytes; MoveMapName predicate with native KeyTrigger and observed step/reference providers; DrawMapName window/string/colour call plan with native GetMapName bounds. MesCut, font/window/string callbacks are observed seams; no native raster or whole field-frame claim.')
(OUT/'reports').mkdir(parents=True,exist_ok=True);(OUT/'reports/map-name-arm-150.json').write_text(json.dumps(metadata,indent=2)+'\n',encoding='utf-8',newline='\n');print('Exported',cases,'original map-name calls, zero NULL hits')
