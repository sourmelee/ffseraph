"""Verify Map 1211's field effect against the pinned Android ARM image."""

import argparse
import hashlib
from pathlib import Path
from oracle_checkout import oracle_root
import struct
import sys

from export_field_screen_animation_arm import SOURCE_HASHES


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--oracle", type=Path, default=oracle_root())
    parser.add_argument("--assets", type=Path, default=Path("../Android/proper_obb"))
    args = parser.parse_args()
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(args.oracle.resolve() / "tools"))
    import effect_oracle as oracle
    from ffd.field.map_load import parse_map_events
    from ffd.maps.mobile import parse_mpkh_index

    assets = args.assets
    effect_data = (assets / "btlefc_sp.dat").read_bytes()
    animations = (assets / "btlanm_sp.dat").read_bytes()
    binary = Path(oracle.DEFAULT_SO)
    assert tuple(hashlib.sha256(data).hexdigest() for data in
                 (binary.read_bytes(), effect_data, animations)) == SOURCE_HASHES
    for index, entries in enumerate(parse_mpkh_index((assets / "mpkh9.dat").read_bytes())):
        match = next(((offset, size) for map_id, offset, size in entries if map_id == 1211), None)
        if match:
            offset, size = match
            data = (assets / f"mpk9_{index}.dat").read_bytes()[offset:offset + size]
            events = parse_map_events(data, int.from_bytes(data[:4], "big"))
            packet = next(event.scripts[55] for event in events if event.id == 2)
            break
    else:
        raise ValueError("Bank 9 does not contain Map 1211")
    assert len(packet) == 17 and packet[:3] == bytes((0x25, 6, 40))

    arm = oracle.EffectOracle(binary)
    program = [packet, bytes((0x32, 0, 164)), bytes((0x26, 1)), bytes((0x57,))]
    scene = oracle.Scene(arm, program, effect_data, animations, pools=(32, 256, 1024), lang=1)
    reference = arm.alloc(0x60)
    arm.w32(reference + 0x58, 40)
    keys = []

    def texture_reference(args):
        keys.append(args[1] & 0xFFFFFFFF)
        return reference

    for name in set(arm.fstarts.values()):
        if "TextureManager" in name and "GetReferenceWork" in name:
            arm.retval[name] = texture_reference
    graphics, matrix = arm.alloc(0x800), arm.alloc(0x40)
    arm.write(matrix, struct.pack("<16f", *(float(i % 5 == 0) for i in range(16))))
    checked_draws = set()
    for frame in range(165):
        scene.frame()
        state = scene.snapshot()
        assert not arm.null_faults()
        assert state["triggers"] == ([[16, 0]] if frame == 0 else [])
        if frame == 164:
            assert not state["ctrls"] and not state["obj_used"] and not state["anm_used"]
            assert len(state["efc_free"]) == 256
            break
        assert len(state["ctrls"]) == 1 and len(state["efc_free"]) == 250
        assert len(state["obj_used"]) == 2 and len(state["anm_used"]) == 38
        assert state["ctrls"][0][6:8] == [160, 12]
        if frame in (0, 40, 79, 159):
            arm.ops, arm.G = [], graphics
            arm.call("_ZN10MtxEfcCtrl4DrawER13MtxGraphics3DP8matrix44", arm.r64(scene.A + 0x17438), graphics, matrix)
            checked_draws.update(op[0] for op in arm.ops)
            arm.ops = None
    assert {"anm", "rect_fill"} <= checked_draws
    assert keys == [0x0500005C, 0x0500005C] and len(scene.tex) == 36
    print("Map 1211 ARM: 164 active frames, 5 children, 38 animations, two monster bindings, clean removal")


if __name__ == "__main__":
    main()
