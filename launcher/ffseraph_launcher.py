"""FFSeraph native-game launcher: controller-friendly, asset import, private updates."""
from __future__ import annotations
import json
from pathlib import Path
import queue
import shutil
import subprocess
import sys
import threading
import tkinter as tk
from tkinter import filedialog,messagebox,ttk
import oracle_bridge as bridge
import update_service as updater

ROOT=bridge.installation()
def installed_version():
    try: return str(json.loads((ROOT/"version.json").read_text(encoding="utf-8"))["version"])
    except (OSError,KeyError,ValueError): return "0.1.257"

class Launcher:
    def __init__(self,window):
        self.window=window
        try: preview=json.loads((ROOT/"version.json").read_text(encoding="utf-8")).get("launcher_preview")
        except (OSError,ValueError): preview=None
        window.title("FFSeraph Launcher · "+installed_version()+(f" · Preview {preview}" if preview else ""))
        window.geometry("780x600")
        window.minsize(660,450)
        self.events=queue.Queue()
        self.busy=False
        self.gh=updater.gh(ROOT)
        self.pad=None
        self.status=tk.StringVar(value="Starting...")
        self.optional={}
        self._ui()
        window.bind("<Up>",lambda _:self._focus(-1))
        window.bind("<Down>",lambda _:self._focus(1))
        window.after(80,self._poll)
        window.after(200,self._startup)
        window.after(900,self._updates)
        self._gamepad()

    def _ui(self):
        outer=ttk.Frame(self.window,padding=15)
        outer.pack(fill="both",expand=True)
        ttk.Label(outer,text="FFSeraph",font=("Segoe UI",25,"bold")).pack(anchor="w")
        ttk.Label(outer,text="Play using your own original Android assets and approved Mobile PNG conversions").pack(anchor="w")
        row=ttk.Frame(outer);row.pack(fill="x",pady=12)
        self.play=ttk.Button(row,text="Play FFSeraph",command=self._play)
        self.play.pack(side="left",padx=4)
        ttk.Button(row,text="Import / convert",command=self._import).pack(side="left",padx=4)
        ttk.Button(row,text="Select source files",command=self._choose).pack(side="left",padx=4)
        ttk.Label(outer,text="Android gameplay data is authoritative. In-game F1 switches only approved Mobile PNG graphics.",wraplength=700).pack(anchor="w")
        tabs=ttk.Notebook(outer);tabs.pack(fill="both",expand=True,pady=10)
        recipe=ttk.Frame(tabs,padding=8);tabs.add(recipe,text="Optional approved recipes")
        self.recipes=tk.Listbox(recipe,selectmode=tk.MULTIPLE,exportselection=False)
        self.recipes.pack(fill="both",expand=True)
        ttk.Label(recipe,text="FFOracle enabled recipes apply automatically. Select additional disabled entries only from its approved catalog.",wraplength=680).pack(anchor="w")
        logs=ttk.Frame(tabs,padding=8);tabs.add(logs,text="Activity")
        self.output=tk.Text(logs,height=9,state="disabled",wrap="word");self.output.pack(fill="both",expand=True)
        bottom=ttk.Frame(outer);bottom.pack(fill="x")
        ttk.Button(bottom,text="Sign in to GitHub",command=self._login).pack(side="left",padx=4)
        ttk.Button(bottom,text="Check stable releases",command=self._updates).pack(side="left",padx=4)
        ttk.Label(outer,textvariable=self.status,wraplength=710).pack(anchor="w",pady=12)
        try:
            entries=bridge.approved()
            for item in entries:
                if not item.get("enabled",True):
                    i=self.recipes.size()
                    self.recipes.insert("end",f"{item['id']} | {item['kind']} | {str(item.get('note',''))[:60]}")
                    self.optional[i]=item["id"]
            self._log(f"Loaded {len(entries)} FFOracle approved recipe entries")
        except Exception as error:
            self._log(f"FFOracle is unavailable: {error}")
        self.play.focus_set()

    def _log(self,s):
        self.output.config(state="normal")
        self.output.insert("end",str(s)+"\n")
        self.output.see("end")
        self.output.config(state="disabled")

    def _work(self,title,func):
        if self.busy:return
        self.busy=True
        self.status.set(title)
        def run():
            try:self.events.put(("done",(title,func())))
            except Exception as exc:self.events.put(("error",str(exc)))
        threading.Thread(target=run,daemon=True).start()

    def _poll(self):
        try:
            while True:
                kind,data=self.events.get_nowait()
                if kind=="log":self._log(data)
                if kind=="done":
                    self.busy=False
                    title,value=data
                    self.status.set("Completed: "+title)
                    self._log(f"{title}: {value}")
                    if title=="Checking stable releases":self._offer(value)
                    if title=="Importing FFOracle assets" and isinstance(value,dict) and "mobile" in value:
                        report=value["mobile"]
                        errors=len(report.get("errors",[]))
                        skipped=len(report.get("skipped",[]))
                        self.status.set(f"PNG import: {report.get('written',0)} written, {errors} errors, {skipped} skipped. See reports/mobile-conversion.json.")
                        if errors: messagebox.showwarning("Partial conversion","Some recipes failed. Original scratchpads are retained; see reports/mobile-conversion.json and retry Import / convert.")
                if kind=="error":
                    self.busy=False
                    self.status.set("Operation failed; source files were retained")
                    self._log("ERROR: "+data)
                    messagebox.showerror("FFSeraph",data)
                if kind=="exit":self.window.destroy()
        except queue.Empty:pass
        self._poll_pad()
        self.window.after(80,self._poll)

    def _startup(self):
        obbs,sps=bridge.find_inputs(ROOT)
        jars=bridge.find_jars(ROOT)
        ready=(ROOT/"obb_data"/"field_constant.dat").is_file()
        self.status.set(f"Android data: {'ready' if ready else 'missing'} | Mobile scratchpads: {len(sps)} | JAR candidates: {len(jars)}")
        fresh_obb=any(p.parent==ROOT for p in obbs)
        fresh_sp=any(p.parent==ROOT for p in sps)
        fresh_jar=any(p.parent==ROOT for p in jars)
        if (fresh_obb and not ready) or fresh_sp or (fresh_jar and sps):
            if messagebox.askyesno("FFSeraph",f"Detected original files ({len(obbs)} OBB, {len(sps)} scratchpads, {len(jars)} JAR candidates). Import now?"):
                self._import()

    def _choose(self):
        selected=filedialog.askopenfilenames(title="Add original OBB, SP or JAR files",filetypes=[("Game archives","*.obb *.sp *.jar"),("All","*.*")])
        if not selected:return
        for item in selected:
            src=Path(item);dst=ROOT/src.name
            if src.resolve()==dst.resolve():continue
            if dst.exists() and bridge.digest(src)!=bridge.digest(dst):
                messagebox.showerror("Duplicate name",f"Different file already exists: {src.name}")
                return
            if not dst.exists():shutil.copy2(src,dst)
        self._import()

    def _import(self):
        optional={self.optional[i] for i in self.recipes.curselection()}
        def action():
            obbs,sps=bridge.find_inputs(ROOT)
            outcome={}
            ready=all((ROOT/"obb_data"/n).is_file() for n in bridge.NEEDED)
            if not ready:
                if not obbs:raise RuntimeError("No Android OBB found")
                outcome["obb_files"]=bridge.extract(obbs[-1],ROOT,lambda m:self.events.put(("log",m)))
            else:
                for o in obbs:
                    if o.parent==ROOT:bridge.archive(o,ROOT)
            if sps:
                outcome["mobile"]=bridge.convert(ROOT,optional,lambda m:self.events.put(("log",m)))
            return outcome or "No new files"
        self._work("Importing FFOracle assets",action)

    def _play(self):
        assets=ROOT/"obb_data"
        if not (assets/"field_constant.dat").is_file():
            messagebox.showwarning("Assets missing","Import your original Android OBB first")
            return
        native=ROOT/("FFSeraphGame.exe" if sys.platform=="win32" else "FFSeraphGame")
        windows=ROOT/"FFSeraphGame.exe"
        if native.is_file():
            command=[str(native),str(assets)]
        elif sys.platform!="win32" and windows.is_file():
            # Compatibility distribution: Windows game through system Wine.
            # Keep this explicit; Linux's native playable frontend is future work.
            wine=shutil.which("wine")
            winepath=shutil.which("winepath")
            if not wine or not winepath:
                messagebox.showerror("Wine required","This Linux compatibility build requires Wine and winepath from your package manager.")
                return
            try:
                converted=subprocess.check_output([winepath,"-w",str(assets)],text=True,timeout=15).strip()
            except (OSError,subprocess.SubprocessError) as error:
                messagebox.showerror("Wine path conversion failed",str(error))
                return
            command=[wine,str(windows),converted]
        else:
            messagebox.showerror("Game missing","FFSeraphGame executable not found")
            return
        try:subprocess.Popen(command,cwd=ROOT)
        except OSError as error:messagebox.showerror("Launch error",str(error))

    def _login(self):
        if not self.gh:
            messagebox.showerror("GitHub CLI missing","Install GitHub CLI or use the packaged release that includes gh.exe")
            return
        if updater.authenticated(self.gh):
            messagebox.showinfo("GitHub","Already signed in")
            return
        messagebox.showinfo("GitHub","Complete browser device-code sign-in in the following window.")
        updater.login(self.gh)

    def _updates(self):
        if not self.gh or not updater.authenticated(self.gh):
            self._log("Private release checks require GitHub browser sign-in")
            return
        self._work("Checking stable releases",lambda:updater.latest(self.gh,installed_version()))

    def _offer(self,release):
        if not release:
            self._log("Already using newest stable release")
            return
        tag=release["tagName"]
        if not messagebox.askyesno("Update available",f"Install FFSeraph {tag}?"):
            return
        def action():
            archive=updater.download(self.gh,tag)
            updater.begin_update(ROOT,archive)
            self.events.put(("exit",None))
            return "Update staged"
        self._work("Downloading "+tag,action)

    def _focus(self,direction):
        self.window.event_generate("<Tab>" if direction>0 else "<Shift-Tab>")
        return "break"

    def _gamepad(self):
        try:
            import pygame
            pygame.display.init()
            pygame.joystick.init()
            if pygame.joystick.get_count():
                self.pad=pygame.joystick.Joystick(0)
                self.pad.init()
                self._log("Controller: D-pad navigates, A selects, B returns")
        except Exception as exc:self._log(f"Controller unavailable: {exc}")

    def _poll_pad(self):
        if not self.pad:return
        try:
            import pygame
            for event in pygame.event.get():
                if event.type==pygame.JOYHATMOTION and event.value[1]:
                    self._focus(-1 if event.value[1]>0 else 1)
                if event.type==pygame.JOYBUTTONDOWN:
                    if event.button==0:
                        focused=self.window.focus_get()
                        if hasattr(focused,"invoke"):focused.invoke()
                        elif focused==self.recipes:
                            idx=self.recipes.index(tk.ACTIVE)
                            if idx in self.recipes.curselection():self.recipes.selection_clear(idx)
                            else:self.recipes.selection_set(idx)
                    elif event.button==1:self.play.focus_set()
        except Exception as exc:self._log(f"Gamepad disconnected: {exc}");self.pad=None

def main():
    if len(sys.argv)==3 and sys.argv[1]=="--self-test":
        import traceback
        try: report=bridge.self_test()
        except Exception:
            report={"ok":False,"error":traceback.format_exc()}
        Path(sys.argv[2]).write_text(json.dumps(report,indent=2),encoding="utf-8")
        raise SystemExit(0 if report["ok"] else 1)
    if len(sys.argv)==5 and sys.argv[1]=="--apply-update":
        updater.replace_after_exit(Path(sys.argv[2]),Path(sys.argv[3]),int(sys.argv[4]))
        return
    root=tk.Tk()
    Launcher(root)
    root.mainloop()

if __name__=="__main__":main()
