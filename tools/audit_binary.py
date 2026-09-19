"""Read-only proof of the specific Android binary behind FFSeraph's recovered IDs.

Uses Python standard library and the already-installed Android NDK LLVM tools.
Writes only FFSeraph/reports; never patches the binary or decompilation.
"""
import hashlib
import importlib
import json
from pathlib import Path
import struct
import subprocess
import sys

sys.dont_write_bytecode = True
project = Path(__file__).resolve().parents[1]
workspace = project.parent
library = workspace / "Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so"
llvm = Path(sys.argv[1]) if len(sys.argv)>1 else Path("C:/ndk/toolchains/llvm/prebuilt/windows-x86_64/bin")
blob = library.read_bytes()
digest = hashlib.sha256(blob).hexdigest()
if digest != "4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e":
    raise SystemExit("Unexpected Android binary hash: re-verify addresses before accepting this audit")
if blob[:6] != b"\x7fELF\x02\x01" or struct.unpack_from("<H", blob,18)[0] != 183:
    raise SystemExit("Expected little-endian ARM64 ELF")
phoff = struct.unpack_from("<Q",blob,32)[0]
phentsize,phnum = struct.unpack_from("<HH",blob,54)
segments=[]
for i in range(phnum):
    p=phoff+i*phentsize
    if struct.unpack_from("<I",blob,p)[0]==1:
        offset,va=struct.unpack_from("<QQ",blob,p+8)
        size=struct.unpack_from("<Q",blob,p+32)[0]
        segments.append((offset,va,size))
def read_va(va,count):
    for offset,start,size in segments:
        if start<=va and va+count<=start+size:
            return blob[offset+va-start:offset+va-start+count]
    raise ValueError(f"Address {va:x} is outside file-backed LOAD segments")

symbols=subprocess.run([str(llvm/"llvm-nm.exe"),"-D","-C",str(library)],capture_output=True,text=True,check=True).stdout
anchors={
    "GetBuffToWord(char*, int)":0x382114,
    "BattleClass::BSC_GetParamValue(BTLACT&, int)":0x3ab5d4,
    "BattleClass::BattleScriptExec()":0x38c4d8,
    "BattleClass::SetBtlEnemyParam(BTLACT&, int, int, int, int)":0x39b198,
}
for name,va in anchors.items():
    matches=[line for line in symbols.splitlines() if line.endswith(" T "+name)]
    assert len(matches)==1 and int(matches[0].split()[0],16)==va, name

# Global word reader: add, ldrsb, ldrb, bfi(#8,#24), ret.
assert read_va(0x382114,20).hex()=="08c0218b0901c03900054039205d1833c0035fd6"
# Parameter dispatch: ADR table base; LDRB index; scale by four; indirect BR.
assert read_va(0x3ab628,28).hex()=="6afbffb0e903142a4a311b918b0000104c6969386b090c8b60011fd6"
table=read_va(0x3186cc,113)
assert 0x3ab644+4*table[9]==0x3ab6b8
# Key 9 loads maxHP/currentHP, then mul w8 by 100 and SDIV by maxHP.
assert read_va(0x3ab6b8,8).hex()=="6aa2452902000014"
assert read_va(0x3ab6c4,12).hex()=="890c8052087d091b000dca1a"

disassembly=[]
for begin,end in [(0x382114,0x382128),(0x3ab5d4,0x3ab6d4)]:
    disassembly.append(subprocess.run([str(llvm/"llvm-objdump.exe"),"-d","--demangle",
        f"--start-address={begin}",f"--stop-address={end}",str(library)],
        capture_output=True,text=True,check=True).stdout)

# Independently reuse the existing Toolkit parser without generating caches there.
sys.path.insert(0,str(workspace/"Python"))
parser=importlib.import_module("ffd.monsters.parser")
boot=(workspace/"Android/proper_obb/boot_data.dat").read_bytes()
records=parser.parse_monsters_android(boot)
monster48=parser.decode_monster_body(records[48]["body"])
assert len(records)==645 and monster48["level"]==2 and monster48["max_hp"]==43
source_paths=["Decomp/Functions/libjniproxy_c.c","Decomp/FFV_FFD_compare/libjniproxy.so_new.c",
    "Android/proper_obb/boot_data.dat","Android/proper_obb/bsc.dat","Android/proper_obb/form.bin"]
report={
    "binary":str(library),"sha256":digest,
    "decompiler_address_bias":"+0x100000 relative to ELF VA (verified named function anchors)",
    "anchors":{name:hex(va) for name,va in anchors.items()},
    "signed_word_reader":"ldrsb then bfi preserves high-byte sign through bits 8..31",
    "parameter_jump_table":[{"key":i,"elf_target":hex(0x3ab644+4*v),"decompile_target":hex(0x4ab644+4*v)} for i,v in enumerate(table)],
    "key9":"signed32(currentHP * 100) / maxHP, ARM SDIV; denominator zero yields zero",
    "toolkit_crosscheck":{"monster_count":len(records),"monster48_level":monster48["level"],"monster48_hp":monster48["max_hp"]},
    "inputs":{name:hashlib.sha256((workspace/name).read_bytes()).hexdigest() for name in source_paths},
}
(project/"reports").mkdir(exist_ok=True)
(project/"reports/binary-audit.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
(project/"reports/binary-audit-disassembly.txt").write_text("\n".join(disassembly),encoding="utf-8")
print("PASS binary identity, address mapping, signed word reader, parameter jump table, HP percentage instructions")
print("PASS independent Toolkit cross-check: 645 monsters; enemy 48 level 2 / HP 43")
