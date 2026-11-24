"""FFOracle-backed PNG-only asset import. Original game data is never patched."""
from __future__ import annotations
from dataclasses import replace
import hashlib
import io
import json
import os
from pathlib import Path
import re
import shutil
import sys
import tempfile
import uuid
import zipfile

PNG = b"\x89PNG\r\n\x1a\n"
NEEDED = ("boot_data.dat", "field_constant.dat", "layout.dat", "system_message.msd")

def installation():
    return Path(sys.executable).resolve().parent if getattr(sys, "frozen", False) else Path(__file__).resolve().parent.parent

def oracle():
    root = (Path(sys._MEIPASS) / "fforacle" if getattr(sys, "frozen", False)
            else Path(os.environ.get("FFSERAPH_ORACLE_DIR", Path(__file__).resolve().parent.parent / "vendor" / "fforacle")))
    if not (root / "ffd" / "__init__.py").is_file() or not (root / "data" / "approved_ports.json").is_file():
        raise RuntimeError("Bundled FFOracle is missing; developer builds need vendor/fforacle or FFSERAPH_ORACLE_DIR.")
    if str(root) not in sys.path: sys.path.insert(0, str(root))
    return root

def digest(path):
    h = hashlib.sha256()
    with Path(path).open("rb") as f:
        for data in iter(lambda:f.read(1024*1024), b""): h.update(data)
    return h.hexdigest()

def slot_key(value):
    return re.sub(r"[^a-z0-9]", "", str(value).casefold())

def label(path, canonical=()):
    """Map disk filenames to the *exact* slot strings in FFOracle's catalog."""
    stem = re.sub(r"-[0-9a-f]{12}$", "", Path(path).stem, flags=re.I)
    key = slot_key(stem)
    matches = sorted({name for name in canonical if slot_key(name)==key})
    if len(matches)>1:
        raise ValueError(f"Ambiguous FFOracle slot for {path}: {matches}")
    if matches: return matches[0]
    m = re.fullmatch(r"Chapter[\s_-]*(\d+)", stem, flags=re.I)
    return "Chapter" + str(int(m.group(1))) if m else stem

def resolve_slots(root, scratchpads, canonical=()):
    slots={}
    for p in scratchpads:
        key=label(p,canonical)
        if key not in slots or (p.parent==root and slots[key].parent!=root):
            slots[key]=p
        elif p.parent==slots[key].parent and digest(slots[key])!=digest(p):
            raise ValueError(f"Conflicting scratchpads for {key}: {slots[key].name}, {p.name}")
    return slots

def find_jars(root):
    return [p for parent in (root/"raw_data",root) if parent.is_dir()
            for p in sorted(parent.iterdir()) if p.is_file() and p.suffix.lower()==".jar"]

def select_jar(root, reader, log=lambda _:None):
    """Use only a JAR FFOracle can read, never archive an unrelated JAR."""
    required={"icon_all.bmp","btl_system.bmp"}
    valid=[]
    rejected=[]
    for path in find_jars(root):
        data=reader(path)
        missing=required-set(data)
        if missing:
            rejected.append({"file":str(path),"missing":sorted(missing)})
            log(f"Ignored JAR {path.name}: missing {', '.join(sorted(missing))}")
        else:
            valid.append((path,data))
    if not valid: return None,{},rejected
    # Prefer new inputs over stored ones, but do not guess between different JARs.
    fresh=[pair for pair in valid if pair[0].parent==root]
    candidates=fresh or valid
    if len({digest(path) for path,_ in candidates})>1:
        raise ValueError("Multiple distinct Mobile JARs; retain only the intended source JAR for conversion")
    path,data=candidates[0]
    return path,data,rejected

def choose_recipes(items, optional, slots, leftover_slot, jar_data):
    """Honor enabled recipes and explicitly enabled optional approved recipes."""
    active=[]
    skipped=[]
    optional=set(optional or ())
    for item in items:
        if not item.enabled and item.id not in optional: continue
        reason=None
        slot=item.source.get("slot")
        if item.target.get("mode","replace")!="replace":
            reason="requires gameplay rewiring"
        elif slot and slot!=leftover_slot and slot not in slots:
            reason=f"unavailable {slot}"
        elif item.kind=="battle_ui" and not {"icon_all.bmp","btl_system.bmp"}.issubset(jar_data):
            reason="Mobile JAR missing icon_all.bmp or btl_system.bmp"
        if reason:
            skipped.append(f"{item.id} ({item.label()}): {reason}")
        else:
            active.append(item if item.enabled else replace(item,enabled=True))
    return active,skipped

def find_inputs(root):
    obbs, sps = [], []
    for parent in (root/"raw_data", root):
        if parent.is_dir():
            for p in sorted(parent.iterdir()):
                if p.is_file() and p.suffix.lower()==".obb": obbs.append(p)
                if p.is_file() and p.suffix.lower()==".sp": sps.append(p)
    return obbs,sps

def archive(path,root):
    parent=root/"raw_data"
    parent.mkdir(parents=True,exist_ok=True)
    if path.parent.resolve()==parent.resolve(): return path
    dst=parent/path.name
    if dst.exists():
        if digest(path)==digest(dst):
            path.unlink()
            return dst
        dst=parent/(path.stem+"-"+digest(path)[:12]+path.suffix)
    shutil.move(str(path),str(dst))
    return dst

def approved():
    with (oracle()/"data"/"approved_ports.json").open(encoding="utf-8") as f:
        doc=json.load(f)
    if doc.get("format")!="fforacle-ports": raise ValueError("Unknown FFOracle catalog")
    return doc["items"]

def safe_png(name):
    return name.lower().endswith(".png") and name==Path(name).name and "/" not in name and "\\" not in name

def extract(obb, root, log=print):
    """Decode into staging, validate, then install. Never change a good baseline."""
    oracle()
    from ffd.containers.obb import _decrypted_obb_bytes, _iter_obb_entries
    target=root/"obb_data"
    if all((target/n).is_file() for n in NEEDED):
        archive(obb,root)
        return 0
    if target.exists(): raise RuntimeError("Incomplete obb_data exists; relocate it before import")
    stage=Path(tempfile.mkdtemp(prefix=".obb-stage-",dir=root))
    try:
        entries=0
        for name,data,_ in _iter_obb_entries(_decrypted_obb_bytes(obb),"proper"):
            if not name or name in (".","..") or "/" in name or "\\" in name:
                raise ValueError("Unsafe OBB entry name")
            dst=stage/name
            if dst.exists(): raise ValueError("Duplicate OBB entry")
            dst.write_bytes(data)
            entries+=1
        if entries<100 or not all((stage/n).is_file() for n in NEEDED):
            raise ValueError("Invalid or incomplete Android OBB")
        stage.rename(target)
        archive(obb,root)
        log(f"Extracted {entries} Android assets")
        return entries
    finally:
        if stage.exists(): shutil.rmtree(stage)

def convert(root, optional=None, log=print):
    """Run FFOracle's approved conversions and publish ONLY existing PNG replacements."""
    base=oracle()
    from ffd.ports.model import load_portset,PortSet,LEFTOVER_SLOT
    from ffd.ports.sources import MobileSources,jar_files
    from ffd.ports.android import AndroidBase
    from ffd.ports.build import plan
    if not all((root/"obb_data"/n).is_file() for n in NEEDED):
        raise RuntimeError("Import original Android assets first")
    obbs,sps=find_inputs(root)
    if not sps: return {"written":0,"message":"No Mobile scratchpads"}
    catalog=load_portset(base/"data"/"approved_ports.json")
    canonical={item.source.get("slot") for item in catalog.items if item.source.get("slot")}
    slots=resolve_slots(root,sps,canonical)
    jar_path,jar_data,rejected_jars=select_jar(root,jar_files,log)
    for slot,path in sorted(slots.items()):
        log(f"Detected {path.name} -> {slot}")
    log(f"Mobile JAR: {jar_path.name if jar_path else 'not found (battle UI skipped)'}")
    obb=next((p for p in obbs if p.parent==root/"raw_data"),obbs[0] if obbs else None)
    android=AndroidBase.from_obb(obb,proper_dir=root/"obb_data") if obb else AndroidBase.from_folders(None,root/"obb_data")
    source_files=android.raw if android.raw is not None else android.proper
    source=MobileSources.from_paths({k:str(p) for k,p in slots.items()},source_files,jar_data)
    active,skipped=choose_recipes(catalog.items,optional,source.slots,LEFTOVER_SLOT,jar_data)
    log(f"Selected {len(active)} approved recipes; {len(skipped)} unavailable or incompatible")
    ctx={}
    try:
        from ffd.maps.mc_overrides import load_custom_palettes
        p=base/"data"/"custom_palettes.json"
        if p.exists(): ctx={"tileset_builds":load_custom_palettes(p)}
    except (ImportError,OSError): pass
    selected=PortSet(items=active,sources={k:str(v) for k,v in slots.items()},name="FFSeraph PNG only")
    result=plan(selected,source,android,ctx,log=log)
    images={}
    for name,data in result.proper.items():
        if safe_png(name) and data.startswith(PNG) and (root/"obb_data"/name).is_file():
            images[name]=data
        else:
            skipped.append(f"Rejected incompatible/non-PNG output: {name}")
    target=root/"sp_data"
    stage=Path(tempfile.mkdtemp(prefix=".sp-stage-",dir=root))
    backup=root/(".sp-backup-"+uuid.uuid4().hex)
    try:
        if target.is_dir():
            # Preserve prior approved PNGs, never retain stale DAT or arbitrary
            # files from a legacy Mobile overlay when merging new chapters.
            for old in target.iterdir():
                if old.is_file() and safe_png(old.name):
                    payload=old.read_bytes()
                    if payload.startswith(PNG) and (root/"obb_data"/old.name).is_file():
                        (stage/old.name).write_bytes(payload)
        for name,data in images.items(): (stage/name).write_bytes(data)
        if target.exists(): target.rename(backup)
        try: stage.rename(target)
        except Exception:
            if backup.exists() and not target.exists(): backup.rename(target)
            raise
        if backup.exists(): shutil.rmtree(backup)
    finally:
        if stage.exists(): shutil.rmtree(stage)
    archived=[]
    detected={k:str(v) for k,v in sorted(slots.items())}
    selected_jar=str(jar_path) if jar_path else None
    if not result.errors:
        for p in slots.values():
            if p.parent==root: archived.append(str(archive(p,root)))
        if jar_path is not None and jar_path.parent==root:
            archived.append(str(archive(jar_path,root)))
    report={"written":len(images),"errors":result.errors,"warnings":result.warnings,
            "skipped":skipped,"archived":archived,
            "detected_scratchpads":[str(p) for p in sps],"resolved_slots":detected,
            "expected_slots":sorted(canonical-{LEFTOVER_SLOT}),
            "missing_slots":sorted(canonical-{LEFTOVER_SLOT}-set(source.slots)),
            "mobile_jar":selected_jar,"ignored_jars":rejected_jars,
            "selected_recipes":len(active),"selected_by_kind":{k:sum(i.kind==k for i in active) for k in sorted({i.kind for i in active})},
            "written_files":sorted(images),"overlay_total":sum(p.is_file() and safe_png(p.name) for p in target.iterdir())}
    (root/"reports").mkdir(exist_ok=True)
    (root/"reports"/"mobile-conversion.json").write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding="utf-8")
    log(f"Converted {len(images)} approved PNGs; FFOracle errors: {len(result.errors)}")
    return report


def self_test():
    """Run real FFOracle/Pillow operations inside the frozen distribution."""
    base=oracle()
    from PIL import Image, ImageDraw, ImageFont, ImageOps, ImageChops
    from ffd.ports.model import load_portset,PortItem,LEFTOVER_SLOT
    from ffd.ports.sources import jar_files
    from ffd.ports.convert import mobile_picture,place,encode,png_bytes
    from ffd.ports import build,battle_ui,android
    from ffd.sprites.mobile_to_android import convert_mobile_sheet_to_android
    from ffd.sprites.mobile_tile_to_android import convert_mobile_tileset_to_android
    catalog=load_portset(base/"data"/"approved_ports.json")
    canonical={i.source.get("slot") for i in catalog.items if i.source.get("slot")}
    def require(ok,why):
        if not ok: raise RuntimeError(why)
    for chapter in ("Chapter1","Chapter3","Chapter4","Chapter5"):
        require(chapter in canonical,"Pinned catalog no longer contains "+chapter)
        require(label(chapter.replace("Chapter","Chapter ")+".sp",canonical)==chapter,"Canonical chapter lookup failed: "+chapter)
    source=Image.new("RGBA",(16,24),(0,0,0,0))
    ImageDraw.Draw(source).rectangle((2,2,13,21),fill=(255,0,0,255))
    character=convert_mobile_sheet_to_android(source,{"frames":[{"x":0,"y":0,"w":16,"h":24}]},
        {"mobile_source":{"cell_w":16,"cell_h":24,"cols":1,"rows":1},
         "android_target":{"output_size":[16,24],"scale":1},
         "frame_map":{"0":{"mobile_col":0,"mobile_row":0}}})
    require(character.getpixel((8,12))==(255,0,0,255),"Character conversion failed")
    class Fixture:
        def image(self,slot,pack,entry,palette):
            require((slot,pack,entry,palette)==("Chapter3","ene.dat",0,0),"Monster source selection failed")
            return source
    item=PortItem(kind="monster",source={"slot":"Chapter3","pack":"ene.dat","entry":0,"palette":0})
    pic=mobile_picture(item,Fixture(),{})
    canvas,_,logical=place(pic,{"scale":2,"canvas":"own"})
    raw,container,notes=encode(canvas,"INP",0,logical)
    require(raw.startswith(b"INP") and raw[4:].startswith(PNG),"Monster PNG encoding failed")
    tile=convert_mobile_tileset_to_android(Image.new("RGBA",(16,16),(0,255,0,255)),
        {"android_target":{"output_size":[32,32],"fill_from_android":False}})
    require(tile.getpixel((8,8))==(0,255,0,255),"Tileset conversion failed")
    with tempfile.TemporaryDirectory() as tmp:
        root=Path(tmp)
        bmp=io.BytesIO()
        Image.new("RGB",(4,4),(1,2,3)).save(bmp,"BMP")
        jar=root/"Final_Fantasy_Legends.jar"
        with zipfile.ZipFile(jar,"w") as z:
            for name in ("icon_all.bmp","btl_system.bmp"): z.writestr(name,bmp.getvalue())
        picked,data,rejected=select_jar(root,jar_files)
        require(picked==jar and len(data)==2 and not rejected,"Mobile JAR lookup failed")
        require(Image.open(io.BytesIO(data["icon_all.bmp"])).size==(4,4),"JAR BMP decode failed")
        optional_item=PortItem(kind="monster",source={"slot":"Chapter3"},enabled=False)
        active,skipped=choose_recipes([optional_item],{optional_item.id},{"Chapter3":root/"Chapter3.sp"},LEFTOVER_SLOT,{})
        require(len(active)==1 and active[0].enabled and not optional_item.enabled,"Optional recipe was not enabled")
    return {"ok":True,"tests":["canonical FFOracle catalog slots","character conversion and Pillow ImageDraw","monster source and PNG encoding","tileset conversion","Mobile JAR BMP discovery","optional approved recipe selection"]}
