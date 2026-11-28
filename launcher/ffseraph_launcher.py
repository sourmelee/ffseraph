"""Start the current FFSeraph build and manage optional artwork imports."""
from __future__ import annotations

import argparse
from pathlib import Path
import os
import subprocess
import sys

from asset_import import (REPO, catalog_choices, changed_artwork, import_profile,
                          profile_path, read_profile, ready)


PROFILES = {"android": "Android", "mobile": "Mobile", "hybrid": "Android with Mobile artwork"}


def game_root(workspace, mode):
    if mode == "mobile":
        root = REPO.parent / "Android" / "proper_obb_mobile"
    else:
        profile = read_profile(workspace)
        if mode == "android":
            root = (profile_path(workspace, profile["android"]) if profile else
                    REPO.parent / "Android" / "proper_obb")
        else:
            if not profile or not profile["hybrid"]:
                raise ValueError("Import Mobile scratchpads to create the hybrid artwork profile")
            root = profile_path(workspace, profile["hybrid"])
            changed = changed_artwork(root, profile["assets"])
            if changed is not None:
                raise ValueError(f"Artwork changed since import: {changed}. Import the same sources again to repair it.")
    if not ready(root):
        raise ValueError(f"{PROFILES[mode]} game files are missing at {root}")
    return root


def start_game(workspace, mode, executable, args=()):
    if not executable.is_file():
        raise ValueError(f"Build FFSeraph before playing. Game executable is missing at {executable}")
    return subprocess.Popen([str(executable), str(game_root(workspace, mode)), *args], cwd=REPO)


def chapter_args(values):
    chapters = {}
    for value in values:
        slot, sep, path = value.partition("=")
        if not sep or not slot or not path or slot in chapters:
            raise ValueError(f"Use one --chapter SLOT=PATH for each distinct chapter slot: {value}")
        chapters[slot] = path
    return chapters


def gui(workspace, oracle, executable):
    import queue
    import threading
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    profile = read_profile(workspace)
    inputs = profile["inputs"] if profile else {"obb": None, "chapters": {}, "jar": None, "optional": []}
    try:
        slots, recipes = catalog_choices(oracle)
        catalog_error = ""
    except (ValueError, OSError) as error:
        slots, recipes, catalog_error = [], [], str(error)
    window = tk.Tk()
    window.title("FFSeraph Launcher")
    window.minsize(690, 480)
    pane = ttk.Frame(window, padding=16)
    pane.pack(fill="both", expand=True)
    mode = tk.StringVar(value="android")
    status = tk.StringVar(value=catalog_error or "Choose a profile to play or select files to import.")
    ttk.Label(pane, text="Game profile").pack(anchor="w")
    profiles = ttk.Frame(pane)
    profiles.pack(fill="x")
    for key, label in PROFILES.items():
        ttk.Radiobutton(profiles, text=label, value=key, variable=mode).pack(side="left", padx=(0, 10))

    def play():
        try:
            start_game(workspace, mode.get(), executable)
            status.set(f"Started {PROFILES[mode.get()]}.")
        except (ValueError, OSError) as error:
            messagebox.showerror("Cannot start game", str(error))

    ttk.Button(profiles, text="Play", command=play).pack(side="right")
    tabs = ttk.Notebook(pane)
    tabs.pack(fill="both", expand=True, pady=12)
    source_tab = ttk.Frame(tabs, padding=10)
    optional_tab = ttk.Frame(tabs, padding=10)
    tabs.add(source_tab, text="Import sources")
    tabs.add(optional_tab, text="Optional artwork")
    source_tab.columnconfigure(1, weight=1)
    source_values = {}
    entries = [("obb", "Android OBB", ".obb", inputs["obb"])]
    entries.extend((slot, slot, ".sp", inputs["chapters"].get(slot)) for slot in slots
                   if slot != "Android leftovers")
    entries.append(("jar", "Mobile JAR (optional)", ".jar", inputs["jar"]))
    for row, (key, label, suffix, saved) in enumerate(entries):
        value = tk.StringVar(value=saved["path"] if saved else "")
        source_values[key] = value
        ttk.Label(source_tab, text=label).grid(row=row, column=0, sticky="w", pady=3)
        ttk.Entry(source_tab, textvariable=value).grid(row=row, column=1, sticky="ew", padx=8)

        def choose(variable=value, ext=suffix):
            path = filedialog.askopenfilename(filetypes=[(f"{ext[1:].upper()} files", f"*{ext}")])
            if path:
                variable.set(path)

        ttk.Button(source_tab, text="Browse", command=choose).grid(row=row, column=2)
    ttk.Label(optional_tab, text="Select additional recipes from FFOracle's approved catalog.").pack(anchor="w")
    scroll = ttk.Scrollbar(optional_tab, orient="vertical")
    recipe_list = tk.Listbox(optional_tab, selectmode="multiple", exportselection=False, yscrollcommand=scroll.set)
    scroll.config(command=recipe_list.yview)
    scroll.pack(side="right", fill="y")
    recipe_list.pack(fill="both", expand=True)
    for index, (recipe, kind) in enumerate(recipes):
        recipe_list.insert("end", f"{recipe} ({kind})")
        if recipe in inputs["optional"]:
            recipe_list.selection_set(index)
    ttk.Label(pane, textvariable=status, wraplength=650, justify="left").pack(anchor="w")
    events = queue.Queue()
    busy = False

    def begin():
        nonlocal busy
        obb = source_values["obb"].get()
        if not obb:
            status.set("Select an Android OBB.")
            return
        chapters = {slot: value.get() for slot, value in source_values.items()
                    if slot not in ("obb", "jar") and value.get()}
        jar = source_values["jar"].get()
        extras = [recipes[index][0] for index in recipe_list.curselection()]
        busy = True
        import_button.state(["disabled"])
        status.set("Preparing the import…")

        def work():
            try:
                result = import_profile(workspace, oracle, obb, chapters, jar, extras,
                                        log=lambda text: events.put(("status", text)))
                message = f"Profile ready. {len(result['assets'])} Mobile PNGs available."
                if result["excluded"] or result["skipped"]:
                    message += " See active.json in the launcher workspace for excluded and skipped artwork."
                events.put(("done", message))
            except Exception as error:
                events.put(("error", str(error)))

        threading.Thread(target=work, daemon=True).start()

    def poll():
        nonlocal busy
        while not events.empty():
            kind, text = events.get_nowait()
            status.set(text)
            if kind != "status":
                busy = False
                import_button.state(["!disabled"])
                if kind == "error":
                    messagebox.showerror("Import stopped", text)
        window.after(100, poll)

    def close():
        if busy:
            status.set("Wait for the current import to finish before closing the launcher.")
        else:
            window.destroy()

    import_button = ttk.Button(pane, text="Import selected files", command=begin)
    import_button.pack(anchor="w", pady=(8, 0))
    if catalog_error:
        import_button.state(["disabled"])
    window.protocol("WM_DELETE_WINDOW", close)
    window.after(100, poll)
    window.mainloop()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--workspace", type=Path, default=REPO / "launcher-data")
    parser.add_argument("--oracle", type=Path, default=Path(os.environ.get("FFSERAPH_ORACLE_DIR", REPO.parent / "Python")))
    parser.add_argument("--game", type=Path, default=REPO / "build" / "Release" / "ffseraph_narration.exe")
    commands = parser.add_subparsers(dest="command")
    importing = commands.add_parser("import", help="Build or refresh the active local asset profile")
    importing.add_argument("--obb")
    importing.add_argument("--chapter", action="append", default=[], metavar="SLOT=PATH")
    importing.add_argument("--jar")
    importing.add_argument("--recipe", action="append", default=[])
    importing.add_argument("--rebuild", action="store_true")
    importing.add_argument("--repeat", action="store_true", help="Reuse the saved input selection")
    launch = commands.add_parser("play", help="Start a game using the selected asset profile")
    launch.add_argument("profile", choices=PROFILES)
    launch.add_argument("game_args", nargs=argparse.REMAINDER)
    args = parser.parse_args(argv)
    args.workspace = args.workspace.resolve()
    try:
        if args.command == "import":
            if args.repeat:
                if args.obb or args.chapter or args.jar or args.recipe:
                    raise ValueError("--repeat takes its inputs from the active profile")
                profile = read_profile(args.workspace)
                if not profile:
                    raise ValueError("There is no saved selection to repeat")
                inputs = profile["inputs"]
                args.obb = inputs["obb"]["path"]
                chapters = {slot: info["path"] for slot, info in inputs["chapters"].items()}
                args.jar = inputs["jar"]["path"] if inputs["jar"] else None
                args.recipe = inputs["optional"]
            else:
                chapters = chapter_args(args.chapter)
            if not args.obb:
                raise ValueError("Select an Android OBB with --obb")
            import_profile(args.workspace, args.oracle, args.obb, chapters, args.jar, args.recipe, args.rebuild)
        elif args.command == "play":
            game_args = args.game_args[1:] if args.game_args[:1] == ["--"] else args.game_args
            return start_game(args.workspace, args.profile, args.game.resolve(), game_args).wait()
        else:
            gui(args.workspace, args.oracle, args.game.resolve())
    except (ValueError, OSError) as error:
        print(f"FFSeraph Launcher: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
