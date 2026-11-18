"""Original ARM SetActionMagicAttack (BSC ATK_CAST) on the retail payload records of player action scripts."""
from pathlib import Path
import hashlib,json,sys

ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
boot=ROOT.parent/'Android/proper_obb/boot_data.dat'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
try:import unicorn  # a platform build already on the path wins over the bundled Windows one
except ImportError:sys.path[:0]=[str(ROOT/'build/arm-oracle-deps')]
sys.path[:0]=[str(helper.parent)];sys.path.append(str(ROOT/'build/arm-oracle-deps'));sys.path.append(str(ROOT.parent/'Python'))
from arm_harness import ArmHarness
from ffd.abilities.parser import parse_magic_android
from ffd.battle.actor import Magic

# Every ATK_CAST payload of a bank-1 action script a player ability starts (bsc_disasm census).
PAYLOADS=[4,5,6,8,9,11,15,16,17,18,24,25,26,27,28,29,35,44,47,48,49,51,52,53,54,55,56,57,58,59,60,61,62,71,72,85,98,105,135,176,183,184,193,195,203,212,220,229,334,350,390,426]
# --all: every ATK_CAST payload of bank 1 (items and enemy actions too), written under build/ for a survey run
# (seraph_script_payload_tests <file> survey). 109 of these 113 match; 323, 328, 388 and 502 stay guarded.
ALL_BANK1=[4,5,6,8,9,11,15,16,17,18,22,24,25,26,27,28,29,30,35,38,40,41,42,44,47,48,49,51,52,53,54,55,56,57,58,59,60,61,62,71,72,85,98,105,135,161,174,176,183,184,193,195,203,212,220,229,269,270,271,275,276,277,280,281,284,286,287,288,290,292,295,323,328,334,350,363,365,388,389,390,397,409,411,412,413,425,426,429,437,438,444,445,447,451,453,457,458,459,461,462,463,470,471,472,475,480,485,491,501,502,505,507,509]
EVERY='--all' in sys.argv
if EVERY:PAYLOADS=ALL_BANK1
# --bank0: every ATK_CAST payload of the bank-0 monster AI and formation scripts (73 sites, 15 records;
# Drake's scripted Esuna is magic 20). Tracked beside the player matrix; all 15 match.
ALL_BANK0=[16,20,22,34,35,39,44,72,342,386,388,410,426,436,474]
BANK0='--bank0' in sys.argv
assert not(EVERY and BANK0)
if BANK0:PAYLOADS=ALL_BANK0
records=parse_magic_android(boot.read_bytes())
image=lambda i:bytes(Magic.from_body(bytes(records[i].get('body') or records[i]['_body'])).b)

native=('MATH_','GameClass4RandEi','GetCharacterParam','CalcElementPoint','CalcRacePoint','CalcRevisionDmg',
        'CalcMagicDmgER','CalcMagicHpDamage','CalcMagicMpDamage','CalcMagicStatusER','SetMagicDamage',
        'SetActionMagicAttack','IsMagicHit','CalcBattleFieldParam','CalcAddStatus','GetLiveTargetNum','CheckEquipFlag',
        'SetUseWeaponParam','CalcPhysicAttackDmg','IsAtkRangeBack')
h=ArmHarness(str(binary),native=native,null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,mgc,obj,item=[h.alloc(n) for n in (0x50000,0x8bc8,0x58,13*0x300,0x48)]
member=game+0x1a180
h.set_applet(game)
actor=lambda slot:battle+0x1a8+0x840*slot
slot=lambda ptr:(ptr-actor(0))//0x840
h.retval[find('GetMgcDataEi')]=lambda args:mgc
h.retval[find('GetItemDataEi')]=lambda args:item
for name in ('memcpy','memmove'):
    h.retval[name]=lambda args:h.write(args[0],h.read(args[1],args[2])) or args[0]
h.retval['memset']=lambda args:h.write(args[0],bytes([args[1]&255])*args[2]) or args[0]
events=[]
def event(tag,*values):events.append([tag,*values]);return 0
h.retval[find('SetChrWaitAnimER')]=lambda args:event(3,slot(args[1]))
h.retval[find('MtxAnmCtrl10SetAnimeID')]=lambda args:event(4,(args[0]-0x70-obj)//0x300,h.s32(args[1]))

def fnv(raw):
    value=14695981039346656037
    for byte in raw:value=((value^byte)*1099511628211)&0xffffffffffffffff
    return value
def normalized():
    raw=bytearray(h.read(battle,0x8bc8))
    def replace(off,value):raw[off:off+8]=value.to_bytes(8,'little')
    for k in range(13):
        off=0x1a8+0x840*k
        if h.r64(battle+off+8):replace(off+8,1)
        if h.r64(battle+off+0x648):replace(off+0x648,k+1)
        for p in (0x448,0x450,0x458,0x460,0x4f0):
            value=h.r64(battle+off+p)
            if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:replace(off+p,slot(value)+1)
    for off in [*range(0x7ea0,0x7f08,8),*range(0x7f10,0x7f78,8),*range(0x7f80,0x7fe8,8)]:
        value=h.r64(battle+off)
        if actor(0)<=value<actor(13) and (value-actor(0))%0x840==0:replace(off,slot(value)+1)
    return raw

rows=['SERAPH_SCRIPT_PAYLOAD_ARM_V1'];executions=0;seen={}
def write(kind,off,width,value):
    rows.append(f'{kind} {off} {width} {value}')
    getattr(h,'w'+str(width*8))({'B':battle,'M':member,'G':mgc}[kind]+off,value)
def bw(off,value,width=4):write('B',off,width,value)
def aw(k,off,value,width=4):bw(0x1a8+k*0x840+off,value,width)
def mw(off,value,width=4):write('M',off,width,value)
def pointer(off,k):rows.append(f'P {off} {k}');h.w64(battle+off,actor(k))
def begin(payload,variant,k,t):
    events.clear();h.calls.clear();h.null_hits.clear()
    for base,size in ((game,0x50000),(battle,0x8bc8),(mgc,0x58),(obj,13*0x300)):h.write(base,bytes(size))
    h.w32(h.syms['g_ActivePartyCount'],5)
    rows.append(f'C {payload} {variant} {k} {t}')
def person(a,side):
    aw(a,0,1,1);aw(a,4,a);aw(a,0x14,side)
    rows.append(f'MP {a}');h.w64(actor(a)+8,member)
    rows.append(f'O {a}');h.w64(actor(a)+0x648,obj+a*0x300)
    for off,value in ((0x28,30),(0x2c,1000),(0x30,700),(0x34,200),(0x38,150),(0xa8,100),(0x140,32),(0x144,32),(0x148,100),(0x14c,32),(0x150,100),(0x174,-1),
                      (0x4c,20),(0x50,4),(0x54,25),(0x58,18),(0x5c,22),(0x60,12),(0x64,9),(0x68,15)):aw(a,off,value)
def finish(k,raw):
    global executions
    rows.append(('R '+' '.join(map(str,raw))).rstrip());used=h.rand_sequence(raw)
    h.call(find('SetActionMagicAttackER'),battle,actor(k));executions+=1
    assert not h.null_hits,(rows[-40:],h.null_hits,h.calls)
    for n,_ in h.calls:seen[n]=seen.get(n,0)+1
    rows.append('E '+' '.join(map(str,[len(used),fnv(normalized()),len(events),*[v for ev in events for v in [len(ev),*ev]]])))

RNG=([11,1234,9000,43,8127,9999,4321,9],[9998,9999,9997,9990,9996,9995,9994,9993],[5000,77,2600,9100,640,3333,8800,12])
VARIANTS=14
for payload in PAYLOADS:
    data=image(payload);mask=int.from_bytes(data[0x40:0x42],'little');timed=int.from_bytes(data[0x38:0x3c],'little')
    for k,t,other in ((0,5,6),(5,0,1),(0,1,2)):
        for variant in range(VARIANTS):
            begin(payload,variant,k,t)
            person(k,0 if k<5 else 1);person(t,0 if t<5 else 1)
            aw(k,0x46c,8);aw(k,0x468,1);aw(k,0x418,5)
            for off,value in ((0x20c,20),(0x210,200),(0x184,0)):mw(off,value)
            for off in range(0x10,88,2):
                value=int.from_bytes(data[off:off+2],'little')
                if value:write('G',off,2,value)
            bw(0x7f08,1);pointer(0x7f10,t)
            raw=RNG[0]
            if variant==1:raw=RNG[1]
            elif variant==2:raw=RNG[1];aw(k,0xb8,0x2000)
            elif variant==3:aw(t,0x94,0xffffffff)
            elif variant==4:aw(t,0xb4,mask&0x3f3f)
            elif variant==5:aw(t,0xb4,0x80);aw(t,0x30,0)
            elif variant==6:aw(t,0xb4,0x2000)
            elif variant==7:aw(t,0xb8,0x20)
            elif variant==8:
                person(other,0 if other<5 else 1);bw(0x7f08,2);pointer(0x7f18,other);raw=RNG[2]
            elif variant==9:aw(t,0xb8,0x10000)
            elif variant==10:aw(t,0xa4,1)
            elif variant==11:aw(t,0x84,0x80);raw=RNG[2]
            elif variant==12:aw(t,0x98,timed);aw(t,0xb4,0x40)
            elif variant==13:aw(k,0xb8,0x6000);aw(t,0x30,1);raw=RNG[2]
            finish(k,raw)
fixture=ROOT/('build/script-payload-all-arm.txt' if EVERY else 'tests/fixtures/script_payload_bank0_arm.txt' if BANK0 else 'tests/fixtures/script_payload_arm.txt');fixture.write_bytes(('\n'.join(rows)+'\n').encode())
manifest=dict(payloads=PAYLOADS,profiles=executions,null_hits=0,observed_stubs=seen,binary_sha256=sha(binary),harness_sha256=sha(helper),
 exporter_sha256=sha(Path(__file__)),fixture_sha256=sha(fixture),
 scope='BattleClass::SetActionMagicAttack on synthetic original-layout actors with the retail magic record of every ATK_CAST payload used by '+('bank-0 monster AI and formation scripts' if BANK0 else 'player action scripts')+': whole battle image, RNG draws and ordered animation requests.',
 seams=['One or two chosen targets; hit, miss, sure hit, immunity, existing status, KO, Float, Reflect, boss, undead and petrified targets.',
        'Effects, messages and the surrounding script are outside this routine.'])
(ROOT/('build/script-payload-all-arm.json' if EVERY else 'reports/script-payload-bank0-arm.json' if BANK0 else 'reports/script-payload-arm.json')).write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8',newline='\n');print(json.dumps({k:v for k,v in manifest.items() if k!='payloads'},indent=2))
