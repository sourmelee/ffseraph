"""Shared layout for the portable launcher and the import worker."""
import hashlib
import json
import os
from pathlib import Path
import sys
import tempfile


REPO = Path(__file__).resolve().parents[1]
REQUIRED = ("boot_data.dat", "field_constant.dat", "layout.dat", "system_message.msd")
MUSIC_LOOPS = "ffseraph-music-loops.txt"


def write_json(path, data):
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", dir=path.parent, delete=False) as out:
        temporary = Path(out.name)
        try:
            json.dump(data, out, ensure_ascii=False)
            out.write("\n")
            out.close()
            temporary.replace(path)
        finally:
            temporary.unlink(missing_ok=True)


def installation():
    return Path(sys.executable).resolve().parent if getattr(sys, "frozen", False) else REPO


def user_data():
    """Where launcher data and saves live. Inside a macOS app bundle the
    installation folder is read-only (and may be translocated), so the Mac app
    uses ~/Library/Application Support/FFSeraph (owner decision, 16 December).
    Everywhere else the portable folder beside the programs is kept."""
    if sys.platform == "darwin" and getattr(sys, "frozen", False):
        folder = Path.home() / "Library" / "Application Support" / "FFSeraph"
        folder.mkdir(parents=True, exist_ok=True)
        return folder
    return installation()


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


def directory_stamp(root):
    with os.scandir(root) as entries:
        files = {}
        for entry in entries:
            if entry.is_file():
                info = entry.stat()
                files[entry.name] = [info.st_size, info.st_mtime_ns, info.st_ctime_ns]
        return files


def verify_artwork(workspace, profile, root, overlay, *, force=False):
    """Keep the content verification across launches until the manifest, roots or files change."""
    cache_path = workspace / "verified-artwork.json"

    def stamp():
        manifest = {"base": profile.get("android_sha256"), "assets": profile["assets"]}
        manifest_digest = hashlib.sha256(json.dumps(manifest, sort_keys=True).encode("utf-8")).hexdigest()
        return {"format": 1, "manifest": manifest_digest, "android": str(root.resolve()),
                "overlay": str(overlay.resolve()), "base_files": directory_stamp(root),
                "artwork_files": directory_stamp(overlay)}

    before = stamp()
    if not force:
        try:
            if json.loads(cache_path.read_text(encoding="utf-8")) == before:
                return None
        except (OSError, ValueError):
            pass
    if profile.get("android_sha256") != android_signature(root):
        return "Mobile artwork was verified for different game data. Android artwork is available."
    if corrupt := changed_artwork(overlay, profile["assets"]):
        return f"Artwork changed since import: {corrupt}. Import the original files again."
    if before != stamp():
        return "Game files changed during verification. Verify the selected data again."
    try:
        write_json(cache_path, before)
    except OSError:
        pass  # The verified profile can still play from a read-only launcher folder.
    return None
