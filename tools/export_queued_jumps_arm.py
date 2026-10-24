"""Original stationary jump lookahead, queue completion and controller scalars."""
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
native=('_ZN10FieldClass','MtxAnmCtrl4Exec','MtxAnmCtrl10SetAnimeID','MATH_','GetParabolaY','GameClass4Rand')
h=ArmHarness(str(binary),native=native,null_guard=True)
field,game,constants,types,layers,tiles,sheets,sheet,chip=[h.alloc(n) for n in (0x10000,0x60000,256,64,120,128,8,8,16)]
h.set_applet(game);h.w64(game+0x44c90,constants)
c=bytearray(256);c[0x32:0x35]=bytes([0,8,8]);c[0x37:0x3f]=bytes([12,10,8,6,4,3,2,1]);c[0x40]=5
c[0x42:0x49]=bytes([0,3,7,12,19,31,45]);c[0x4a:0x50]=bytes([8,16,24,32,40,48]);c[0x5b]=16
t=bytes([0,1,0,1,5,9,13,0,1,2,3]);h.write(types,t)
r=random.Random(20261024);rows=[];calls=0;draws=0;finished=0
queues=[[0x30],[0x30,0x30],[0x32],[0x32,0x32],[0x30,0x31,0x30,0x31],
 [0x30,0x10,0x33,0x32],[0x30,0x40,0x90],[0x30,0x25,0x31,0x30],
 [0x30,0x82,0x83,0x33,0x32],[0x30,0x31,0x10,0x30],[],[0x30]*32]
safe=[0xb,*range(0x10,0x14),*range(0x20,0x2e),0x30,0x32,*range(0x40,0x46),*range(0x80,0x8e),0x90,0x91,0x7f,0xff]
for case in range(512):
 h.write(field,bytes(0x10000));h.w64(field+0xfbc8,types)
 h.w32(field+0xdc18,8);h.w32(field+0xdc1c,8);h.w32(field+0xdc38,3);h.w64(field+0xdc40,layers)
 for i in range(3):h.w8(layers+i*40,1);h.w64(layers+i*40+16,tiles)
 h.w64(field+0xdaf0,sheets);h.w64(sheets,sheet);h.w64(sheet,chip)
 for i in range(64):h.w32(field+0xc68+i*200,-1)
 slot=[0,7,63][case%3];actor=field+0xc68+slot*200;ctrl=field+0x3e68+slot*0xf0
 a=[0]*50;a[0]=6;a[2]=case%3;a[3]=a[4]=4;a[5]=[-96,-1,0,32,123][case%5]
 a[6]=case%4;a[7]=2;a[11]=case%6;a[12]=[-2,-1,0,2,7][case%5];a[16]=case%5;a[17]=19
 a[18]=[0x4c03,0x4d03,0x4e03,0x4c13][case%4];a[20]=slot;a[21]=a[22]=144
 a[23]=a[24]=a[25]=case%4;a[26]=12;a[27]=3;a[28]=-1;a[29]=4;a[30]=3;a[38]=0x404
 a[40]=5;a[41]=case%8;a[42]=(case+1)%5;a[44]=1;a[46]=(case+3)%8
 mode=0 if case<256 else 1;command=0x30 if case%2 else 0x32;frequency=case%5;flags=3;enabled=case%7!=0
 if mode==0:
  q=[r.choice(safe) for _ in range(case%32)];cursor=r.randrange(len(q)+1)
  if case%3==0:q.insert(cursor,0x31 if case%2 else 0x33)
  a[33]=cursor;a[34]=len(q)
 else:
  q=queues[(case-256)%len(queues)];a[12]=2;a[16]=4;a[29]=2;a[30]=1
  a[33]=3;a[34]=6
  # Existing paired/empty contracts keep their recorded baseline-parameter seam.
  # New unmarked forms separately exercise distinct current/base values natively.
  unmarked=any(v in (0x30,0x32) and (i+1==len(q) or q[i+1] not in (0x31,0x33)) for i,v in enumerate(q))
  if not unmarked:a[41]=2;a[42]=frequency
  if case%16==0:a[29]=4;a[30]=4;a[17]=2
 queue=q+[0]*(32-len(q));h.write(actor,struct.pack('<50i',*a));h.write(field+0x7a68+slot*128,struct.pack('<32i',*queue))
 h.w64(field+0x9a68,field+0xc68);h.w32(ctrl+0x84,2);h.write(ctrl+0x88,struct.pack('<f',7.25));h.write(ctrl+0x94,struct.pack('<f',1.5));h.w8(ctrl+0x1a,enabled)
 c[0x5a]=[0,16,32,255][case//4%4];h.write(constants,c);used=h.rand_sequence([0x31415926]*100)
 def run(symbol,*args):
  global calls
  h.null_hits.clear();h.call(symbol,field,*args);calls+=1
  assert not h.null_hits,(case,h.null_hits)
  assert all('GetRand' in name for name,args in h.calls),(case,h.call_names())
 if mode==0:run('_ZN10FieldClass15SetCharaCommandEPiib',actor,command,0)
 else:run('_ZN10FieldClass24SetCharaEventActionStartEPiiiii',actor,5,frequency,flags,len(q))
 duration=h.r32(actor+26*4);limit=case%(duration+3) if mode==0 else (case-256)%81;elapsed=0
 for _ in range(limit):
  if mode and h.r32(actor+29*4)!=4:break
  run('_ZN10FieldClass15MoveCharaActionEPi' if mode==0 else '_ZN10FieldClass14MoveCharaEventEPi',actor);elapsed+=1
 out=struct.unpack('<50i',h.read(actor,200));seq=h.r32(ctrl+0x84,True);phase,rate=[struct.unpack('<f',h.read(ctrl+n,4))[0] for n in (0x88,0x94)]
 count=h.r32(field+0xf2cc);assert count<=32
 triggers=[h.r32(field+0xf2d0+i*8+j*4,True) for i in range(count) for j in range(2)]
 if mode and out[29]!=4:finished+=1
 draws+=len(used)
 rows.append([case,mode,command,elapsed,c[0x5a],int(enabled),frequency,flags,len(q),*a,*queue,*out,seq,phase,rate,count,*triggers,len(used)])
fixture=ROOT/'tests/fixtures/queued_jumps_arm.txt'
fixture.write_bytes(('SERAPH_QUEUED_JUMPS_ARM_V1\n'+' '.join(map(str,c))+'\n'+' '.join(map(str,t))+'\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode())
report=dict(cases=512,direct_cases=256,queue_cases=256,completed_queue_profiles=finished,original_invocations=calls,random_draws=draws,binary_sha256=sha(binary),harness_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',harness_sha256=sha(helper),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture=fixture.relative_to(ROOT).as_posix(),fixture_sha256=sha(fixture),null_hits=0,seams=['Only GetRand returns a recorded deterministic stream; GameClass::Rand, command lookahead, setup, motor, queue completion, triggers and controller scalar helpers execute natively.'],scope='Stationary flat noncollidable actors: bare/repeated/unterminated jumps, both end markers, look/property/pose rows, zero/full32-word queues, current cursors, active replacement, speed/frequency/height/flags, disabled clocks and post-owner-release RNG. Complete200-byte actors,32 queue words, controller sequence/phase/rate and ordered triggers. Moving/vertical/turning/random-lookahead destinations, wrap/layer transitions and collisions remain separate.')
(ROOT/'reports/queued-jumps-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8',newline='\n')
print('Exported512 stationary jump profiles;',calls,'original calls;',finished,'completed queues;',draws,'recorded random draws; zero NULL hits.')
