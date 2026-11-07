"""Export the original boss-death state machine and its native particles."""
import hashlib
from pathlib import Path
import struct
import sys

root = Path(__file__).resolve().parents[1]
helper = root / 'build/disabled-layer-arm-source/arm_harness.py'
library = root.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert hashlib.sha256(helper.read_bytes()).hexdigest() == '8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
assert hashlib.sha256(library.read_bytes()).hexdigest() == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
sys.path[:0] = [str(root/'build/arm-oracle-deps'), str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_X5, UC_ARM64_REG_X6, UC_ARM64_REG_X7

h = ArmHarness(str(library), native=('MtxParticle', 'PaletteCtrlClass', 'FromRGBA', 'GameClass8GetColor',
                                    'MATH_', 'ResetAction', 'SoundCtrlClass'), null_guard=True)
find = lambda token: next(name for name in h.fstarts.values() if token in name)
game, battle, obj, texture, images, manager, pool, effect = [
    h.alloc(n) for n in (0x50000, 0x8bc8, 0x300, 0x60, 8, 0x20, 128*0x1d0, 0x200)]
h.set_applet(game)
actor = battle+0x1a8+5*0x840
get_manager = find('GetParticleManagerv')
random_call = find('GameClass4RandEi')
effect_call = find('BattleClass10EffectPlayEiiP10MtxObjCtrl')
animation_call = find('MtxAnmCtrl10SetAnimeIDEi')
allowed = {get_manager, random_call, effect_call, animation_call, '_Z10GetTexturei'}
h.retval[get_manager] = manager
h.retval['_Z10GetTexturei'] = lambda args: texture if args[0] == 19 else 0

def run(name, *args):
    h.call(find(name), *args)
    assert not h.null_hits and all(n in allowed for n, _ in h.calls), (name,h.null_hits,h.calls)

def f32(x):
    return struct.unpack('<I', struct.pack('<f', x))[0]

def fnv(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte)*1099511628211) & 0xffffffffffffffff
    return value

def used():
    ptr = h.r64(manager)
    while ptr:
        yield (ptr-pool)//0x1d0
        ptr = h.r64(ptr+8)

rows = ['SERAPH_BOSS_DEATH_ARM_V1']
for case, (width,height,capacity,animated,image,has_effect) in enumerate([
    (63,67,31,0,1,1), (97,80,128,0,1,0), (17,7,1,0,1,1),
    (48,12,0,0,1,0), (32,48,8,1,1,1), (32,48,8,0,0,1),
]):
    for addr, size in ((game,0x50000),(battle,0x8bc8),(obj,0x300),(texture,0x60),(manager,0x20),(effect,0x200)):
        h.write(addr,bytes(size))
    x,y = 133.25-case*19,132.75+case*5
    seed,draws,anime = 0xf31da024+case,0,-1
    random_state = seed

    def rand(args):
        global random_state,draws
        assert args[0] == game and args[1] in (8,200,300), args
        random_state = (1664525*random_state+1013904223)&0xffffffff
        draws += 1
        return (random_state&0x7fffffff)%args[1]

    def play(args):
        tail = tuple(h.uc.reg_read(reg)&0xffffffff for reg in (UC_ARM64_REG_X5, UC_ARM64_REG_X6, UC_ARM64_REG_X7))
        assert tuple(args) == (battle,6,48,obj,obj) and tail == (0xffffffff,7,13), (args,tail)
        return effect if has_effect else 0

    def animation(args):
        global anime
        assert tuple(args[:2]) == (obj+0x70,9), args
        anime = args[1]
        return 0

    h.retval.update({random_call:rand,effect_call:play,animation_call:animation})
    for off,value in ((0,1),(4,5),(0x14,1),(0x17c,13),(0x508,25),(0x50c,43)):
        h.w32(actor+off,value)
    h.w8(actor+0x504,1); h.w8(actor+0x628,animated); h.w64(actor+0x648,obj)
    h.w32(battle+0x8130,43); h.w32(battle+0x8134,1)
    for i in range(13):
        h.w32(battle+0x8138+4*i,5 if i==0 else 0xffffffff)
    for off,value in ((0x28,x),(0x2c,y),(0x64,width),(0x68,height),(0xb0,width),(0xb4,height)):
        h.w32(obj+off,f32(value))
    h.w8(obj+0x8e,1);h.w32(obj+0xa0,image);h.w64(obj+0x98,images);h.w64(images,texture)
    h.w32(texture+4,1); h.w32(texture+0x58,19)
    run('SetOriginalPaletteEi',game+0x180,19)
    for i in range(capacity):
        p=pool+i*0x1d0
        h.write(p,bytes(0x1d0));run('MtxParticle10InitializeEv',p)
        h.w64(p+8,p-0x1d0 if i else 0)
    h.w64(manager+0x10,pool+(capacity-1)*0x1d0 if capacity else 0)
    rows.append('A '+' '.join(map(str,(case,width,height,capacity,animated,image,has_effect,seed,f32(x),f32(y)))))
    for frame in range(240):
        elapsed=min(120,117+frame)
        h.w32(effect+0x34,f32(elapsed))
        run('EneActionBossDeadER6BTLACT',battle,actor)
        raw=bytearray(h.read(battle,0x8bc8))
        raw[0x48:0x50]=(8 if h.r64(battle+0x48) else 0).to_bytes(8,'little')
        ref=actor-battle+0x648
        raw[ref:ref+8]=bytes(8)
        particles=[]
        for i in used():
            p=bytearray(h.read(pool+i*0x1d0,0x1d0));p[8:24]=bytes(16)
            assert int.from_bytes(p[0x1a8:0x1b0],'little') == texture
            p[0x1a8:0x1b0]=(20).to_bytes(8,'little')
            particles.extend((i,fnv(p)))
        rows.append('T '+' '.join(map(str,(elapsed,fnv(raw),h.r8(obj+0x8e),anime,draws,
                    h.r32(obj+0x2c),h.r32(obj+0xac),h.r32(obj+0xb4),h.r32(obj+0xc4),
                    h.r32(game+0xb0+0x18),len(particles)//2,*particles))))
        run('MtxParticleManager4ExecEv',manager)
        if not h.r32(battle+0x8134):
            break
    else:
        raise AssertionError('Boss death did not terminate')
out = Path(sys.argv[1])
out.write_bytes(('\n'.join(rows)+'\n').encode())
print(len(rows)-7,'native boss-death ticks',hashlib.sha256(out.read_bytes()).hexdigest())
