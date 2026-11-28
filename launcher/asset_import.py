"""Import user-supplied assets with the local FFOracle converter."""
from __future__ import annotations

from dataclasses import replace
import hashlib
import io
import json
from pathlib import Path, PureWindowsPath
import re
import shutil
import sys
import tempfile
import uuid


REPO = Path(__file__).resolve().parents[1]
REQUIRED = ("boot_data.dat", "field_constant.dat", "layout.dat", "system_message.msd")
PNG = b"\x89PNG\r\n\x1a\n"
IMAGE_NAME = re.compile(r"(?:fldchr|mc|feimg|mon|btlbg|sysimg|efcimg)[0-9]+(?:_[0-9]+)+\.png")


def sha256(path):
    with path.open("rb") as source:
        return hashlib.file_digest(source, "sha256").hexdigest()


def ready(root):
    return all((root / name).is_file() for name in REQUIRED)


def android_signature(root):
    digest = hashlib.sha256()
    for path in sorted(root.iterdir()):
        if path.is_file():
            digest.update(path.name.encode("utf-8") + b"\0" + bytes.fromhex(sha256(path)))
    return digest.hexdigest()


def catalog_at(oracle):
    oracle = oracle.resolve()
    catalog = oracle / "data" / "approved_ports.json"
    if not catalog.is_file() or not (oracle / "ffd" / "__init__.py").is_file():
        raise ValueError(f"FFOracle source and approved catalog are required at {oracle}")
    return catalog


def catalog_choices(oracle):
    items = json.loads(catalog_at(oracle).read_text(encoding="utf-8"))["items"]
    slots = sorted({item["source"]["slot"] for item in items if item["source"].get("slot")})
    optional = [(item["id"], item["kind"]) for item in items if not item.get("enabled", True)]
    return slots, optional


def safe_name(name):
    return bool(re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_.-]*", name)) and not (
        name.endswith(".") or PureWindowsPath(name).is_reserved()
    )


def extract_obb(obb, directory):
    from ffd.containers.obb import _decrypted_obb_bytes, _iter_obb_entries

    directory.mkdir()
    seen = set()
    for name, data, _ in _iter_obb_entries(_decrypted_obb_bytes(obb), "proper"):
        key = name.casefold()
        if not safe_name(name) or key in seen:
            raise ValueError(f"Unsafe or duplicate Android asset name: {name}")
        seen.add(key)
        (directory / name).write_bytes(data)
    if not ready(directory):
        raise ValueError("The Android OBB is missing required game files")
    return len(seen)


def catalog_spec(item, data_dir):
    # Approved custom character specs are relative to the catalog, whereas
    # FFOracle also accepts built-in names such as character_main.json.
    options = item.options.copy()
    for key in ("spec", "tileset_layout"):
        spec = options.get(key)
        if isinstance(spec, str) and spec.startswith("approved_ports/"):
            path = (data_dir / spec).resolve()
            if not path.is_relative_to(data_dir) or not path.is_file():
                raise ValueError(f"{item.id} references a missing catalog spec: {spec}")
            options[key] = str(path)
    return replace(item, options=options)


def tile_chapters(options, data_dir, recipes):
    """Read the native and transitive donor declarations in approved FFOracle layouts."""
    chapters, visited = set(), set()

    def recipe(key):
        if key:
            chapters.update(source[0] for source in recipes[key]["sources"])

    def layout(path):
        path = path.resolve()
        if not path.is_relative_to(data_dir):
            raise ValueError(f"Tileset layout is outside the approved data directory: {path}")
        if path in visited:
            return
        visited.add(path)
        spec = json.loads(path.read_text(encoding="utf-8"))
        for source in spec.get("sources", {}).values():
            recipe(source.get("tileset_recipe"))
            recipe(source.get("seed_recipe"))
            if "slot" in source:
                chapters.add(source["slot"])
            if "tileset_layout" in source:
                layout(path.parent / source["tileset_layout"])

    recipe(options.get("tileset_recipe"))
    if options.get("tileset_layout"):
        layout(data_dir / options["tileset_layout"])
    return chapters


def select_recipes(items, optional, available, leftover_slot, data_dir, recipes):
    unknown = set(optional) - {item.id for item in items if not item.enabled}
    if unknown:
        raise ValueError("Unknown optional approved recipes: " + ", ".join(sorted(unknown)))
    selected = []
    skipped = {}
    for item in items:
        if not item.enabled and item.id not in optional:
            continue
        slot = item.source.get("slot")
        if item.target.get("mode", "replace") != "replace" or item.kind == "effect":
            skipped[item.id] = "Requires new asset IDs or changes to game data"
        elif slot and slot != leftover_slot and slot not in available:
            skipped[item.id] = f"Missing {slot} scratchpad"
        else:
            item = catalog_spec(item, data_dir)
            missing = tile_chapters(item.options, data_dir, recipes) - available.keys() if item.kind == "tileset" else set()
            if missing:
                skipped[item.id] = "Missing tileset donor scratchpads: " + ", ".join(sorted(missing))
            else:
                selected.append(replace(item, enabled=True))
    return selected, skipped


def png_size(payload):
    from PIL import Image

    if not payload.startswith(PNG):
        raise ValueError("Expected PNG data")
    with Image.open(io.BytesIO(payload), formats=["PNG"]) as image:
        image.verify()
    with Image.open(io.BytesIO(payload), formats=["PNG"]) as image:
        image.load()
        return list(image.size)


def stage_overlay(result, base_root, destination):
    """Admit only decoded, same-canvas PNGs that use the Android layout."""
    owners = {converted.stem: converted.item_id for converted in result.converted}
    if result.weapons:
        item_id, weapons = result.weapons
        owners.update({stem: item_id for stem in weapons.textures})
    dependent_hud = set()
    if result.ui:
        item_id, hud = result.ui
        owners.update({stem: item_id for stem in hud.sheets})
        if hud.sysanm is not None and result.proper["sysanm.dat"] != (base_root / "sysanm.dat").read_bytes():
            dependent_hud.update(hud.sheets)
    destination.mkdir()
    assets, excluded, errors = [], {}, []
    for name, payload in sorted(result.proper.items()):
        stem = Path(name).stem
        original = base_root / name
        if not IMAGE_NAME.fullmatch(name) or not original.is_file() or (base_root / f"{stem}.dat").exists():
            excluded[name] = "No eligible loose Android PNG for this output"
            continue
        if stem in dependent_hud:
            excluded[name] = "Requires the converted HUD animation table"
            continue
        try:
            dimensions = png_size(payload)
            if dimensions != png_size(original.read_bytes()):
                excluded[name] = "Converted canvas differs from the Android canvas"
                continue
        except (OSError, ValueError, SyntaxError) as error:
            errors.append(f"{name}: {error}")
            continue
        (destination / name).write_bytes(payload)
        assets.append({"file": name, "recipe": owners[stem], "size": dimensions,
                       "sha256": hashlib.sha256(payload).hexdigest()})
    return assets, excluded, errors


def convert(oracle, inputs, base_root, destination, log):
    from ffd.maps.mc_overrides import load_custom_palettes
    from ffd.ports.android import AndroidBase
    from ffd.ports.build import plan
    from ffd.ports.model import LEFTOVER_SLOT, PortSet, load_portset
    from ffd.ports.sources import MobileSources, jar_files
    from ffd.tilesets.recipes import recipes

    catalog = catalog_at(oracle)
    items = load_portset(catalog).items
    slots = {slot: info["path"] for slot, info in inputs["chapters"].items()}
    valid_slots = {item.source.get("slot") for item in items} - {None, LEFTOVER_SLOT}
    if set(slots) - valid_slots:
        raise ValueError("Unknown chapter slots: " + ", ".join(sorted(set(slots) - valid_slots)))
    jar_data = jar_files(inputs["jar"]["path"]) if inputs["jar"] else {}
    if inputs["jar"] and not {"icon_all.bmp", "btl_system.bmp"} <= jar_data.keys():
        raise ValueError("The selected Mobile JAR does not contain the expected UI assets")
    base = AndroidBase.from_obb(inputs["obb"]["path"], proper_dir=base_root)
    source = MobileSources.from_paths(slots, base.raw, jar_data)
    selected, skipped = select_recipes(items, inputs["optional"], source.slots, LEFTOVER_SLOT, catalog.parent, recipes())
    if not jar_data:
        skipped.update({item.id: "No Mobile JAR selected" for item in selected if item.kind == "battle_ui"})
        selected = [item for item in selected if item.kind != "battle_ui"]
    palettes = catalog.parent / "custom_palettes.json"
    context = {"tileset_builds": load_custom_palettes(palettes)} if palettes.is_file() else {}
    log(f"Converting {len(selected)} approved recipes")
    result = plan(PortSet(items=selected, sources=slots), source, base, context)
    assets, excluded, errors = stage_overlay(result, base_root, destination)
    return {"selected": [item.id for item in selected], "skipped": skipped, "excluded": excluded,
            "errors": result.errors + errors, "warnings": result.warnings, "assets": assets}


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


def write_profile(path, profile):
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", dir=path.parent,
                                     delete=False, prefix=".manifest-") as out:
        temp = Path(out.name)
        try:
            json.dump(profile, out, indent=2, ensure_ascii=False)
            out.write("\n")
            out.close()
            temp.replace(path)
        finally:
            temp.unlink(missing_ok=True)


def describe_source(value, suffix):
    path = Path(value).resolve(strict=True)
    if path.suffix.lower() != suffix or not path.is_file():
        raise ValueError(f"Expected a {suffix} file: {path}")
    return {"path": str(path), "sha256": sha256(path)}


def import_profile(workspace, oracle, obb, chapters, jar, optional=(), rebuild=False, log=print):
    workspace = workspace.resolve()
    oracle = oracle.resolve()
    catalog = catalog_at(oracle)
    # FFOracle is a read-only source checkout. Avoid cache writes when executing its modules.
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    inputs = {"obb": describe_source(obb, ".obb"),
              "chapters": {slot: describe_source(path, ".sp") for slot, path in sorted(chapters.items())},
              "jar": describe_source(jar, ".jar") if jar else None, "optional": sorted(set(optional))}
    previous = read_profile(workspace)
    catalog_hash = sha256(catalog)
    store = workspace / "profiles"
    store.mkdir(parents=True, exist_ok=True)
    base_root = profile_path(workspace, previous["android"]) if previous else None
    if (not base_root or previous["inputs"]["obb"]["sha256"] != inputs["obb"]["sha256"]
            or not ready(base_root) or previous.get("android_sha256") != android_signature(base_root)):
        base_root = None
    if (not rebuild and base_root and previous["inputs"] == inputs
            and previous["catalog_sha256"] == catalog_hash):
        hybrid = profile_path(workspace, previous["hybrid"]) if previous["hybrid"] else None
        if hybrid is None or (ready(hybrid) and changed_artwork(hybrid, previous["assets"]) is None):
            log("The selected sources already match the active profile")
            return previous
    generation = store / uuid.uuid4().hex
    with tempfile.TemporaryDirectory(prefix=".staging-", dir=store) as temp:
        publication = Path(temp) / "profile"
        publication.mkdir()
        if base_root is None:
            base_root = publication / "android"
            log(f"Extracted {extract_obb(inputs['obb']['path'], base_root)} Android files")
            android = generation / "android"
        else:
            android = base_root
        base_hash = android_signature(base_root)
        report = {"assets": [], "selected": [], "errors": [], "skipped": {}, "excluded": {}, "warnings": []}
        overlay = publication / "overlay"
        if chapters or jar:
            report = convert(oracle, inputs, base_root, overlay, log)
        if report["errors"]:
            write_profile(workspace / "last-import.json", {"inputs": inputs, **report})
            raise ValueError(f"{len(report['errors'])} conversion errors. See last-import.json for details.")
        hybrid = None
        if report["assets"]:
            # Keep both the proven Android base and an independent game-readable
            # hybrid directory. Copies avoid modifying the base through a hard link.
            shutil.copytree(base_root, publication / "hybrid")
            for asset in report["assets"]:
                name = asset["file"]
                shutil.copyfile(overlay / name, publication / "hybrid" / name)
            hybrid = str((generation / "hybrid").relative_to(workspace))
        sources = [inputs["obb"], *inputs["chapters"].values()]
        if inputs["jar"]:
            sources.append(inputs["jar"])
        for source in sources:
            if sha256(Path(source["path"])) != source["sha256"]:
                raise ValueError(f"Source changed during import: {source['path']}. Retry with the intended file.")
        profile = {"format": 1, "catalog_sha256": catalog_hash, "inputs": inputs, "android_sha256": base_hash,
                   "android": str(android.relative_to(workspace)), "hybrid": hybrid, **report}
        publication.rename(generation)
        write_profile(workspace / "active.json", profile)
    log(f"Activated profile with {len(report['assets'])} Mobile PNGs")
    return profile
