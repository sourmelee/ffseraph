"""Original keyboard dispatcher/selector oracle, with explicit external service seams.

Unlike the camera oracle, this intentionally prescribes collision/event/RNG/motor
results. It verifies selection, gating, calls and field writes, not those services.
"""
from pathlib import Path
import hashlib
import json
import random
import struct
import sys

project=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(project/'build/arm-oracle-deps'),str(project.parent/'Python/tools')]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_X6, UC_ARM64_REG_SP

library=project.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest()
assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(library),native=('GameClass4Rand','GameClass8KeyState','SetMoveCharaControlParam','GetBuffToWordPci'))
field=h.alloc(0x10000);actor=h.alloc(0x100);game=h.alloc(0x60000)
pad=h.alloc(0x100);touch=h.alloc(16);constants=h.alloc(0x200)
h.set_applet(game);h.w64(field+0xfbe0,pad);h.w64(field+0xfbc0,constants);h.w64(game+0x44c90,constants)

SELECT='_ZN10FieldClass24SetMoveCharaControlParamEPii'
PASS='_ZN10FieldClass21GetPassFlagsOfControlEPii'
MAP='_ZN10FieldClass12GetPassFlagsEPiiiii'
EVENT='_ZN10FieldClass20GetResultCommonEventEi'
STEP='_ZN10FieldClass16MoveCharaControlEPi'
COMMAND='_ZN10FieldClass15SetCharaCommandEPiib'
MOVE='_ZN10FieldClass15MoveCharaActionEPi'
HIT='_ZN10FieldClass18MoveCharaActiveHitEPi'
SYNC='_ZN10FieldClass20CheckSyncEventActiveEv'
TOUCH='_Z12GetTouchInfov';IPAD='_Z6IsIPadv';PAD='_ZN16JobsMenuSlidePad7CalcDirEPf';RAND='_Z7GetRandv'
rows=[];counts={'P':0,'C':0,'D':0,'A':0}
def record(kind,*values):
    rows.append([kind,*values]);counts[kind]+=1
def checked_call(symbol,allowed):
    value=h.s32(h.call(symbol,field,actor,1))
    unexpected=set(h.call_names())-set(allowed)
    assert not unexpected,(symbol,unexpected)
    return value

# All well-formed candidate/blocked combinations and every event direction mask.
valid=[flags for flags in range(256) if not ((flags>>4)&~flags&15)]
for flags in valid:
    for event_mask in range(16):
        h.retval[MAP]=flags;h.retval[EVENT]=event_mask
        expected=checked_call(PASS,[MAP,EVENT])
        assert h.call_names()==[MAP,EVENT]
        record('P',flags,event_mask,expected)

# Every candidate selection and facing, including the zero-candidate/no-draw case.
for flags in valid:
    choices=(flags&15).bit_count()
    for facing in range(4):
        for roll in range(max(1,choices)):
            h.w32(actor+24,facing);h.retval[PASS]=flags
            used=h.rand_sequence([roll])
            expected=checked_call(SELECT,[PASS,RAND])
            assert len(used)==int(choices!=0)
            record('C',flags,facing,roll,expected,len(used))

rng=random.Random(20260928)
for case in range(512):
    # First256 cases systematically cover key combinations and each gate.
    key_index=case%16
    keys=sum(bit for i,bit in enumerate([0x20000,0x80000,0x10000,0x40000]) if key_index&(1<<i))
    gate=(case//16)%8
    elapsed,duration=(2,6) if gate==1 else (6,6)
    foreground=int(gate==2);sync=int(gate==3);age=15 if gate==4 else 16
    captured=int(gate==5);flags_now=0x10000 if gate==6 else int(gate==7)
    flags_before=0
    action=rng.choice([1,2]);speed=rng.choice([-2,-1,0,3,6]);backup=rng.choice([2,3,5]);facing=rng.randrange(4)
    candidate=next((1<<i for i,bit in enumerate([0x20000,0x80000,0x10000,0x40000]) if keys&bit),0)
    mode=rng.randrange(3)
    passes=0 if mode==0 else candidate*(17 if mode==2 else 1)
    roll=rng.randrange(0x7fffffff);idle=rng.randrange(500);active=rng.randrange(2);ended=rng.randrange(2)
    post_action=rng.choice([1,2]);post_duration=6;post_elapsed=rng.choice([5,6,7])
    initial=[elapsed,duration,action,speed,backup,facing,foreground,sync,flags_now,flags_before,age,captured,keys,passes,roll,idle,active,ended,post_action,post_elapsed,post_duration]
    h.w32(actor+0x44,elapsed);h.w32(actor+0x68,duration);h.w32(actor+0x78,action)
    h.w32(actor+0x30,speed);h.w32(actor+0xb8,backup);h.w32(actor+24,facing)
    h.w32(field+0xe468,foreground);h.w32(field+0xe46c,0)
    h.w32(field+0xc20,flags_now);h.w32(field+0xc18,flags_before);h.w32(field+0xfbd0,age)
    h.w32(field+0xfc24,idle);h.w8(field+0xfc20,active);h.w8(field+0xfc21,ended)
    h.w32(field+0xf2cc,0);h.w8(touch+6,0);h.w8(touch+7,captured);h.w32(game+0x17544,keys)
    log=[];commands=[];requests=[];draws=[]
    def getpass(args): requests.append(args[2]);log.append('P');return passes
    def getrand(args): draws.append(roll);log.append('R');return roll
    def command(args):
        assert args[1]==actor and args[3]==0
        commands.append(args[2]);log.append('C');return 0
    def hit(args): assert args[1]==actor;log.append('H');return 0
    def move(args):
        assert args[1]==actor
        log.append('M');h.w32(actor+0x78,post_action);h.w32(actor+0x44,post_elapsed);h.w32(actor+0x68,post_duration)
        return 0
    h.retval.update({PASS:getpass,RAND:getrand,COMMAND:command,HIT:hit,MOVE:move,SYNC:sync,TOUCH:touch,IPAD:0,PAD:0})
    checked_call(STEP,[PASS,RAND,COMMAND,HIT,MOVE,SYNC,TOUCH,IPAD,PAD])
    assert len(commands)<=1 and len(requests)<=1 and len(draws)<=1
    finish=h.r32(field+0xf2cc)
    assert finish in (0,1)
    if finish:
        assert h.r32(field+0xf2d0)==0x13 and h.r32(field+0xf2d4)==0
        log.append('E')
    outputs=[commands[0] if commands else -1,requests[0] if requests else 0,len(draws),finish,
             h.r32(actor+0x30,True),h.r32(actor+0xb8,True),h.r32(field+0xfc24),h.r8(field+0xfc20),h.r8(field+0xfc21),''.join(log)]
    record('D',*initial,*outputs)

# Original command decoder and duration routine, with only SetCharaAction replaced
# by a recording seam. Synthetic normal-speed table is replayed by the C++ test.
h.native=tuple(h.native)+('CommandToMoveDir','CommandToFrequency','CommandToAlpha','CommandToSpeed','MATH_')
ACTION=next(s for s in h.syms if s.startswith('_ZN10FieldClass14SetCharaAction'))
SPEED=next(s for s in h.syms if s.startswith('_ZN10FieldClass19CalcCharaAnimeSpeed'))
durations=[12,10,8,6,4,3,2,1]
h.w8(constants+0x32,0);h.w8(constants+0x33,8);h.w8(constants+0x34,8)
h.write(constants+0x37,bytes(durations))
for command_id in [0,1,2,3,0x10,0x11,0x12,0x13,0x90]:
    for facing in range(4):
        for speed in [-2,-1,0,3,6]:
            for backup in [2,3,5]:
                h.write(actor,bytes(0x100));h.w32(actor+0x60,facing)
                h.w32(actor+0x30,speed);h.w32(actor+0xb8,backup)
                captured=[]
                def capture_action(args):
                    assert args[1]==actor
                    cmd=struct.unpack('<i',h.read(h.uc.reg_read(UC_ARM64_REG_SP)+8,4))[0]
                    assert cmd==command_id
                    captured.extend([h.s32(args[2]),h.s32(args[3]),h.s32(h.uc.reg_read(UC_ARM64_REG_X6))])
                    return 0
                h.retval[ACTION]=capture_action
                h.call(COMMAND,field,actor,command_id,0)
                assert h.call_names()==[ACTION],h.call_names()
                action,new_facing,resolved_speed=captured
                duration=h.s32(h.call(SPEED,field,resolved_speed)) if action==2 else 0
                assert not h.calls or action!=2,h.call_names()
                record('A',command_id,facing,speed,backup,action,new_facing,resolved_speed,duration)

payload=('SERAPH_CONTROL_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode()
(project/'tests/fixtures/field_control_arm.txt').write_bytes(payload)
report={'binary_sha256':digest,'seed':20260928,'cases':counts,'total':len(rows),
        'fixture_sha256':hashlib.sha256(payload).hexdigest(),
        'native_helpers':list(h.native),'prescribed_services':[MAP,EVENT,PASS,RAND,COMMAND,HIT,MOVE,SYNC,TOUCH,IPAD,PAD,ACTION],
        'scope':'Control pass-mask composition, exhaustive valid selector, keyboard dispatcher with explicit external service results, flat command decoding/speed duration. Does not verify full motor, event service, RNG algorithm or analog pad.'}
(project/'reports/field-control-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(f'Exported {len(rows)} original ARM control cases: {counts}. External service seams are recorded.')
