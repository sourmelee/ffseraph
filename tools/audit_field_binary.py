"""Reproduce the ARM64 field constants and palette argument corrections (stdlib only)."""
import hashlib
import json
from pathlib import Path
import struct
import subprocess

project = Path(__file__).resolve().parents[1]
library = project.parent / "Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so"
llvm = Path("C:/ndk/toolchains/llvm/prebuilt/windows-x86_64/bin")
blob = library.read_bytes()
digest = hashlib.sha256(blob).hexdigest()
assert digest == "4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e"
assert blob[:6] == b"\x7fELF\x02\x01" and struct.unpack_from("<H", blob, 18)[0] == 183
phoff = struct.unpack_from("<Q", blob, 32)[0]
entsize, count = struct.unpack_from("<HH", blob, 54)
segments = []
for i in range(count):
    at = phoff + i * entsize
    if struct.unpack_from("<I", blob, at)[0] == 1:
        off, va = struct.unpack_from("<QQ", blob, at + 8)
        size = struct.unpack_from("<Q", blob, at + 32)[0]
        segments.append((off, va, size))

def read(va, size):
    for off, base, length in segments:
        if base <= va and va + size <= base + length:
            return blob[off + va - base:off + va - base + size]
    raise ValueError(f"Unmapped ELF VA {va:x}")

symbols = subprocess.run([str(llvm / "llvm-nm.exe"), "-D", "-C", str(library)],
                         capture_output=True, text=True, check=True).stdout
tables = {}
for name, va, expected in [
    ("s_FlagSizes", 0x3189b8, [4, 16, 3, 16, 1, 1]),
    ("s_VariableSizes", 0x3189d0, [128, 80, 32, 24, 8, 8]),
    ("s_Operators", 0x3189e8, list(range(9))),
    ("s_AppearIndexMaxs", 0x318ad8, [4, 4, 8, 2, 2, 5]),
]:
    matches = [line for line in symbols.splitlines() if line.endswith(" R FieldClass::" + name)]
    assert len(matches) == 1 and int(matches[0].split()[0], 16) == va
    actual = list(struct.unpack("<" + "i" * len(expected), read(va, 4 * len(expected))))
    assert actual == expected
    tables[name] = {"elf_va": hex(va), "values": actual}

# Original MoveScript loads palette mask from byte9, without Boolean normalization.
assert read(0x3d37b0, 4).hex() == "86264039"  # ldrb w6,[x20,#9]
assert read(0x3d3794, 4).hex() == "882e4039"  # ldrb w8,[x20,#11]
assert read(0x3d37b4, 4).hex() == "e7079f1a"  # cset w7,ne (byte11's Boolean)
assert read(0x3c0a60, 4).hex() == "e203062a"  # mov w2,w6 -> SetPaletteChangeTarget
assert read(0x3c0adc, 4).hex() == "26008052"  # mov w6,#1 -> PaletteCtrl SetPaletteChange
assert read(0x413d04, 4).hex() == "08050011"  # PaletteSync increments elapsed before compare
assert read(0x413d10, 4).hex() == "ebfdff54"  # signed b.lt, not an unsigned comparison
assert read(0x413d30, 4).hex() == "e9fcff34"  # zero loops skips decrement/store (endless)
assert read(0x413d78, 4).hex() == "0801090a"  # IsPaletteChange flags & 5
report = {
    "binary_sha256": digest,
    "address_rule": "ELF VA; Ghidra export labels are ELF VA + 0x100000",
    "tables": tables,
    "appearance_jump_bytes": read(0x319346, 6).hex(),
    "palette_modes": list(struct.unpack("<7i", read(0x318af0, 28))),
    "palette_argument_proof": {
        "0x3d37b0": "MoveScript loads raw byte9 into w6 (mask)",
        "0x3d3794..0x3d37b4": "byte11 becomes Boolean w7; decompile dropped this argument",
        "0x3c0a60": "Field SetPaletteChange forwards mask w6 to target selector w2",
        "0x3c0adc": "Field wrapper passes constant true to PaletteCtrl; incoming w7 unused",
    },
    "palette_sync_proof": {
        "0x413d04": "increment elapsed before duration comparison",
        "0x413d10": "signed elapsed < duration branch",
        "0x413d30": "zero loop count remains zero after direction toggle",
        "0x413d78": "IsPaletteChange masks active and pause flags with 5",
    },
}
(project / "reports/field-binary-audit.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
print("Verified field tables, ELF mapping, palette arguments and sync branches; report: reports/field-binary-audit.json")
