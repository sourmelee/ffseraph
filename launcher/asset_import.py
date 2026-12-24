"""Import user-supplied assets with the local FFOracle converter."""
from __future__ import annotations

from dataclasses import replace
import hashlib
import io
import json
from pathlib import Path, PureWindowsPath
import re
import struct
import sys
import tempfile
import uuid
from profile_store import (MUSIC_LOOPS, REQUIRED, android_signature, artwork_path, changed_artwork,
                           profile_path, read_profile, ready, sha256)


PNG = b"\x89PNG\r\n\x1a\n"
IMAGE_NAME = re.compile(r"(?:fldchr|mc|feimg|mon|btlbg|sysimg|efcimg)[0-9]+(?:_[0-9]+)+\.png")


def catalog_at(oracle):
    oracle = oracle.resolve()
    catalog = oracle / "data" / "approved_ports.json"
    if not catalog.is_file() or (not getattr(sys, "frozen", False) and not (oracle / "ffd" / "__init__.py").is_file()):
        raise ValueError(f"FFOracle source and approved catalog are required at {oracle}")
    return catalog


def review_catalog(catalog):
    return catalog.with_name("palette_shape_candidates.json")


def review_items(catalog):
    path = review_catalog(catalog)
    if not path.is_file():
        return []
    data = json.loads(path.read_text(encoding="utf-8"))
    if data.get("format") != "fforacle-ports" or data.get("version") != 1:
        raise ValueError("Unsupported palette and shape review catalog")
    return [item for item in data["items"] if item.get("enabled") is False
            and item["kind"] in {"picture", "monster"}
            and item["target"].get("mode", "replace") == "replace"]


def catalog_entries(oracle):
    catalog = catalog_at(oracle)
    items = json.loads(catalog.read_text(encoding="utf-8"))["items"]
    known = {item["id"] for item in items}
    drafts = [item for item in review_items(catalog) if item["id"] not in known]
    return items, drafts


def catalog_choices(oracle):
    items, drafts = catalog_entries(oracle)
    slots = sorted({item["source"]["slot"] for item in [*items, *drafts] if item["source"].get("slot")})
    optional = [(item["id"], item["kind"]) for item in items if not item.get("enabled", True)]
    optional.extend((item["id"], "review draft, " + item["kind"]) for item in drafts)
    return slots, optional


def catalog_metadata(oracle):
    items, drafts = catalog_entries(oracle)
    return {entry["id"]: {"kind": entry["kind"], "label": entry.get("note", ""),
                          "source": entry["source"], "target": entry["target"],
                          "optional": not entry.get("enabled", True)} for entry in [*items, *drafts]}


def safe_name(name):
    return bool(re.fullmatch(r"[a-zA-Z0-9][a-zA-Z0-9_.-]*", name)) and not (
        name.endswith(".") or PureWindowsPath(name).is_reserved()
    )


MUSIC_NAME = re.compile(r"sndc?[01]_[0-9]+\.ogg")


def music_loop_row(name, wrapped):
    if (not MUSIC_NAME.fullmatch(name) or len(wrapped) < 43 or
            wrapped[:4] != b"mtxs" or wrapped[16:20] != b"OggS"):
        return None
    start, end = struct.unpack_from("<II", wrapped, 8)
    if start >= end:
        return None
    serial = struct.unpack_from("<I", wrapped, 30)[0]
    checksum = struct.unpack_from("<I", wrapped, 38)[0]
    return name, len(wrapped) - 16, serial, checksum, start, end


def write_music_loops(root, rows):
    path = root.parent / MUSIC_LOOPS
    with tempfile.NamedTemporaryFile(mode="w", encoding="ascii", dir=path.parent,
                                     delete=False, prefix=".music-loops-") as out:
        temporary = Path(out.name)
        try:
            out.write("FFSERAPH_MUSIC_LOOPS 1\n")
            for row in sorted(rows):
                out.write(" ".join(map(str, row)) + "\n")
            out.close()
            temporary.replace(path)
        finally:
            temporary.unlink(missing_ok=True)


def extract_obb(obb, directory):
    from ffd.containers.obb import _decrypted_obb_bytes, _iter_obb_entries, convert_for_proper_mode

    directory.mkdir()
    seen = set()
    loops = []
    for raw_name, payload, _ in _iter_obb_entries(_decrypted_obb_bytes(obb), "raw"):
        name, data, kind = convert_for_proper_mode(raw_name, payload)
        key = name.casefold()
        if not safe_name(name) or key in seen:
            raise ValueError(f"Unsafe or duplicate Android asset name: {name}")
        seen.add(key)
        (directory / name).write_bytes(data)
        if kind == "ogg" and (row := music_loop_row(name, payload)):
            loops.append(row)
    if not ready(directory):
        raise ValueError("The Android OBB is missing required game files")
    write_music_loops(directory, loops)
    return len(seen)


def restore_music_loops(workspace, oracle):
    profile = read_profile(workspace)
    if not profile:
        raise ValueError("Import an Android OBB first.")
    root = profile_path(workspace, profile["android"])
    if (root.parent / MUSIC_LOOPS).is_file():
        return 0
    source = profile["inputs"]["obb"]
    obb = Path(source["path"])
    if sha256(obb) != source["sha256"]:
        raise ValueError("The original imported OBB is required to restore its music loop points.")
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle.resolve()))
    from ffd.containers.obb import _decrypted_obb_bytes, _iter_obb_entries

    rows = []
    for name, wrapped, _ in _iter_obb_entries(_decrypted_obb_bytes(obb), "raw"):
        if not name.endswith(".dat"):
            continue
        row = music_loop_row(name[:-4] + ".ogg", wrapped)
        if row:
            clip = root / row[0]
            if clip.is_file() and clip.read_bytes() == wrapped[16:]:
                rows.append(row)
    if sha256(obb) != source["sha256"]:
        raise ValueError("The imported OBB changed while restoring music loop points.")
    write_music_loops(root, rows)
    return len(rows)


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
    # A remembered draft may have become an enabled recipe in a newer catalog.
    unknown = set(optional) - {item.id for item in items}
    if unknown:
        raise ValueError("Unknown optional artwork recipes: " + ", ".join(sorted(unknown)))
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


def style_rest(assets, base_root, destination, log):
    """Stand-ins in the phone's style for the Android textures that no scratchpad has a picture for."""
    from PIL import Image
    from ffd.ports import phone_style

    names = [path.stem for path in base_root.glob("*.png")
             if IMAGE_NAME.fullmatch(path.name) and not path.with_suffix(".dat").exists()]

    def read(folder, stem):
        with Image.open(folder / f"{stem}.png") as image:
            return image.convert("RGBA")

    own = {Path(row["file"]).stem: (lambda stem=Path(row["file"]).stem: read(destination, stem)) for row in assets}
    made = phone_style.fill(names, lambda stem: read(base_root, stem), own, log)
    rows = []
    for stem, (image, how) in sorted(made.items()):
        out = io.BytesIO()
        image.save(out, "PNG")
        payload = out.getvalue()
        (destination / f"{stem}.png").write_bytes(payload)
        rows.append({"file": f"{stem}.png", "recipe": phone_style.RECIPES[how], "size": list(image.size),
                     "sha256": hashlib.sha256(payload).hexdigest()})
    return rows


def convert(oracle, inputs, base_root, destination, log):
    from ffd.maps.mc_overrides import load_custom_palettes
    from ffd.ports.android import AndroidBase
    from ffd.ports.build import plan
    from ffd.ports.model import LEFTOVER_SLOT, PortItem, PortSet, load_portset
    from ffd.ports.sources import MobileSources, jar_files
    from ffd.tilesets.recipes import recipes

    catalog = catalog_at(oracle)
    items = load_portset(catalog).items
    known = {item.id for item in items}
    items.extend(PortItem.from_json(row) for row in review_items(catalog) if row["id"] not in known)
    slots = {slot: info["path"] for slot, info in inputs["chapters"].items()}
    if not slots and not inputs["jar"]:
        # The OBB contains its own Mobile picture packs. Preserve the base-only
        # import for other artwork unless the user explicitly selected a draft.
        items = [item for item in items if item.id in inputs["optional"] or
                 (item.enabled and item.source.get("slot") == LEFTOVER_SLOT and item.options.get("verify_pixels"))]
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
    log(f"Converting {len(selected)} selected recipes")
    result = plan(PortSet(items=selected, sources=slots), source, base, context)
    assets, excluded, errors = stage_overlay(result, base_root, destination)
    if inputs.get("style") and not errors and not result.errors:
        styled = style_rest(assets, base_root, destination, log)
        assets = sorted(assets + styled, key=lambda row: row["file"])
        excluded = {name: reason for name, reason in excluded.items() if name not in {row["file"] for row in styled}}
    return {"selected": [item.id for item in selected], "skipped": skipped, "excluded": excluded,
            "errors": result.errors + errors, "warnings": result.warnings, "assets": assets}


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


def import_profile(workspace, oracle, obb, chapters, jar, optional=(), rebuild=False, log=print, style=False):
    workspace = workspace.resolve()
    oracle = oracle.resolve()
    catalog = catalog_at(oracle)
    # FFOracle is a read-only source checkout. Avoid cache writes when executing its modules.
    sys.dont_write_bytecode = True
    sys.path.insert(0, str(oracle))
    inputs = {"obb": describe_source(obb, ".obb"),
              "chapters": {slot: describe_source(path, ".sp") for slot, path in sorted(chapters.items())},
              "jar": describe_source(jar, ".jar") if jar else None, "optional": sorted(set(optional)), "style": bool(style)}
    previous = read_profile(workspace)
    review = review_catalog(catalog)
    catalog_hash = (hashlib.sha256((sha256(catalog) + sha256(review)).encode("ascii")).hexdigest()
                    if review.is_file() else sha256(catalog))
    store = workspace / "profiles"
    store.mkdir(parents=True, exist_ok=True)
    base_root = profile_path(workspace, previous["android"]) if previous else None
    if (not base_root or previous["inputs"]["obb"]["sha256"] != inputs["obb"]["sha256"]
            or not ready(base_root) or previous.get("android_sha256") != android_signature(base_root)):
        base_root = None
    if (not rebuild and base_root and previous["inputs"] == inputs
            and previous["catalog_sha256"] == catalog_hash):
        artwork = artwork_path(workspace, previous)
        if artwork is None or changed_artwork(artwork, previous["assets"]) is None:
            log("The selected sources already match the active profile")
            return previous
    generation = store / uuid.uuid4().hex
    with tempfile.TemporaryDirectory(prefix=".staging-", dir=store) as temp:
        publication = Path(temp) / "profile"
        publication.mkdir()
        if base_root is None:
            base_root = publication / "obb_data"
            log(f"Extracted {extract_obb(inputs['obb']['path'], base_root)} Android files")
            android = generation / "obb_data"
        else:
            android = base_root
        base_hash = android_signature(base_root)
        report = {"assets": [], "selected": [], "errors": [], "skipped": {}, "excluded": {}, "warnings": []}
        overlay = publication / "sp_data"
        embedded = any(row.get("enabled", True) and row["source"].get("slot") == "Android leftovers"
                       and row.get("options", {}).get("verify_pixels")
                       for row in json.loads(catalog.read_text(encoding="utf-8"))["items"])
        if chapters or jar or optional or embedded or style:
            report = convert(oracle, inputs, base_root, overlay, log)
        if report["errors"]:
            write_profile(workspace / "last-import.json", {"inputs": inputs, **report})
            raise ValueError(f"{len(report['errors'])} conversion errors. See last-import.json for details.")
        artwork = str((generation / "sp_data").relative_to(workspace)) if report["assets"] else None
        sources = [inputs["obb"], *inputs["chapters"].values()]
        if inputs["jar"]:
            sources.append(inputs["jar"])
        for source in sources:
            if sha256(Path(source["path"])) != source["sha256"]:
                raise ValueError(f"Source changed during import: {source['path']}. Retry with the intended file.")
        profile = {"format": 1, "catalog_sha256": catalog_hash, "inputs": inputs, "android_sha256": base_hash,
                   "android": str(android.relative_to(workspace)), "overlay": artwork, **report}
        publication.rename(generation)
        write_profile(workspace / "active.json", profile)
    log(f"Activated profile with {len(report['assets'])} Mobile PNGs")
    return profile
