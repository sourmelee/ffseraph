"""Original fixed static-attack palette call and its first eight Exec frames."""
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
from arm_harness import ArmHarness, STACK, STACK_SZ

binary = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary) == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h = ArmHarness(str(binary), native=('_ZN16PaletteCtrlClass', 'FromRGBA', 'MATH_'), null_guard=True)
find = lambda token: next(n for n in h.fstarts.values() if token in n)
game, texture = h.alloc(0x50000), h.alloc(0x40)
h.set_applet(game)
palette = game + 0x180
get_texture = '_Z10GetTexturei'
rows = []
for case in range(32):
    texture_id, valid = 19 + case % 16, case // 16
    h.write(palette, bytes(0x11000)); h.write(texture, bytes(0x40))
    h.retval[get_texture] = lambda args: texture if args[0] == texture_id else 0
    h.w32(texture + 4, 1)
    h.call(find('SetOriginalPaletteEi'), palette, texture_id)
    h.w32(texture + 4, valid)
    # h.call supplies x0..x7; the original ABI's last two operands are on stack.
    sp = STACK + STACK_SZ - 0x1000
    h.w64(sp, 0); h.w64(sp + 8, 0)
    h.call(find('SetPaletteEventAllE'), palette, texture_id, 2, 0xffffffff, 255, 0xffffffff, 255, 1)
    assert not h.calls and not h.null_hits
    selected = palette + texture_id * 0x88
    before = h.read(palette, 0x11000)
    for frame in range(8):
        h.call(find('PaletteExecEv'), palette)
        assert len(h.calls) == 1 and h.calls[0][0] == get_texture and h.calls[0][1][0] == texture_id
        assert not h.null_hits
        after = h.read(palette, 0x11000)
        start = texture_id * 0x88
        assert after[:start] == before[:start] and after[start + 0x88:] == before[start + 0x88:]
        colors = struct.unpack('<9I', h.read(texture + 0x14, 36))
        rows.append([case, texture_id, valid, frame, h.r32(selected + 8), h.r32(selected + 12),
                     h.r32(selected + 20), h.r32(selected + 4), h.r32(selected + 24), *colors])
fixture = ROOT / 'tests/fixtures/static_attack_flash_arm.txt'
fixture.write_bytes(('SERAPH_STATIC_ATTACK_FLASH_ARM_V1\n' + '\n'.join(' '.join(map(str, row)) for row in rows) + '\n').encode())
report = dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96', helper_sha256=sha(helper), binary_sha256=sha(binary),
              decompile_sha256=sha(ROOT.parent / 'Decomp/Functions/libjniproxy_c.c'), exporter_sha256=sha(Path(__file__)),
              fixture=fixture.relative_to(ROOT).as_posix(), fixture_sha256=sha(fixture), profiles=32, samples=len(rows),
              original_executions=32 * 10, prescribed_services=['GetTexture: exact selected texture owner only'], null_hits=0,
              scope='Fixed SetPaletteEventAll(texture,2,-1,255,-1,255,1,false,0) reached by static attacks. Native FromRGBA and PaletteExec; neutral original palette,16 monster texture IDs,valid/missing image states. Other event profiles are not promoted.')
(ROOT / 'reports/static-attack-flash-arm.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
print('32 original static-attack palette profiles;256 exact frame/color projections; only GetTexture owner prescribed')
