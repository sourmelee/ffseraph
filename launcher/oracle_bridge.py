"""FFOracle-backed PNG-only asset import. Original game data is never patched."""
from __future__ import annotations
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import sys
import tempfile
import uuid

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

def label(path):
    stem = re.sub(r"-[0-9a-f]{12}$", "", Path(path).stem, flags=re.I)
    m = re.fullmatch(r"Chapter\s*(\d+)", stem, flags=re.I)
    return "Chapter " + str(int(m.group(1))) if m else stem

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
    slots={}
    for p in sps:
        key=label(p)
        if key not in slots or (p.parent==root and slots[key].parent!=root):
            slots[key]=p
        elif p.parent==slots[key].parent and digest(slots[key])!=digest(p):
            raise ValueError(f"Conflicting scratchpads for {key}")
    obb=next((p for p in obbs if p.parent==root/"raw_data"),obbs[0] if obbs else None)
    android=AndroidBase.from_obb(obb,proper_dir=root/"obb_data") if obb else AndroidBase.from_folders(None,root/"obb_data")
    source_files=android.raw if android.raw is not None else android.proper
    source=MobileSources.from_paths({k:str(p) for k,p in slots.items()},source_files,jar_files())
    catalog=load_portset(base/"data"/"approved_ports.json")
    optional=set(optional or [])
    skipped=[]
    active=[]
    for item in catalog.items:
        if not item.enabled and item.id not in optional: continue
        if item.target.get("mode","replace")!="replace":
            skipped.append(f"{item.id}: requires gameplay rewiring")
            continue
        slot=item.source.get("slot")
        if slot and slot!=LEFTOVER_SLOT and slot not in slots:
            skipped.append(f"{item.id}: unavailable {slot}")
            continue
        active.append(item)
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
    if not result.errors:
        for p in sps:
            if p.parent==root: archived.append(str(archive(p,root)))
    report={"written":len(images),"errors":result.errors,"warnings":result.warnings,
            "skipped":skipped,"archived":archived}
    (root/"reports").mkdir(exist_ok=True)
    (root/"reports"/"mobile-conversion.json").write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding="utf-8")
    log(f"Converted {len(images)} approved PNGs; FFOracle errors: {len(result.errors)}")
    return report
