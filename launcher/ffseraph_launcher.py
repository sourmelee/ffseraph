"""Portable desktop launcher for FFSeraph."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import os
import subprocess
import sys

from profile_store import REPO, artwork_path, changed_artwork, installation, profile_path, read_profile, ready


PROFILES = {"android": "Android", "mobile": "Mobile", "hybrid": "Android with Mobile artwork"}


def existing_game_data(workspace):
    setting = workspace / "game-data.json"
    return Path(json.loads(setting.read_text(encoding="utf-8"))["folder"]) if setting.is_file() else None


def select_game_data(workspace, folder):
    path = Path(folder).resolve()
    if folder != "imported" and not ready(path):
        raise ValueError("Choose an extracted Android game-data directory.")
    workspace.mkdir(parents=True, exist_ok=True)
    setting = workspace / "game-data.json"
    if folder == "imported":
        setting.unlink(missing_ok=True)
    else:
        temp = setting.with_suffix(".tmp")
        temp.write_text(json.dumps({"folder": str(path)}), encoding="utf-8")
        temp.replace(setting)


def game_root(workspace, mode, install=REPO):
    profile = read_profile(workspace)
    packaged_base = install / "obb_data"
    if mode == "mobile":
        root = install.parent / "Android" / "proper_obb_mobile"
    else:
        root = existing_game_data(workspace)
        if root is None and profile:
            root = profile_path(workspace, profile["android"])
        elif root is None:
            root = packaged_base
            if not ready(root) and not getattr(sys, "frozen", False):
                root = REPO.parent / "Android" / "proper_obb"
    if not ready(root):
        raise ValueError("Import your Android OBB before playing." if mode == "android" else
                         f"{PROFILES[mode]} game files are missing at {root}")
    return root


def start_game(workspace, mode, executable, install, args=()):
    if not executable.is_file():
        raise ValueError(f"Game executable is missing at {executable}")
    profile = read_profile(workspace)
    overlay = artwork_path(workspace, profile) if mode != "mobile" else None
    corrupt = changed_artwork(overlay, profile["assets"]) if overlay else None
    if mode == "hybrid" and (overlay is None or corrupt):
        raise ValueError(f"Artwork changed since import: {corrupt}. Import the original files again."
                         if corrupt else "Import Mobile scratchpads first.")
    art_args = ["--artwork-overlay", str(overlay), "--mobile-art", str(int(mode == "hybrid"))] if overlay and not corrupt else []
    return subprocess.Popen([str(executable), str(game_root(workspace, mode, install)), *art_args, *args], cwd=install,
                            creationflags=0 if args else getattr(subprocess, "CREATE_NO_WINDOW", 0))


def convert_command(install, workspace, action, folder=None, recipes=None):
    if getattr(sys, "frozen", False):
        executable = install / "FFOracleConverter.exe"
        if not executable.is_file():
            raise ValueError("FFOracleConverter.exe is missing. Keep it beside the launcher.")
        command = [str(executable)]
    else:
        command = [sys.executable, str(REPO / "launcher" / "asset_converter.py")]
    command.extend(("--install", str(install), "--workspace", str(workspace)))
    if folder is not None:
        command.extend(("--folder", str(folder)))
    if recipes is not None:
        for recipe in recipes or [""]:
            command.extend(("--recipe", recipe))
    command.append(action)
    result = subprocess.run(command, cwd=install, capture_output=True, text=True, encoding="utf-8", errors="replace",
                            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    if result.returncode:
        raise ValueError(result.stderr.strip() or "The asset converter did not complete the operation.")
    return json.loads(result.stdout)


def controller_reader():
    if sys.platform != "win32":
        return None
    import ctypes
    from ctypes import wintypes

    class State(ctypes.Structure):
        _fields_ = [("packet", wintypes.DWORD), ("buttons", wintypes.WORD),
                    ("triggers", ctypes.c_ubyte * 2), ("sticks", ctypes.c_short * 4)]

    try:
        get_state = ctypes.WinDLL("xinput9_1_0.dll").XInputGetState
    except (OSError, AttributeError):
        return None
    get_state.argtypes = [wintypes.DWORD, ctypes.POINTER(State)]
    get_state.restype = wintypes.DWORD
    state = State()
    return lambda: state.buttons if get_state(0, ctypes.byref(state)) == 0 else 0


def gui(install, workspace, executable, smoke=None):
    from concurrent.futures import ThreadPoolExecutor
    import tkinter as tk
    from tkinter import filedialog, messagebox, ttk

    window = tk.Tk()
    if smoke:
        window.withdraw()
    window.title("FFSeraph Launcher")
    window.minsize(565, 280)
    pane = ttk.Frame(window, padding=22)
    pane.pack(fill="both", expand=True)
    status = tk.StringVar(value="Looking for game files…")
    details = tk.StringVar()
    profile = read_profile(workspace)
    use_mobile = tk.BooleanVar(value=bool(artwork_path(workspace, profile)))
    folder = None
    selection = {}
    recipes = None
    with ThreadPoolExecutor(max_workers=1) as worker:
        pending = None

        ttk.Label(pane, text="FFSeraph", font=("Segoe UI", 24, "bold")).pack(anchor="w")
        ttk.Label(pane, textvariable=status, wraplength=515).pack(anchor="w", pady=(14, 0))
        ttk.Label(pane, textvariable=details, wraplength=515).pack(anchor="w", pady=(6, 12))
        mobile = ttk.Checkbutton(pane, text="Use Mobile artwork", variable=use_mobile)
        mobile.pack(anchor="w")
        actions = ttk.Frame(pane)
        actions.pack(fill="x", pady=(13, 0))

        def play():
            try:
                mode = "hybrid" if use_mobile.get() else "android"
                start_game(workspace, mode, executable, install)
            except (OSError, ValueError) as error:
                messagebox.showerror("Cannot play", str(error))

        def update():
            profile = read_profile(workspace)
            has_artwork = bool(artwork_path(workspace, profile))
            mobile.state(["!disabled" if has_artwork else "disabled"])
            if not has_artwork:
                use_mobile.set(False)
            try:
                game_root(workspace, "android", install)
                available = True
            except ValueError:
                available = False
            play_button.state(["!disabled" if available else "disabled"])
            import_button.state(["!disabled" if selection.get("obb") else "disabled"])
            folder_button.state(["!disabled"])
            extras.state(["!disabled" if selection.get("optional") else "disabled"])

        def complete(action):
            nonlocal pending, selection
            if not pending.done():
                window.after(60, complete, action)
                return
            try:
                result = pending.result()
            except (OSError, ValueError) as error:
                status.set(str(error))
                if action == "scan":
                    selection = {}
                result = None
            finally:
                pending = None
                update()
            if result is not None and action == "scan":
                selection = result
                obb = Path(selection["obb"]).name if selection["obb"] else "No OBB found"
                count = len(selection["chapters"])
                status.set(f"{obb} · {count} Mobile scratchpad{'s' if count != 1 else ''} found")
                keys = list(selection["chapters"])
                unknown = selection["ignored_scratchpads"]
                details.set(", ".join(keys) + (f"\nUnrecognized scratchpads: {', '.join(unknown)}" if unknown else ""))
                if not selection["obb"]:
                    details.set("Place your Android OBB and Mobile .sp files beside FFSeraphLauncher.exe, "
                                "or choose the folder that contains them.")
                update()
            elif result is not None:
                count = result["png_count"]
                use_mobile.set(count > 0)
                status.set(f"Import complete · {count} Mobile artwork files")
                remaining = result["skipped"] + result["excluded"]
                details.set(f"{remaining} items use their Android artwork. See launcher-data/active.json."
                            if remaining else "")
            if smoke:
                smoke.write_text(json.dumps({"scan": result, "title": window.title(),
                                             "buttons": [button.cget("text") for button in buttons]}),
                                 encoding="utf-8")
                window.destroy()

        def work(action):
            nonlocal pending
            if pending is not None:
                return
            status.set("Importing game files…" if action == "import" else "Looking for game files…")
            details.set("")
            for button in buttons:
                button.state(["disabled"])
            pending = worker.submit(convert_command, install, workspace, action, folder, recipes)
            window.after(60, complete, action)

        def choose_folder():
            nonlocal folder
            chosen = filedialog.askdirectory(initialdir=folder or install)
            if chosen:
                if ready(Path(chosen)):
                    select_game_data(workspace, chosen)
                    details.set(f"Play uses existing game data in {chosen}")
                    update()
                    return
                folder = Path(chosen)
            work("scan")

        def optional_art():
            popup = tk.Toplevel(window)
            popup.title("Optional artwork")
            popup.transient(window)
            popup.grab_set()
            choices = tk.Listbox(popup, selectmode="multiple", width=48, height=12, exportselection=False)
            choices.pack(fill="both", expand=True, padx=10, pady=10)
            enabled = selection["enabled"] if recipes is None else recipes
            items = selection["optional"]
            for index, (key, kind) in enumerate(items):
                choices.insert("end", f"{key} ({kind})")
                if key in enabled:
                    choices.selection_set(index)

            def save():
                nonlocal recipes
                recipes = [items[index][0] for index in choices.curselection()]
                popup.destroy()

            ttk.Button(popup, text="Apply", command=save).pack(pady=(0, 10))
            choices.focus_set()

        play_button = ttk.Button(actions, text="Play", command=play)
        import_button = ttk.Button(actions, text="Import found files", command=lambda: work("import"))
        folder_button = ttk.Button(actions, text="Choose folder…", command=choose_folder)
        extras = ttk.Button(actions, text="Optional artwork…", command=optional_art)
        buttons = [play_button, import_button, folder_button, extras]
        for button in buttons:
            button.pack(side="left", padx=(0, 5))

        def close():
            if pending is None:
                window.destroy()
            else:
                status.set("Wait for the current operation to finish.")

        def navigate(widget, previous):
            (widget.tk_focusPrev() if previous else widget.tk_focusNext()).focus_set()
            return "break"

        def arrow(event, previous):
            if not isinstance(event.widget, tk.Listbox):
                return navigate(event.widget, previous)

        read_pad = controller_reader()
        last_buttons = 0

        def controller_tick():
            nonlocal last_buttons
            buttons_now = read_pad()
            edge = buttons_now & ~last_buttons
            last_buttons = buttons_now
            focused = window.focus_get()
            if focused is not None:
                if edge & 0x0F:
                    if isinstance(focused, tk.Listbox) and edge & 0x03:
                        focused.event_generate("<Up>" if edge & 1 else "<Down>")
                    else:
                        navigate(focused, bool(edge & 0x05))
                elif edge & 0x1000:
                    if isinstance(focused, tk.Listbox):
                        focused.event_generate("<space>")
                    elif hasattr(focused, "invoke"):
                        focused.invoke()
            window.after(60, controller_tick)

        window.protocol("WM_DELETE_WINDOW", close)
        window.bind("<Return>", lambda event: event.widget.invoke() if hasattr(event.widget, "invoke") else None)
        window.bind("<Up>", lambda event: arrow(event, True))
        window.bind("<Down>", lambda event: arrow(event, False))
        if read_pad and not smoke:
            window.after(60, controller_tick)
        window.after(1, work, "scan")
        window.mainloop()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    install = installation()
    default_game = (install / "FFSeraphGame.exe" if getattr(sys, "frozen", False) else
                    REPO / "build" / "Release" / "ffseraph_narration.exe")
    parser.add_argument("--workspace", type=Path, default=install / "launcher-data")
    parser.add_argument("--game", type=Path, default=default_game)
    parser.add_argument("--use-game-data", metavar="FOLDER", help="Remember an extracted game-data folder, or use 'imported'")
    parser.add_argument("--smoke-report", type=Path, help=argparse.SUPPRESS)
    actions = parser.add_subparsers(dest="action")
    launch = actions.add_parser("play")
    launch.add_argument("profile", choices=PROFILES)
    launch.add_argument("game_args", nargs=argparse.REMAINDER)
    args = parser.parse_args(argv)
    try:
        if args.use_game_data:
            select_game_data(args.workspace, args.use_game_data)
        if args.action == "play":
            game_args = args.game_args[1:] if args.game_args[:1] == ["--"] else args.game_args
            return start_game(args.workspace, args.profile, args.game.resolve(), install, game_args).wait()
        gui(install, args.workspace, args.game.resolve(), args.smoke_report)
    except (OSError, ValueError) as error:
        if getattr(sys, "frozen", False):
            from tkinter import messagebox
            messagebox.showerror("FFSeraph Launcher", str(error))
        else:
            print(f"FFSeraph Launcher: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
