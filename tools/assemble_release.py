#!/usr/bin/env python3
"""Verify the complete release inventory and assemble the files for upload."""

import argparse
import hashlib
import io
import shutil
import struct
import tarfile
import zipfile
from pathlib import Path, PurePosixPath


ALIASES = {
    "Windows-arm64.zip": "windows-arm64.zip",
    "Linux-arm64.tar.gz": "linux-arm64.tar.gz",
    "macOS-arm64.zip": "macOS-arm64.zip",
    "macOS-x86_64.zip": "macOS-x86_64.zip",
}
WINDOWS = {"x64": 0x8664, "x86": 0x14C, "arm64": 0xAA64}
LINUX = {"x86_64": 62, "arm64": 183}
FREEBSD = {"x86_64": 62, "arm64": 183, "x86": 3}
MAC = {"arm64": 0x100000C, "x86_64": 0x1000007}
ANDROID = {"arm": {"arm64-v8a", "armeabi-v7a"}, "intel": {"x86", "x86_64"}}
PS3_CONTENT = b"UP0001-FFSE00001_00-FFSERAPH00000000"
PS4_CONTENT = b"IV0000-FFSE00001_00-FFSERAPH00000000"
PRIVATE_SUFFIXES = {".ffs", ".ffsave", ".ffstate", ".obb", ".sp", ".jks", ".keystore", ".p12"}
PRIVATE_DIRECTORIES = {"ffseraph-data", "saves", "obb_data", "reports", "launcher-data"}


def check_paths(names):
    for name in names:
        path = PurePosixPath(name.replace("\\", "/"))
        parts = {part.lower() for part in path.parts}
        if (path.is_absolute() or ":" in name or ".." in parts or
                path.suffix.lower() in PRIVATE_SUFFIXES or parts & PRIVATE_DIRECTORIES):
            raise ValueError(f"Unexpected path in release archive: {name}")


def zip_member(path, member):
    """Read one member of a ZIP path or stream after checking the whole archive."""
    with zipfile.ZipFile(path) as archive:
        check_paths(archive.namelist())
        if (bad_member := archive.testzip()) is not None:
            raise ValueError(f"{getattr(path, 'name', member)}: corrupt archive member {bad_member}")
        return archive.read(member)


def check_binary(data, kind, machine):
    if kind == "PE" and data[:2] == b"MZ":
        offset = struct.unpack_from("<I", data, 60)[0]
        if data[offset:offset + 4] == b"PE\0\0" and struct.unpack_from("<H", data, offset + 4)[0] == machine:
            return
    elif kind == "ELF" and data[:6] == b"\x7fELF\x02\x01" and struct.unpack_from("<H", data, 18)[0] == machine:
        return
    elif (kind == "FreeBSD ELF" and data[:6] == (b"\x7fELF\x01\x01" if machine == 3 else b"\x7fELF\x02\x01") and
          struct.unpack_from("<H", data, 18)[0] == machine and b"/libexec/ld-elf.so.1\0" in data[:4096]):
        return
    elif kind == "Mach-O" and data[:4] == b"\xcf\xfa\xed\xfe" and struct.unpack_from("<I", data, 4)[0] == machine:
        return
    raise ValueError(f"Expected {kind} executable for machine {machine:#x}")


def assemble(tag, staging, output):
    prefix = f"FFSeraph-{tag}-"
    packages = {
        *(f"Windows-{arch}.zip" for arch in WINDOWS),
        *(f"Linux-{arch}.tar.gz" for arch in LINUX),
        *(f"FreeBSD-{arch}.tar.gz" for arch in FREEBSD),
        *(f"macOS-{arch}.zip" for arch in MAC),
        *(f"Android-{arch}.apk" for arch in ANDROID),
        "ROCKNIX-R36S-arm64.zip", "Switch-preview.zip", "New-3DS-preview.zip",
        "Wii-U-preview.zip", "PS3-preview.zip", "PS4-preview.zip", "PSVita-preview.zip",
        "Xbox-360-preview.zip",
    }
    updates = {
        f"Windows-{arch}-game-update.exe" for arch in WINDOWS
    } | {f"Linux-{arch}-game-update" for arch in LINUX} | {
        f"FreeBSD-{arch}-game-update" for arch in FREEBSD
    } | {"ROCKNIX-R36S-arm64-game-update"}
    expected_names = {ALIASES.get(suffix, prefix + suffix) for suffix in packages | updates}
    optional_names = {prefix + "Windows-arm64-game-update.exe", prefix + "Linux-arm64-game-update"}
    names = {path.name for path in staging.iterdir()}
    if (missing := expected_names - optional_names - names) or (names - expected_names):
        raise ValueError(f"Unexpected artifact inventory. Missing {sorted(missing)}, extra {sorted(names - expected_names)}")

    def game_update(data, suffix):
        candidate = staging / (prefix + suffix)
        if candidate.exists() and candidate.read_bytes() != data:
            raise ValueError(f"{candidate.name} differs from the executable in the full package")
        (output / candidate.name).write_bytes(data)

    output.mkdir()
    for suffix in sorted(packages):
        source = staging / ALIASES.get(suffix, prefix + suffix)
        shutil.copyfile(source, output / (prefix + suffix))
        if suffix.startswith("Windows-"):
            arch = suffix.removeprefix("Windows-").removesuffix(".zip")
            data = zip_member(source, "FFSeraphGame.exe")
            check_binary(data, "PE", WINDOWS[arch])
            game_update(data, f"Windows-{arch}-game-update.exe")
        elif suffix.startswith(("Linux-", "FreeBSD-")):
            system, arch = suffix.removesuffix(".tar.gz").split("-")
            with tarfile.open(source, "r:gz") as archive:
                check_paths(archive.getnames())
                member = next(m for m in archive if m.isfile() and PurePosixPath(m.name) == PurePosixPath("FFSeraphGame"))
                with archive.extractfile(member) as binary:
                    data = binary.read()
            if system == "Linux":
                check_binary(data, "ELF", LINUX[arch])
            else:
                check_binary(data, "FreeBSD ELF", FREEBSD[arch])
            game_update(data, f"{system}-{arch}-game-update")
        elif suffix.startswith("macOS-"):
            arch = suffix.removeprefix("macOS-").removesuffix(".zip")
            check_binary(zip_member(source, "FFSeraph.app/Contents/MacOS/FFSeraphGame"), "Mach-O", MAC[arch])
        elif suffix.startswith("Android-"):
            arch = suffix.removeprefix("Android-").removesuffix(".apk")
            with zipfile.ZipFile(source) as archive:
                check_paths(archive.namelist())
                abis = {name.split("/")[1] for name in archive.namelist()
                        if name.startswith("lib/") and name.endswith("/libmain.so")}
                if abis != ANDROID[arch] or archive.testzip() is not None:
                    raise ValueError(f"Invalid Android package {source.name}")
        elif suffix == "ROCKNIX-R36S-arm64.zip":
            data = zip_member(source, "ffseraph/FFSeraphGame")
            check_binary(data, "ELF", LINUX["arm64"])
            game_update(data, "ROCKNIX-R36S-arm64-game-update")
        elif suffix == "Switch-preview.zip":
            if zip_member(source, "switch/FFSeraph/FFSeraph.nro")[16:20] != b"NRO0":
                raise ValueError("Invalid Switch executable")
        elif suffix == "New-3DS-preview.zip":
            if zip_member(source, "3ds/FFSeraph/FFSeraph.3dsx")[:4] != b"3DSX":
                raise ValueError("Invalid New 3DS executable")
        elif suffix == "Wii-U-preview.zip":
            if zip_member(source, "wiiu/apps/FFSeraph/FFSeraph.wuhb")[:4] != b"WUHB":
                raise ValueError("Invalid Wii U bundle")
        elif suffix == "PS3-preview.zip":
            data = zip_member(source, "FFSeraph-PS3/FFSeraph.pkg")
            if data[:4] != b"\x7fPKG" or data[0x30:0x54] != PS3_CONTENT:
                raise ValueError("Invalid PS3 package")
        elif suffix == "PS4-preview.zip":
            data = zip_member(source, "FFSeraph-PS4/FFSeraph.pkg")
            if data[:4] != b"\x7fCNT" or data[0x40:0x64] != PS4_CONTENT:
                raise ValueError("Invalid PS4 package")
        elif suffix == "Xbox-360-preview.zip":
            if zip_member(source, "FFSeraph/default.xex")[:4] != b"XEX2":
                raise ValueError("Invalid Xbox 360 executable")
        elif suffix == "PSVita-preview.zip":
            package = io.BytesIO(zip_member(source, "FFSeraph-PSVita/FFSeraph.vpk"))
            if (zip_member(package, "eboot.bin")[:4] != b"SCE\0" or
                    zip_member(package, "sce_sys/param.sfo")[:4] != b"\0PSF"):
                raise ValueError("Invalid PS Vita package")
        else:
            raise ValueError(f"No check for {source.name}")
        print(f"Verified {source.name}")

    checksums = []
    for path in sorted(output.iterdir()):
        with path.open("rb") as stream:
            digest = hashlib.file_digest(stream, "sha256").hexdigest()
        checksums.append(f"{digest}  {path.name}\n")
    (output / "SHA256SUMS.txt").write_text("".join(checksums), encoding="ascii", newline="\n")
    print(f"Assembled {len(checksums)} release files")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag")
    parser.add_argument("staging", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    assemble(args.tag, args.staging, args.output)
