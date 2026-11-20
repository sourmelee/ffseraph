"""Freeze synthetic weapon and physical-attack images from the original ARM code."""
from pathlib import Path
import hashlib
import itertools
import json
import sys

ROOT = Path(__file__).resolve().parents[1]
BINARY = ROOT.parent / "Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so"
HARNESS = ROOT / "build/disabled-layer-arm-source/arm_harness.py"
digest = lambda path: hashlib.sha256(path.read_bytes()).hexdigest()
assert digest(BINARY) == "4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e"
assert digest(HARNESS) == "8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104"
sys.path[:0] = [str(HARNESS.parent), str(ROOT / "build/arm-oracle-deps")]
from arm_harness import ArmHarness

h = ArmHarness(str(BINARY), native=("SetUseWeaponParam", "SetNormalPhysicAttack", "IsPhysicAttackHit",
    "CalcPhysicAttackDmg", "GetCharacterParam", "CalcRevisionDmg", "CalcElementPoint", "CalcRacePoint",
    "IsAtkRangeBack", "MATH_"), null_guard=True)
find = lambda token: next(name for name in h.fstarts.values() if token in name)
game, battle, member, item = [h.alloc(n) for n in (0x50000, 0x8bc8, 0x4c4, 0x80)]
h.set_applet(game)
actor, target = battle + 0x1a8, battle + 0x1a8 + 5 * 0x840
h.retval[find("GetItemDataEi")] = lambda args: item

def fingerprint():
    data = bytearray(h.read(battle, 0x8bc8))
    data[0x1b0:0x1b8] = (1).to_bytes(8, "little")
    value = 14695981039346656037
    for byte in data:
        value = ((value ^ byte) * 1099511628211) & 0xffffffffffffffff
    return value

rows = ["SERAPH_WEAPON_FLAGS_ARM_V1"]
for price, flags, status, action, undead, hp in itertools.product(
        (0, 0x1800), (0, 0x800, 0x1000, 0x1800), (0, 0x20), (0, 0x8000, 0x30000, 0x38000), (0, 1), (400,)):
    for base, size in ((battle, 0x8bc8), (member, 0x4c4), (item, 0x80)):
        h.write(base, bytes(size))
    h.w8(actor, 1)
    h.w64(actor + 8, member)
    for off, value in ((0x160, 1), (0x164, 28), (0x16c, 2), (0xc0, action), (0xb4, status),
                       (0xb8, 0x2000), (0x158, 609), (0x30, hp), (0x2c, 1000)):
        h.w32(actor + off, value)
    h.w8(actor + 0x154, 1)
    h.w8(target, 1)
    for off, value in ((4, 5), (0x14, 1), (0x30, 504), (0x2c, 1000), (0x84, 0x80 if undead else 0)):
        h.w32(target + off, value)
    h.w32(item + 0x14, price)
    h.w16(item + 0x26, flags)
    used = h.rand_sequence([])
    h.call(find("SetUseWeaponParamER"), battle, actor, 0xffffffff)
    weapon_image = fingerprint()
    assert all("GetItemDataEi" in name for name, _ in h.calls)
    h.call(find("SetNormalPhysicAttackER"), battle, actor, target, 0)
    assert not h.null_hits and not h.calls and not used
    rows.append(" ".join(map(str, (price, flags, status, action, undead, hp, weapon_image, fingerprint()))))

fixture = ROOT / "tests/fixtures/weapon_flags_arm_251.txt"
fixture.write_bytes(("\n".join(rows) + "\n").encode())
manifest = dict(profiles=len(rows)-1, original_binary_sha256=digest(BINARY), harness_sha256=digest(HARNESS),
    exporter_sha256=digest(Path(__file__)), fixture_sha256=digest(fixture),
    scope="Synthetic actor/member/item images. SetUseWeaponParam then SetNormalPhysicAttack, whole BattleClass image, zero RNG. Independent price/flag bits, stale action flags, Toad, undead and capped drain.")
(ROOT / "reports/weapon-flags-arm-251.json").write_text(json.dumps(manifest, indent=2)+"\n", encoding="utf-8")
print(f"Exported {len(rows)-1} original weapon and attack image pairs")
