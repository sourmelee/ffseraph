"""Portable preferences and catalog rows for the artwork picker."""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
import re
import tempfile


OPTIONS = "artwork-options.txt"
HEADER = "FFSERAPH_ARTWORK_OPTIONS 1"
TEXTURE = re.compile(r"(?:fldchr|mc|feimg|mon|btlbg|sysimg|efcimg)[0-9]+(?:_[0-9]+)+\.png")
CATEGORIES = {"fldchr": "Characters", "mc": "Map tiles", "feimg": "Field effects",
              "btlbg": "Battle backgrounds", "mon": "Monsters", "sysimg": "Menus and HUD",
              "efcimg": "Battle effects"}
RECIPE_CATEGORIES = {"character": "Characters", "tileset": "Map tiles", "battle_bg": "Battle backgrounds",
                     "monster": "Monsters", "battle_ui": "Menus and HUD", "weapons": "Weapons",
                     "picture": "Effects and pictures"}


def read_options(workspace):
    try:
        header, *lines = (workspace / OPTIONS).read_text(encoding="utf-8").splitlines()
    except FileNotFoundError:
        return set(), None
    except ValueError:
        raise ValueError("The artwork preferences file is empty.") from None
    if header != HEADER:
        raise ValueError("Unrecognized artwork preferences format.")
    disabled = {line[5:] for line in lines if line.startswith("skip ") and TEXTURE.fullmatch(line[5:])}
    recipes = {line[7:] for line in lines if line.startswith("recipe ") and line[7:]}
    return disabled, recipes


def write_options(workspace, disabled, recipes):
    workspace.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", newline="\n", dir=workspace, delete=False) as out:
        temporary = Path(out.name)
        try:
            out.write(HEADER + "\n")
            out.writelines(f"skip {name}\n" for name in sorted(disabled) if TEXTURE.fullmatch(name))
            out.writelines(f"recipe {key}\n" for key in sorted(recipes) if re.fullmatch(r"[\w.-]+", key))
            out.close()
            temporary.replace(workspace / OPTIONS)
        finally:
            temporary.unlink(missing_ok=True)


@dataclass(frozen=True)
class ArtworkRow:
    key: str
    label: str
    category: str
    recipe: str
    source: str
    texture: str | None = None
    size: str = ""
    reason: str = ""
    optional: bool = False


def artwork_rows(profile, catalog):
    profile = profile or {}
    converted = set()
    rows = []

    def provenance(info):
        source = info.get("source", {})
        return " · ".join(str(source[field]) for field in ("slot", "pack", "entry", "palette") if field in source)

    for asset in profile.get("assets", ()):
        name, recipe = asset["file"], asset["recipe"]
        if not TEXTURE.fullmatch(name):
            continue
        info = catalog.get(recipe, {})
        category = CATEGORIES[re.match(r"[a-z]+", name)[0]]
        label = " ".join(info.get("label", "").split()) or name.removesuffix(".png")
        size = " × ".join(str(value) for value in asset.get("size", ()))
        rows.append(ArtworkRow(name, label, category, recipe, provenance(info), name, size))
        converted.add(recipe)

    for key, info in catalog.items():
        if key in converted and not info.get("optional"):
            continue
        kind = info["kind"]
        category = RECIPE_CATEGORIES.get(kind, "Other")
        target = info.get("target", {})
        label = " ".join(info.get("label", "").split()) or str(target.get("stem", f"{category} {target.get('id', key)}"))
        reason = profile.get("skipped", {}).get(key) or profile.get("excluded", {}).get(key) or "No converted texture."
        rows.append(ArtworkRow("recipe:" + key, label, category, key, provenance(info), reason=str(reason),
                               optional=info.get("optional", False)))
    return sorted(rows, key=lambda row: (row.category, row.label.casefold(), row.key))
