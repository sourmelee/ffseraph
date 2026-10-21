"""Original enemy-disappearance action, palette and particle-manager sequences."""
from pathlib import Path
import hashlib
import json
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
helper = ROOT / 'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper) == '8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0] = [str(ROOT / 'build/arm-oracle-deps'), str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3,UC_ARM64_REG_S4,UC_ARM64_REG_S5,UC_ARM64_REG_S6,UC_ARM64_REG_S7

binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary) == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h = ArmHarness(str(binary), native=('MtxParticle', 'PaletteCtrlClass', 'FromRGBA', 'ToRGBA', 'MATH_', 'ResetAction', 'SoundCtrlClass'), null_guard=True)
find = lambda token: next(n for n in h.fstarts.values() if token in n)
game, battle, obj, texture, image_list, manager, particles = [h.alloc(n) for n in (0x50000, 0x8bc8, 0x300, 0x60, 8, 0x20, 512 * 0x1d0)]
h.set_applet(game)
actor = battle + 0x1a8 + 5 * 0x840
palette = game + 0x180
get_texture, get_manager = '_Z10GetTexturei', '_Z18GetParticleManagerv'
get_manager = find('GetParticleManagerv')
texture_id = 19
h.retval[get_texture] = lambda args: texture if args[0] == texture_id else 0
h.retval[get_manager] = manager
draw = find('MtxGraphics3D11DrawImageExER10MtxTexture')
allowed = {get_texture, get_manager, find('MtxAnmCtrl10SetAnimeIDEi'),draw}
graphics=h.alloc(0x600)
draws=[]
def capture_draw(args):
    assert args[1]==texture and args[2]==0 and args[4]==9
    draws.append([h.uc.reg_read(r) for r in (UC_ARM64_REG_S0,UC_ARM64_REG_S1,UC_ARM64_REG_S2,UC_ARM64_REG_S3,UC_ARM64_REG_S4,UC_ARM64_REG_S5,UC_ARM64_REG_S6,UC_ARM64_REG_S7)]+[args[3],args[4]])
    return 0
h.retval[draw]=capture_draw
executions = 0

def run(name, *args):
    global executions
    result = h.call(find(name), *args)
    executions += 1
    assert not h.null_hits, (name, h.null_hits)
    assert all(n in allowed for n, _ in h.calls), (name, h.calls)
    return result

def f32(value):
    return struct.unpack('<I', struct.pack('<f', value))[0]

def fnv(data):
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return value

def indices(head):
    result = []
    while head:
        assert particles <= head < particles + 512 * 0x1d0 and (head - particles) % 0x1d0 == 0
        index = (head - particles) // 0x1d0
        assert index not in result
        result.append(index)
        head = h.r64(head + 8)
    return result

rows, states = ['SERAPH_DISAPPEARANCE_ARM_V1'], 0
dimensions = [(48, 64), (64, 80), (63, 67), (85, 41), (1, 1), (7, 9), (128, 128), (96, 72)]
profiles = [(w, height, cap, False, True) for w, height in dimensions for cap in (0, 1, max(0, max(3, height // 8) - 1), max(3, height // 8) + 3)]
profiles += [(64, 80, cap, True, True) for cap in (0, 1, 7, 16)]
profiles += [(64, 80, cap, False, False) for cap in (0, 1, 7, 16)]
for case, (width, height, capacity, animated, has_image) in enumerate(profiles):
    valid = case % 5 != 0
    x, y = 96.25 + case * 3.5, 128.75 - case * 4.25
    flags, wait = (0x40000 if case % 3 == 0 else 0) | 0x1002, (0, 7, 30)[case % 3]
    h.write(game, bytes(0x50000)); h.write(battle, bytes(0x8bc8)); h.write(obj, bytes(0x300)); h.write(texture, bytes(0x60)); h.write(manager, bytes(0x20))
    h.w32(actor, 1); h.w32(actor + 4, 5); h.w32(actor + 0x14, 1); h.w32(actor + 0x10, 2)
    h.w32(actor + 0xbc, flags); h.w8(actor + 0x628, animated); h.w64(actor + 0x648, obj)
    h.w8(actor + 0x504, 1); h.w32(actor + 0x508, 24); h.w32(actor + 0x50c, 43)
    h.w32(battle + 0x8130, 42); h.w32(battle + 0x8134, 1); h.w32(battle + 0x7df8, wait); h.w32(battle + 0x7df4, 16)
    for i in range(13): h.w32(battle + 0x8138 + i * 4, 5 if i == 0 else 0xffffffff)
    h.w8(obj + 0x8e, 1); h.w32(obj + 0x28, f32(x)); h.w32(obj + 0x2c, f32(y)); h.w64(obj + 0x98, image_list); h.w32(obj + 0xa0, has_image)
    h.w64(image_list, texture); h.w32(texture + 4, 1); h.w32(texture + 0x38, width); h.w32(texture + 0x3c, height); h.w32(texture + 0x58, texture_id)
    run('SetOriginalPaletteEi', palette, texture_id); h.w32(texture + 4, valid)
    for i in range(capacity):
        address = particles + i * 0x1d0
        h.write(address, bytes(0x1d0)); run('MtxParticle10InitializeEv', address)
        h.w64(address + 8, address - 0x1d0 if i else 0)
    h.w64(manager + 0x10, particles + (capacity - 1) * 0x1d0 if capacity else 0)
    rows.append('A ' + ' '.join(map(str, (case, width, height, capacity, int(animated), int(has_image), int(valid), f32(x), f32(y), flags, wait))))
    run('EneActionDeadER6BTLACT', battle, actor)
    allocated = indices(h.r64(manager))

    def snapshot(frame):
        global states
        used, free = indices(h.r64(manager)), indices(h.r64(manager + 0x10))
        rows.append('M ' + ' '.join(map(str, [case, frame, len(used), *used, len(free), *free])))
        for index in allocated:
            raw = bytearray(h.read(particles + index * 0x1d0, 0x1d0)); raw[8:24] = bytes(16)
            ptr = int.from_bytes(raw[0x1a8:0x1b0], 'little'); assert ptr in (0, texture)
            raw[0x1a8:0x1b0] = (texture_id + 1 if ptr else 0).to_bytes(8, 'little')
            rows.append(f'P {case} {frame} {index} {fnv(raw)}')
            if frame==-1:rows.append(f'G {case} {index} {raw.hex()}')
            draws.clear();run('MtxParticle4DrawER13MtxGraphics3D',particles+index*0x1d0,graphics)
            assert len(draws)<=1
            rows.append('D '+' '.join(map(str,[case,frame,index,int(bool(draws)),*(draws[0] if draws else [])])))
        c = palette + texture_id * 0x88
        colors = struct.unpack('<9I', h.read(texture + 0x14, 36))
        rows.append('C ' + ' '.join(map(str, [case, frame, h.r32(c + 8), h.r32(c + 12), h.r32(c + 20), h.r32(c + 4), h.r32(c + 24), *colors])))
        states += 1

    def action_state(phase):
        raw = bytearray(h.read(battle, 0x8bc8)); off = 0x1a8 + 5 * 0x840 + 0x648; raw[off:off+8] = bytes(8)
        sound = game + 0xb0
        rows.append('S ' + ' '.join(map(str, [case, phase, fnv(raw), h.r8(obj + 0x8e), h.r8(sound + 2), h.r32(sound + 0xc), h.r32(sound + 0x18), h.r8(sound + 0x1e)])))
    action_state(0); snapshot(-1)
    for frame in range(22):
        run('MtxParticleManager4ExecEv', manager); run('PaletteExecEv', palette); snapshot(frame)
    run('EneActionDeadER6BTLACT', battle, actor); action_state(100)
fixture = ROOT / 'tests/fixtures/disappearance_arm.txt'
fixture.write_bytes(('\n'.join(rows) + '\n').encode())
report = dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96', helper_sha256=sha(helper), binary_sha256=sha(binary), decompile_sha256=sha(ROOT.parent / 'Decomp/Functions/libjniproxy_c.c'), exporter_sha256=sha(Path(__file__)), fixture=fixture.relative_to(ROOT).as_posix(), fixture_sha256=sha(fixture), profiles=len(profiles), frame_states=states, original_top_level_executions=executions, null_hits=0, prescribed_services=['GetTexture: exact selected image owner', 'GetParticleManager: exact manager owner', 'MtxAnmCtrl::SetAnimeID: animated model owner only','DrawImageEx: captured exact 8 float arguments,color and native facing'], scope='Original EneActionDead steps0/100, native palette/color/particle setters, complete 22-frame ParticleManager and PaletteExec sequences, original allocator retirement, particle draw calls and SoundCtrl reservation/stop. Portable links normalized; no RNG prescribed or consumed.')
(ROOT / 'reports/disappearance-arm.json').write_bytes((json.dumps(report, indent=2) + '\n').encode())
print(len(profiles), 'original action profiles;', states, 'complete particle/palette frame states;', executions, 'original top-level calls;0 NULL hits')
