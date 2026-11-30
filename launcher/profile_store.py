"""Shared layout for the portable launcher and the import worker."""
import hashlib
import json
from pathlib import Path
import sys


REPO = Path(__file__).resolve().parents[1]
REQUIRED = ("boot_data.dat", "field_constant.dat", "layout.dat", "system_message.msd")
MUSIC_LOOPS = "ffseraph-music-loops.txt"


def installation():
    return Path(sys.executable).resolve().parent if getattr(sys, "frozen", False) else REPO


def sha256(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def android_signature(root):
    """Identity of the flat Android base validated by the converter."""
    digest = hashlib.sha256()
    for path in sorted(root.iterdir()):
        if path.is_file():
            digest.update(path.name.encode("utf-8") + b"\0" + bytes.fromhex(sha256(path)))
    return digest.hexdigest()


def ready(root):
    return all((root / name).is_file() for name in REQUIRED)


def read_profile(workspace):
    path = workspace / "active.json"
    if not path.is_file():
        return None
    profile = json.loads(path.read_text(encoding="utf-8"))
    if profile.get("format") != 1:
        raise ValueError("Unrecognized launcher profile format")
    return profile


def profile_path(workspace, value):
    path = (workspace / value).resolve()
    if not path.is_relative_to(workspace.resolve()):
        raise ValueError("Imported profile is outside the launcher workspace")
    return path


def changed_artwork(root, entries):
    for asset in entries:
        path = profile_path(root, asset["file"])
        if not path.is_file() or sha256(path) != asset["sha256"]:
            return asset["file"]
    return None


def artwork_path(workspace, profile):
    if not profile or not profile["assets"]:
        return None
    if profile.get("overlay"):
        return profile_path(workspace, profile["overlay"])
    old = profile_path(workspace, profile["hybrid"]).parent
    path = old / "sp_data"
    return path if path.is_dir() else old / "overlay"
