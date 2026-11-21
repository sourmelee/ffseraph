"""Verify/freeze original MoveScript SetMapFlags camera-owner projections.

Default: compare with frozen evidence, without writing. --write only creates
new files; it refuses to replace an existing fixture or manifest.
"""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
BINARY = ROOT.parent / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
HARNESS = ROOT / 'build/disabled-layer-arm-source/arm_harness.py'
digest = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
text_digest = lambda s: hashlib.sha256(s.replace('\r\n', '\n').encode()).hexdigest()
assert digest(BINARY) == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
assert digest(HARNESS) == '8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0] = [str(HARNESS.parent), str(ROOT / 'build/arm-oracle-deps')]
from arm_harness import ArmHarness

args = argparse.ArgumentParser()
args.add_argument('--write', action='store_true')
args = args.parse_args()
h = ArmHarness(str(BINARY), native=('FieldClass10MoveScriptEPcPi', 'GetBuffToWord', 'IsMapFlags'), null_guard=True)
fn = next(n for n in h.fstarts.values() if 'FieldClass10MoveScriptEPcPi' in n)
game, field, script, parameter = [h.alloc(n) for n in (0x50000, 0x10000, 64, 4)]
h.set_applet(game)
rows = ['SERAPH_MAP_CAMERA_ARM_V1']
allowed = set(range(0xdc28, 0xdc30)) | {0xdc30, 0xdc31, 0xdc33, 0xdc34}
for selectors, values, flags, mirrors in itertools.product(
        (0, 0x20, 0x21, 0x30, 0x60, 0x120, 0x171, 0x8020),
        (0, 0x100, 0x800, 0xffff), (0, 0x100, 0x2100, 0xffffffff), (0, 15)):
    h.write(field, bytes(0x10000)); h.w32(parameter, 0)
    h.w32(field + 0xdc28, flags); h.w32(field + 0xdc2c, 2 if mirrors else 0)
    for bit, off in enumerate((0xdc30, 0xdc31, 0xdc33, 0xdc34)):
        h.w8(field + off, (mirrors >> bit) & 1)
    h.write(script, bytes([0x64]) + selectors.to_bytes(2, 'big') + values.to_bytes(2, 'big'))
    before = h.read(field, 0x10000); used = h.rand_sequence([])
    h.call(fn, field, script, parameter)  # The event caller consumes the out parameter, not X0.
    assert not h.calls and not h.null_hits and not used and h.r32(parameter) == 0
    after = h.read(field, 0x10000)
    assert all(i in allowed for i, (a, b) in enumerate(zip(before, after)) if a != b)
    out = [h.r32(field + off) for off in (0xdc28, 0xdc2c)]
    out += [h.r8(field + off) for off in (0xdc30, 0xdc31, 0xdc33, 0xdc34)]
    rows.append(' '.join(map(str, [selectors, values, flags, mirrors, *out])))
text = '\n'.join(rows) + '\n'
authority = ROOT.parent / 'Python/tests/fixtures/field_map_camera_arm.txt'
assert authority.read_text() == text, 'FFOracle authority and native regeneration differ'
fixture = ROOT / 'tests/fixtures/map_camera_arm_254.txt'
report = ROOT / 'reports/map-camera-arm-254.json'
manifest = dict(profiles=len(rows) - 1, original_binary_sha256=digest(BINARY), harness_sha256=digest(HARNESS),
                exporter_lf_sha256=text_digest(Path(__file__).read_text()), fixture_lf_sha256=text_digest(text),
                authority_fixture='Python/tests/fixtures/field_map_camera_arm.txt', authority_lf_sha256=text_digest(authority.read_text()),
                scope='Original MoveScript opcode 0x64; raw flags, overhead, camera clamp, save, minimap and camera-option mirrors. No layer selectors, no callee stubs or RNG; other FieldClass bytes unchanged.')
if args.write:
    if fixture.exists() or report.exists():
        raise SystemExit('Refusing to overwrite frozen evidence; verify existing files instead.')
    fixture.write_bytes(text.encode())
    report.write_text(json.dumps(manifest, indent=2) + '\n')
else:
    assert fixture.read_text() == text
    assert json.loads(report.read_text()) == manifest
print(len(rows) - 1, 'original ARM map-option profiles matched; zero RNG and no unrelated field writes')
