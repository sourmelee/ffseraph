"""Pinned original EXP/LevelUp, Win continuation and effect environment contracts."""
from pathlib import Path
import hashlib,json,random,struct,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3,UC_ARM64_REG_X5
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=('GameClass6AddExp','GameClass7LevelUp','IsMemberAddApEnable','MATH_','BattleScaduleWinEv','color4f3Add','MtxGraphics3D11BindTexture'),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,levels,gfx,texture,color,jobs=[h.alloc(n) for n in [0x50000,0x8bc8,2+99*9,0x600,0x80,16,0x98]]
h.set_applet(game);h.w64(game+0x213f8,levels);h.w64(game+0x4ddd0,jobs)
rng=random.Random(20261022);rows=['SERAPH_BATTLE_FINISH_ARM_V1'];edges=[-2147483648,-1000,-1,0,1,99,100,1000,2147483647]
def fnv(raw):
 n=14695981039346656037
 for c in raw:n=((n^c)*1099511628211)&0xffffffffffffffff
 return n
def member(i):return game+0x1a180+i*0x4c4
refresh=[]
def set_job(a):
 assert a[0]==game and a[2]==0
 refresh.append((a[1]-member(0))//0x4c4);return 0
h.retval[find('SetJobStatusER13MEMBER_STATUSb')]=set_job
strings={}
def string(text):
 if text not in strings:
  strings[text]=h.alloc(len(text)+1);h.write(strings[text],text.encode()+b'\0')
 return strings[text]
def cstr(p):return h.read(p,256).split(b'\0')[0].decode()
def copy(a):
 raw=cstr(a[1]).encode()+b'\0';assert len(raw)<=a[2];h.write(a[0],raw);return a[0]
h.retval[find('GetSystemMessageEi')]=lambda a:string('LEVEL')
h.retval['__strcpy_chk']=copy
def check_calls(allowed):
 assert not h.null_hits,h.null_hits
 assert all(n in allowed for n,_ in h.calls),h.calls
for case in range(512):
 active=case%2;slot=rng.choice([-1,0,1,2,3,4,5,6,7,8,9,2147483647]);amount=rng.choice(edges);exp=rng.choice(edges);old=rng.choice([-128,-1,0,1,2,97,98,127]);ids=[rng.choice([-1,*range(24)]) for _ in range(24)]
 thresholds=[i*i*11 for i in range(99)];thresholds[98]=rng.choice([thresholds[98],-1,0,2147483647])
 for i,n in enumerate(ids):h.w32(game+0x21428+i*4,n)
 h.w32(game+0x21424,active);h.w32(game+0x17654,77)
 for i,n in enumerate(thresholds):h.write(levels+7+i*9,struct.pack('>i',n))
 for i in range(24):h.write(member(i),bytes(0x4c4));h.w32(member(i)+0x38,exp);h.w8(member(i)+0x114,old)
 before=h.read(game,0x50000);refresh=[]
 h.call(find('GameClass6AddExpEii'),game,slot,amount);check_calls(set())
 refresh=[];result=h.call(find('GameClass7LevelUpEi'),game,slot)&1;check_calls({find('SetJobStatusER13MEMBER_STATUSb')})
 after=bytearray(h.read(game,0x50000));after[0x17654:0x17658]=before[0x17654:0x17658]
 for i in range(24):after[0x1a1b8+i*0x4c4:0x1a1bc+i*0x4c4]=before[0x1a1b8+i*0x4c4:0x1a1bc+i*0x4c4]
 assert after==before
 rows.append('E '+' '.join(map(str,[case,active,slot,amount,exp,old,result,h.r32(game+0x17654),len(refresh),*refresh])))
 rows.append('p '+' '.join(map(str,ids)));rows.append('l '+' '.join(map(str,thresholds)))
 rows.append('r '+' '.join(str(h.r32(member(i)+0x38,True)) for i in range(24)))
# Win: EXP/LevelUp run natively; SetJobStatus is the already separately verified refresh seam.
win_phases=[2,3,4,5,100,101,104,200,201,300]
for case in range(320):
 h.write(battle,bytes(0x8bc8));phase=win_phases[case%len(win_phases)];count=5;index=case%7;exp=rng.choice([0,1,12,999]);flags=rng.getrandbits(32)
 for i in range(24):h.w32(game+0x21428+i*4,i if i<8 else -1)
 h.w32(game+0x21424,0);h.w32(game+0x17654,77);h.w32(h.syms['g_ActivePartyCount'],count)
 for i in range(99):h.write(levels+7+i*9,struct.pack('>i',i*100))
 old=-1 if case<64 else 98
 for i in range(24):h.write(member(i),bytes(0x4c4));h.w32(member(i)+0x38,0);h.w8(member(i)+0x114,old)
 for off,n in [(0x6dfc,3),(0x6e00,phase),(0x6e04,index),(0x7e04,exp),(0x7dec,flags),(0xa8,0xabcdefe0),(0x7df4,0x400),(0x7c6c,1)]:h.w32(battle+off,n)
 actors=[]
 for i in range(13):
  present=rng.randrange(2);status=rng.choice([0,1,0x40,0x80,0xc0]);a=battle+0x1a8+i*0x840
  h.w8(a,present);h.w32(a+4,i);h.w32(a+0xb4,status);h.w64(a+8,member(i));actors.extend([present,status])
 before=h.read(game,0x50000);refresh=[];h.call(find('BattleScaduleWinEv'),battle);check_calls({find('SetJobStatusER13MEMBER_STATUSb'),find('GetSystemMessageEi'),'__strcpy_chk'})
 raw=bytearray(h.read(game,0x50000));raw[0x17654:0x17658]=before[0x17654:0x17658]
 for i in range(24):raw[0x1a1b8+i*0x4c4:0x1a1bc+i*0x4c4]=before[0x1a1b8+i*0x4c4:0x1a1bc+i*0x4c4]
 assert raw==before
 normalized=bytearray(h.read(battle,0x8bc8))
 for i in range(13):normalized[0x1b0+i*0x840:0x1b8+i*0x840]=(i+1).to_bytes(8,'little')
 rows.append('W '+' '.join(map(str,[case,phase,count,index,exp,flags,old,*actors])))
 rows.append('b '+str(fnv(normalized))+' '+str(h.r32(game+0x17654))+' '+' '.join(str(h.r32(member(i)+0x38,True)) for i in range(8)))
 rows.append('f '+' '.join(map(str,[len(refresh),*refresh])))
# BindTexture: GPU functions record exact float words; texture upload is a service seam.
gl=[]
def record_color(a):gl.append(('c',[h.uc.reg_read(r) for r in [UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3]]));return 0
def record_env(a):gl.append(('v',list(struct.unpack('<4I',h.read(a[2],16)))));return 0
def record_blend(a):gl.append(('i',[a[2]]));return 0
h.retval['glColor4f']=record_color;h.retval['glTexEnvfv']=record_env;h.retval['glTexEnvi']=record_blend
bind=find('MtxGraphics3D11BindTextureER10MtxTextureR7color4f')
for case in range(256):
 mode=case%4;blend=[0x2100,0xbe2][case%2];rgba=rng.getrandbits(32)
 values=[rng.choice([-1.,0.,0.125,0.5,1.,1.25,2.]) for _ in range(16)]
 h.write(gfx,bytes(0x600));h.write(texture,bytes(0x80));h.w32(gfx+0x4a0,0xdead);h.w32(gfx+0x5bc,mode)
 h.w32(texture+4,1);h.w32(texture+0x14,blend)
 h.write(texture+0x18,struct.pack('<8f',*values[:8]));h.write(gfx+0x5c0,struct.pack('<8f',*values[8:]));h.write(color,struct.pack('<4f',*[(rgba>>s&255)/255 for s in [24,16,8,0]]))
 gl=[];h.call(bind,gfx,texture,color)
 check_calls({find('MtxTexture4BindEv'),'glColor4f','glTexEnvfv','glTexEnvi'})
 rows.append('C '+' '.join(map(str,[case,mode,blend,rgba,*values])))
 for tag,data in gl:rows.append(tag+' '+' '.join(map(str,data)))
# Original result layout. Font rasterization and localized text lookup are
# recorded service seams; original control flow and geometry execute natively.
draw=[];user=[0];ink=[0xffffffff]
h.retval[find('GetSystemMessageEi')]=lambda a:string('M'+str(a[1]))
h.retval[find('SetUserMemberER13MEMBER_STATUS')]=lambda a:user.__setitem__(0,(a[1]-member(0))//0x4c4) or 0
h.retval[find('GetUserMemberStringEi')]=lambda a:string(('E' if a[1]==16 else 'A')+str(user[0]))
h.retval[find('GameClass8_sprintfEPKcz')]=lambda a:string(str(h.s32(a[2])))
def set_color(a):ink[0]=a[1]&0xffffffff;return 0
def set_color_gfx(a):ink[0]=a[2]&0xffffffff;return 0
def window(a):draw.append('w '+' '.join(map(str,[a[2],a[3],a[4],h.uc.reg_read(UC_ARM64_REG_X5)])));return 0
def text(a):draw.append('t '+' '.join(map(str,[cstr(a[1]),a[2],a[3],a[4],ink[0]])));return 0
h.retval['_ZN9GameClass8SetColorEi']=set_color;h.retval['_ZN9GameClass8SetColorEP13MtxGraphics3Di']=set_color_gfx
h.retval['_ZN9GameClass10DrawWindowEP13MtxGraphics3Diiiii']=window;h.retval['_ZN9GameClass10DrawStringEPKciii']=text
for case in range(84):
 h.write(battle,bytes(0x8bc8));phase=[0,1,2,3,4,5,100,101,102,103,104,200,201,300][case%14];flags=4 if case%2 else 0;ap=4 if case%3 else 0;mask=rng.randrange(32);state=3 if case%11==0 else 2
 for off,n in [(0x6dfc,3),(0x6e00,phase),(0x6e04,case%5),(0x7de8,flags),(0x7e08,8),(0x7e04,12),(0x7e0c,ap),(0x6de8,state)]:h.w32(battle+off,n)
 for i in range(5):h.w8(battle+0x1a8+i*0x840,mask>>i&1);h.w64(battle+0x1b0+i*0x840,member(i));h.write(member(i),('P'+str(i)).encode()+b'\0')
 draw=[];ink[0]=0xffffffff;h.call(find('BattleScaduleWinDraw'),battle,gfx)
 check_calls({'_ZN9GameClass8SetColorEi','_ZN9GameClass8SetColorEP13MtxGraphics3Di','_ZN9GameClass10DrawWindowEP13MtxGraphics3Diiiii','_ZN9GameClass10DrawStringEPKciii',find('GetSystemMessageEi'),find('SetUserMemberER13MEMBER_STATUS'),find('GetUserMemberStringEi'),find('GameClass8_sprintfEPKcz')})
 rows.append('D '+' '.join(map(str,[case,phase,flags,ap,mask,state,case%5,len(draw)])));rows.extend(draw)
fixture=ROOT/'tests/fixtures/battle_finish_arm.txt';fixture.write_bytes(('\n'.join(rows)+'\n').encode())
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),exp_cases=512,win_cases=320,color_cases=256,result_layout_cases=84,null_hits=0,prescribed_services=['SetJobStatus refresh trace only in isolated progression tests; actual refresh separately verified','Fixed LEVEL message and bounded strcpy in synthetic level-up cases','Texture upload and GL calls recorded in BindTexture','Localized result text and drawing recorded; no font or pixel parity claimed'],scope='Original native EXP/LevelUp, reward continuation with native AP eligibility and AP0/no drops, texture environment float words and result-window/text geometry. No RNG or combat outcomes prescribed. Positive AP and drop-item results remain boundaries.')
(ROOT/'reports/battle-finish-arm.json').write_bytes((json.dumps(report,indent=2)+'\n').encode());print('Native fixture',fixture,'cases',512+320+256+84)
