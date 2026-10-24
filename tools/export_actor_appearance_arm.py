"""Original0x5A dispatch/source/mask/metadata/override arithmetic with named seams."""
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
h=ArmHarness(str(binary),native=('GetCharaOfEventID','GetCharaImageInfo','CharaAnimeTypeToTop','CharaAnimeTypeToDir','UpdateCharaAnimeChanged','EventIDToIndex','GetEventData','GetEventID','GetCommonEventCount','GetPartyMemberData','GetControlMemberPos','GetBuffTo','MATH_'),null_guard=True)
game,field,fc,packet,context,table,headers=[h.alloc(n) for n in (0x50000,0x10000,512,32,64,16,128)]
h.set_applet(game);h.w64(game+0x44c90,fc)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
signed=lambda x:x-0x100000000 if x&0x80000000 else x
r=random.Random(20261024);rows=[];indices=[32,47,111,191,255]
for case in range(512):
 h.write(field,bytes(0x10000));h.write(headers,bytes(128));h.write(context,bytes(64));h.write(game+0x1a180,bytes(8*0x4c4))
 target=8 if case%2 else 125;slot=1 if target==8 else 0;mode=[0,1,2,3,255][case%5];mask=0 if case%8==0 else r.randrange(256);indirect=r.randrange(256)
 party=[r.choice([-1,*range(8)]) for _ in range(8)]
 if all(x<0 for x in party):party[0]=0
 members=[(r.randrange(17),r.choice([-32768,-1,0,111,255,32767]),r.randrange(4)) for _ in range(8)]
 keys=[(r.randrange(256),r.randrange(4)) for _ in range(3)]
 words=[[signed(r.getrandbits(32)) for _ in range(50)] for i in range(3)]
 for i,eid in enumerate([125,8,9]):words[i][0]=eid;words[i][1]=i;words[i][20]=i;words[i][43]=r.randrange(17);words[i][7]=r.randrange(17)
 defaults=[r.randrange(256),r.randrange(4),r.randrange(256),r.randrange(4)]
 if case%8==0:
  if target==8:defaults[:2]=keys[slot]
  else:
   first=next(x for x in party if x>=0);members[first]=(members[first][0],keys[slot][0],keys[slot][1])
 values=[target,r.randrange(17),r.choice([-1,0,23,111,255]),r.choice([-1,0,3,255]),r.choice([-2147483648,-1,0,1,2,4,17,2147483647])]
 if mode==1:values[1]=r.randrange(8)
 elif mode==2:values[1]=r.choice([i for i,x in enumerate(party) if x>=0])
 elif mode==3:values[1]=r.choice([8,9,125])
 raw=[]
 for i,v in enumerate(values):
  if indirect&(1<<i):raw.append(indices[i]);h.w32(field+0xe9ac+4*indices[i],v)
  else:values[i]=v&255;raw.append(values[i])
 data=bytes([0x5a,mode,mask,indirect,*raw]);h.write(packet,data)
 for i in range(64):h.w32(field+0xc68+200*i,-1)
 for i in range(3):h.write(field+0xc68+200*i,struct.pack('<50i',*words[i]))
 h.w64(field+0x9a68,field+0xc68);h.w32(game+0x21424,0)
 for i,eid in enumerate(party):h.w32(game+0x21428+4*i,eid)
 for i,(parent,image,palette) in enumerate(members):p=game+0x1a180+0x4c4*i;h.write(p+0xb6,struct.pack('<hBB',image,palette,parent))
 for i in range(64):h.w32(field+0x9a78+12*i,-1);h.w32(field+0x9a7c+12*i,0)
 for i,(image,palette) in enumerate(keys):h.w32(field+0x9a78+12*i,image);h.w32(field+0x9a7c+12*i,palette)
 h.w32(field+0xf3d8,2);h.w32(field+0xf3f8,0);h.w64(field+0xf3e0,table)
 for i,eid in enumerate([8,9]):p=headers+64*i;h.w64(table+8*i,p);h.write(p,eid.to_bytes(2,'big'));h.w8(p+43,defaults[2*i]);h.w8(p+45,defaults[2*i+1])
 calls=[]
 def load(args):
  ptr=args[1];calls.extend([1,(ptr-field-0xc68)//200,signed(args[2]&0xffffffff),signed(args[3]&0xffffffff)])
  h.w32(field+0x9a78+36,args[2]);h.w32(field+0x9a7c+36,args[3]);h.w32(ptr+4,3);return 0
 def command(args):calls.extend([2,(args[1]-field-0xc68)//200,args[2],args[3]]);return 0
 def bind(args):calls.extend([3,(args[1]-field-0xc68)//200,h.r32(args[1]+0xac,True),h.r32(args[1]+0x1c,True)]);return 0
 h.retval[find('LoadCharaImageEPiii')]=load;h.retval[find('SetCharaCommandEPiib')]=command;h.retval[find('SetCharaAnimeControlEPi')]=bind
 h.calls.clear();h.null_hits.clear();h.call(find('MoveScriptEPcPi'),field,packet,context)
 assert not h.null_hits,(case,h.null_hits)
 assert len(calls)==12,(case,calls,h.calls)
 assert all(any(s in n for s in ['LoadCharaImageEPiii','SetCharaCommandEPiib','SetCharaAnimeControlEPi']) for n,args in h.calls),(case,h.calls)
 result=struct.unpack('<50i',h.read(field+0xc68+200*slot,200));scratch=struct.unpack('<10i',h.read(field+0xf46c,40))
 rows.append([case,*data,*values,*party,*[v for triple in members for v in triple],*[v for pair in keys for v in pair],*defaults,*[v for actor in words for v in actor],*result,*scratch,*calls])
fixture=ROOT/'tests/fixtures/actor_appearance_arm.txt'
fixture.write_bytes(('SERAPH_ACTOR_APPEARANCE_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode())
report=dict(cases=512,original_invocations=512,binary_sha256=sha(binary),harness_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',harness_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),null_hits=0,seams=['LoadCharaImage records image/palette and prescribes registry slot3; registry lifetime is separately tested with actual FieldResources.','SetCharaCommand records0x90/false without changing scalars; live uses the existing native-verified keyboard command owner.','SetCharaAnimeControl records parent/sequence; live binds actual data/image/clock owners.'],native='MoveScript decoding/indirection, every source mode/mask, member and party lookup, caller/other actor copies, signed animation base/direction and UpdateCharaAnimeChanged execute natively. Complete200-byte target and40-byte scratch compared; invalid source mode zero tuple preserved.')
(ROOT/'reports/actor-appearance-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8',newline='\n')
print('Exported512 original0x5A dispatcher profiles; all source modes, masks and indirection; zero NULL accesses.')
