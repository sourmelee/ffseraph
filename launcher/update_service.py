"""Authenticated private GitHub Releases via browser-based GitHub CLI OAuth."""
from __future__ import annotations
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time
import zipfile

REPO="sourmelee/ffseraph"

def gh(root):
    exe=root/("gh.exe" if sys.platform=="win32" else "gh")
    return str(exe) if exe.is_file() else shutil.which("gh")

def command(exe,args,timeout=30):
    return subprocess.run([exe,*args],capture_output=True,text=True,encoding="utf-8",
                          errors="replace",timeout=timeout)

def authenticated(exe):
    return command(exe,["auth","status"]).returncode==0

def login(exe):
    return subprocess.Popen([exe,"auth","login","--web","--hostname","github.com","--scopes","repo"],
                            creationflags=getattr(subprocess,"CREATE_NEW_CONSOLE",0))

def version(s):
    m=re.fullmatch(r"v?(\d+)\.(\d+)\.(\d+)",s)
    return tuple(map(int,m.groups())) if m else ()

def latest(exe,current):
    res=command(exe,["release","list","-R",REPO,"--limit","30","--json","tagName,isPrerelease,isDraft"])
    if res.returncode: raise RuntimeError(res.stderr.strip() or "GitHub private release lookup failed")
    stable=[r for r in json.loads(res.stdout) if not r.get("isDraft") and not r.get("isPrerelease")
            and version(r.get("tagName",""))]
    if not stable: return None
    newest=max(stable,key=lambda r:version(r["tagName"]))
    return newest if version(newest["tagName"])>version(current) else None

def download(exe,tag):
    folder=Path(tempfile.mkdtemp(prefix="ffseraph-download-"))
    name="FFSeraph-Windows-x64.zip" if sys.platform=="win32" else "FFSeraph-Linux-x64.zip"
    res=command(exe,["release","download",tag,"-R",REPO,"--pattern",name,"--dir",str(folder)],timeout=600)
    path=folder/name
    if res.returncode or not zipfile.is_zipfile(path):
        raise RuntimeError(res.stderr.strip() or "Missing/invalid stable release archive")
    return path

def replace_after_exit(root,archive,parent_pid):
    """Self-updater runs as a disposable copy of the launcher, not the locked original."""
    if os.name=="nt":
        import ctypes
        h=ctypes.windll.kernel32.OpenProcess(0x00100000,False,parent_pid)
        if h:
            ctypes.windll.kernel32.WaitForSingleObject(h,120000)
            ctypes.windll.kernel32.CloseHandle(h)
    else:
        for _ in range(120):
            try: os.kill(parent_pid,0)
            except ProcessLookupError: break
            time.sleep(1)
    allowed={"FFSeraphLauncher.exe","FFSeraphGame.exe","gh.exe","version.json",
             "FFSeraphLauncher","FFSeraphGame","gh","launch-ffseraph.sh","LINUX_README.txt"}
    stage=Path(tempfile.mkdtemp(prefix="ffseraph-payload-"))
    try:
        with zipfile.ZipFile(archive) as z:
            for info in z.infolist():
                if info.is_dir(): continue
                p=Path(info.filename)
                if ("\\" in info.filename or info.filename.startswith("/")
                    or (len(p.parts)!=1 or p.name not in allowed)
                       and not (len(p.parts)==2 and p.parts[0]=="LICENSES")
                    or (info.external_attr>>16)&0o170000==0o120000):
                    raise ValueError("Unsafe update content")
                dest=stage/p
                dest.parent.mkdir(exist_ok=True,parents=True)
                dest.write_bytes(z.read(info))
                if os.name!="nt" and p.name in {"FFSeraphLauncher","FFSeraphGame","gh","launch-ffseraph.sh"}:
                    dest.chmod(0o755)
        if not (stage/"version.json").is_file() or not (stage/("FFSeraphLauncher.exe" if os.name=="nt" else "FFSeraphLauncher")).is_file():
            raise RuntimeError("Incomplete update package")
        changes=[]
        try:
            for file in stage.rglob("*"):
                if not file.is_file(): continue
                target=root/file.relative_to(stage)
                target.parent.mkdir(exist_ok=True,parents=True)
                backup=target.with_name(target.name+".update-backup")
                if backup.exists(): backup.unlink()
                existed=target.exists()
                if existed: os.replace(target,backup)
                try: os.replace(file,target)
                except Exception:
                    if existed: os.replace(backup,target)
                    raise
                changes.append((target,backup,existed))
        except Exception:
            for target,backup,existed in reversed(changes):
                target.unlink(missing_ok=True)
                if existed: os.replace(backup,target)
            raise
        for _,backup,_ in changes: backup.unlink(missing_ok=True)
    finally:
        shutil.rmtree(stage,ignore_errors=True)
    exe=root/("FFSeraphLauncher.exe" if os.name=="nt" else "FFSeraphLauncher")
    subprocess.Popen([str(exe)],cwd=root)

def begin_update(root,archive):
    if not getattr(sys,"frozen",False):
        raise RuntimeError("Self-updates are enabled only in the packaged launcher")
    helper=Path(tempfile.mkdtemp(prefix="ffseraph-updater-"))/Path(sys.executable).name
    shutil.copy2(sys.executable,helper)
    subprocess.Popen([str(helper),"--apply-update",str(root),str(archive),str(os.getpid())],cwd=root)
