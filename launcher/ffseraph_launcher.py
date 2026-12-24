"""Portable desktop launcher for FFSeraph."""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import subprocess
import sys

from profile_store import (MUSIC_LOOPS, REPO, artwork_path, installation,
                           profile_path, read_profile, ready, user_data, verify_artwork)


PROFILES = {"android": "Android", "mobile": "Mobile", "hybrid": "Android with Mobile artwork"}
LAUNCHER_OPTIONS = "launcher-options.json"


def launcher_options(workspace):
    """Checkbox states kept between launcher sessions."""
    try:
        stored = json.loads((workspace / LAUNCHER_OPTIONS).read_text(encoding="utf-8"))
    except (OSError, ValueError):
        stored = {}
    defaults = {"start_mobile": False, "review_drafts": False, "export_mobile": True, "phone_style": True}
    return {key: bool(stored.get(key, value)) for key, value in defaults.items()}


def save_launcher_options(workspace, options):
    workspace.mkdir(parents=True, exist_ok=True)
    temp = workspace / (LAUNCHER_OPTIONS + ".tmp")
    temp.write_text(json.dumps(options, sort_keys=True), encoding="utf-8")
    temp.replace(workspace / LAUNCHER_OPTIONS)


def review_drafts(optional):
    """Recipe IDs of the review drafts the converter offers (scan result)."""
    return sorted(recipe for recipe, kind in optional or () if str(kind).startswith("review draft"))


def existing_game_data(workspace):
    setting = workspace / "game-data.json"
    return json.loads(setting.read_text(encoding="utf-8"))["folder"] if setting.is_file() else None


def select_game_data(workspace, folder):
    if folder not in ("auto", "imported"):
        path = Path(folder).resolve()
        if not ready(path):
            raise ValueError("Choose an extracted Android game-data directory.")
        folder = str(path)
    workspace.mkdir(parents=True, exist_ok=True)
    setting = workspace / "game-data.json"
    if folder == "auto":
        setting.unlink(missing_ok=True)
    else:
        temp = setting.with_suffix(".tmp")
        temp.write_text(json.dumps({"folder": folder}), encoding="utf-8")
        temp.replace(setting)


def game_root(workspace, mode, install=REPO, *, profile=None):
    if mode == "mobile":
        root = install.parent / "Android" / "proper_obb_mobile"
    else:
        choice = existing_game_data(workspace)
        if choice and choice != "imported":
            root = Path(choice)
        else:
            if profile is None:
                profile = read_profile(workspace)
            packaged = install / "obb_data"
            root = profile_path(workspace, profile["android"]) if profile else packaged
            if choice is None and not ready(root):
                if ready(packaged):
                    root = packaged
                elif not getattr(sys, "frozen", False):
                    root = REPO.parent / "Android" / "proper_obb"
    if not ready(root):
        raise ValueError("Import your Android OBB before playing." if mode == "android" else
                         f"{PROFILES[mode]} game files are missing at {root}")
    return root


def launch_profile(workspace, mode, install, *, force=False):
    profile = read_profile(workspace)
    root = game_root(workspace, mode, install, profile=profile)
    overlay = artwork_path(workspace, profile) if mode != "mobile" else None
    if overlay is None:
        return root, None, "No Mobile artwork imported."
    try:
        if warning := verify_artwork(workspace, profile, root, overlay, force=force):
            return root, None, warning
    except OSError as error:
        return root, None, f"Could not verify Mobile artwork: {error}"
    return root, overlay, f"Mobile artwork verified for this folder ({len(profile['assets'])} textures)."


def start_game(workspace, mode, executable, install, args=(), *, prepared=None):
    if not executable.is_file():
        raise ValueError(f"Game executable is missing at {executable}")
    root, overlay, notice = prepared or launch_profile(workspace, mode, install)
    if mode == "hybrid" and overlay is None:
        raise ValueError(notice)
    # The game offers the Mobile categories in Options > Graphics. "hybrid"
    # starts this run with every category on.
    art_args = ["--artwork-overlay", str(overlay), "--mobile-art", str(int(mode == "hybrid"))] if overlay else []
    # The game keeps saves in saves/ under its working folder.
    return subprocess.Popen([str(executable), str(root), *art_args, *args], cwd=user_data(),
                            creationflags=0 if args else getattr(subprocess, "CREATE_NO_WINDOW", 0))


def check_save_data(executable, root, save):
    result = subprocess.run([str(executable), "--check-native-save-data", str(root), str(save)],
                            capture_output=True, text=True, encoding="utf-8", errors="replace",
                            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    if result.returncode:
        raise ValueError(result.stderr.strip() or "The game could not check this save.")
    return json.loads(result.stdout)


DEVICE_PACKAGE = "FFSeraph-data"
DEVICE_README = """FFSeraph game data package
==========================

This folder holds the game data your launcher prepared, for a device that
runs FFSeraph without the launcher (handhelds, consoles, Android).

1. Copy the whole FFSeraph-data folder to the device. Keep game/,
   ffseraph-data.txt and ffseraph-music-loops.txt (when present) together.
2. Put it where that device's FFSeraph build looks for game data; its own
   instructions name the place.
3. Start FFSeraph. It checks every file against ffseraph-data.txt and names
   anything missing or incomplete before you play.

Saves made with this data work on every platform that uses the same data.
The package holds your own game files: keep it for your own devices.

When the export includes Mobile assets, they are in mobile/. Choose which
kinds replace the Android textures in the game under Options > Graphics.
"""


def export_device_package(executable, root, destination, mobile=None):
    """Copy the selected game data (and Mobile assets) into destination/FFSeraph-data for a device."""
    destination = Path(destination)
    package = destination / DEVICE_PACKAGE
    if package.exists() and any(package.iterdir()):
        raise ValueError(f"{package} is not empty. Choose another folder or remove it first.")
    extra = [str(mobile)] if mobile else []
    result = subprocess.run([str(executable), "--export-game-data", str(root), str(package), *extra],
                            capture_output=True, text=True, encoding="utf-8", errors="replace",
                            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    if result.returncode:
        raise ValueError(result.stderr.strip() or "The game could not export this data.")
    report = json.loads(result.stdout)
    (package / "README-DEVICE.txt").write_text(DEVICE_README, encoding="utf-8")
    report["package"] = str(package)
    return report


def convert_command(install, workspace, action, folder=None, recipes=None, style=None):
    if getattr(sys, "frozen", False):
        executable = installation() / ("FFOracleConverter.exe" if sys.platform == "win32" else "FFOracleConverter")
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
    if style is not None:
        command.extend(("--style", "on" if style else "off"))
    command.append(action)
    result = subprocess.run(command, cwd=install, capture_output=True, text=True, encoding="utf-8", errors="replace",
                            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))
    if result.returncode:
        raise ValueError(result.stderr.strip() or "The asset converter did not complete the operation.")
    return json.loads(result.stdout)


def import_files(install, workspace, folder=None, drafts=False, style=True):
    """Import found files. With drafts, also convert every review draft the catalog offers. With style, draw
    what no scratchpad has a picture for in the phone's style."""
    recipes = []
    if drafts:
        recipes = review_drafts(convert_command(install, workspace, "scan", folder).get("optional"))
    return convert_command(install, workspace, "import", folder, recipes, style)


def prepare_launch_profile(workspace, mode, install, *, force=False):
    root, overlay, notice = launch_profile(workspace, mode, install, force=force)
    profile = read_profile(workspace)
    if (profile and root == profile_path(workspace, profile["android"]) and
            not (root.parent / MUSIC_LOOPS).is_file()):
        try:
            convert_command(install, workspace, "restore-music-loops")
        except (OSError, ValueError):
            notice += "\nMusic loop points need the original imported OBB."
    return root, overlay, notice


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
    window.minsize(645, 320)
    pane = ttk.Frame(window, padding=22)
    pane.pack(fill="both", expand=True)
    profile = read_profile(workspace)
    status = tk.StringVar(value="Using the last import." if profile else "Looking for game files…")
    details = tk.StringVar()
    game_details = tk.StringVar()
    stored = launcher_options(workspace)
    use_mobile = tk.BooleanVar(value=stored["start_mobile"])
    include_drafts = tk.BooleanVar(value=stored["review_drafts"])
    export_mobile = tk.BooleanVar(value=stored["export_mobile"])
    phone_style = tk.BooleanVar(value=stored["phone_style"])
    folder = None
    selection = {}
    checked = None
    scan_report = None
    with ThreadPoolExecutor(max_workers=1) as worker:
        pending = None

        ttk.Label(pane, text="FFSeraph", font=("Segoe UI", 24, "bold")).pack(anchor="w")
        ttk.Label(pane, textvariable=status, wraplength=515).pack(anchor="w", pady=(14, 0))
        ttk.Label(pane, textvariable=details, wraplength=515).pack(anchor="w", pady=(6, 12))
        ttk.Label(pane, textvariable=game_details, wraplength=515).pack(anchor="w", pady=(0, 12))
        def remember():
            save_launcher_options(workspace, {"start_mobile": use_mobile.get(), "review_drafts": include_drafts.get(),
                                              "export_mobile": export_mobile.get(), "phone_style": phone_style.get()})

        boxes = ttk.Frame(pane)
        boxes.pack(anchor="w", fill="x")
        mobile = ttk.Checkbutton(boxes, text="Start with every Mobile category on", variable=use_mobile, command=remember)
        mobile.pack(side="left")
        drafts_box = ttk.Checkbutton(boxes, text="Include review drafts", variable=include_drafts, command=remember)
        drafts_box.pack(side="left", padx=(12, 0))
        export_box = ttk.Checkbutton(boxes, text="Export Mobile assets", variable=export_mobile, command=remember)
        export_box.pack(side="left", padx=(12, 0))
        more_boxes = ttk.Frame(pane)
        more_boxes.pack(anchor="w", fill="x", pady=(4, 0))
        style_box = ttk.Checkbutton(more_boxes, text="Draw missing Mobile textures in the phone's style (next import)",
                                    variable=phone_style, command=remember)
        style_box.pack(side="left")
        actions = ttk.Frame(pane)
        actions.pack(fill="x", pady=(13, 0))

        def play():
            try:
                mode = "hybrid" if use_mobile.get() else "android"
                start_game(workspace, mode, executable, install, prepared=checked)
            except (OSError, ValueError) as error:
                messagebox.showerror("Cannot play", str(error))

        def update():
            available = checked is not None
            has_artwork = available and checked[1] is not None
            mobile.state(["!disabled" if has_artwork else "disabled"])
            export_box.state(["!disabled" if has_artwork else "disabled"])
            drafts_box.state(["!disabled"])
            play_button.state(["!disabled" if available else "disabled"])
            verify_button.state(["!disabled" if available else "disabled"])
            export_button.state(["!disabled" if available else "disabled"])
            import_button.state(["!disabled" if selection.get("obb") or read_profile(workspace) else "disabled"])
            folder_button.state(["!disabled"])
            choice = existing_game_data(workspace)
            has_imported = read_profile(workspace) is not None or ready(install / "obb_data")
            imported_button.configure(text="Use automatic data" if choice == "imported" or not has_imported else "Use imported data")
            imported_button.state(["!disabled" if choice else "disabled"])
            archive_button.state(["!disabled" if read_profile(workspace) else "disabled"])
            verify_assets_button.state(["!disabled" if available else "disabled"])

        def complete(action):
            nonlocal pending, selection, checked, scan_report
            if not pending.done():
                window.after(60, complete, action)
                return
            try:
                result = pending.result()
            except (OSError, ValueError) as error:
                if action in ("profile", "verify"):
                    game_details.set(str(error))
                    checked = None
                elif action == "check-data":
                    messagebox.showerror("Save check failed", str(error), parent=window)
                elif action == "export":
                    messagebox.showerror("Export failed", str(error), parent=window)
                else:
                    status.set(str(error))
                if action == "scan":
                    selection = {}
                result = None
            finally:
                pending = None
            if result is not None and action in ("profile", "verify"):
                checked = result
                root, _, notice = checked
                game_details.set(f"Game data: {root}\n{notice}")
            elif result is not None and action == "check-data":
                root, _, notice = checked
                game_details.set(f"Game data: {root}\nFingerprint: {result['fingerprint']}\n{notice}")
                if result["matches"]:
                    text = ("This save matches the selected game data." if result["exact"] else
                            "This save is compatible with the selected game data.")
                    if result["suspended"]:
                        text += "\nThe game verifies the exact session when you load it."
                else:
                    text = (f"This save expects {result['expected']}.\n"
                            f"The selected data is {result['fingerprint']}.\n"
                            "Choose the extracted folder used to make the save.")
                messagebox.showinfo("Save compatibility", text, parent=window)
            elif result is not None and action == "export":
                root, _, notice = checked
                game_details.set(f"Game data: {root}\n{notice}")
                size = (result["bytes"] + result.get("mobileBytes", 0)) / (1024 * 1024)
                mobile_files = result.get("mobileFiles", 0)
                extra = f" and {mobile_files} Mobile textures" if mobile_files else ""
                messagebox.showinfo("Exported for a device",
                                    f"{result['files']} files{extra} ({size:.0f} MiB) are in\n{result['package']}\n\n"
                                    "Copy that whole folder to the device. README-DEVICE.txt explains the rest.",
                                    parent=window)
            if result is not None and action == "scan":
                selection = result
                obb = Path(selection["obb"]).name if selection["obb"] else "No OBB found"
                count = len(selection["chapters"])
                status.set(f"{obb} · {count} Mobile scratchpad{'s' if count != 1 else ''} found")
                keys = list(selection["chapters"])
                unknown = selection["ignored_scratchpads"]
                details.set(", ".join(keys) + (f"\nUnrecognized scratchpads: {', '.join(unknown)}" if unknown else ""))
                if not selection["obb"]:
                    details.set(("Place your Android OBB and Mobile .sp files in " + str(install) + ", "
                                 if sys.platform == "darwin" else
                                 "Place your Android OBB and Mobile .sp files beside FFSeraphLauncher.exe, ") +
                                "or choose the folder that contains them.")
            elif result is not None and action == "import":
                count = result["png_count"]
                styled = result.get("styled", 0)
                status.set(f"Import complete · {count - styled} Mobile artwork files" +
                           (f", {styled} more in the phone's style" if styled else ""))
                remaining = result["skipped"] + result["excluded"]
                details.set(f"{remaining} conversions use their Android artwork."
                            if remaining else "")
            elif result is not None and action == "archive":
                count = len(result["moved"])
                status.set(f"Moved {count} verified archive{'s' if count != 1 else ''} into assets.")
            if result is not None and action in ("import", "archive") and result.get("warnings"):
                details.set("\n".join(result["warnings"]))
            if action in ("scan", "import"):
                if action == "scan":
                    scan_report = result
                work("profile")
            else:
                update()
                if smoke and action == "profile":
                    smoke.write_text(json.dumps({"scan": scan_report, "title": window.title(),
                                                 "game_data": str(checked[0]) if checked else None,
                                                 "mobile_artwork": bool(checked and checked[1]),
                                                 "buttons": [button.cget("text") for button in buttons]}),
                                     encoding="utf-8")
                    window.destroy()

        def work(action, save=None):
            nonlocal pending
            if pending is not None:
                return
            if action in ("profile", "verify"):
                game_details.set("Verifying the selected game data and artwork…" if action == "verify" else "Opening the selected game data…")
            elif action == "check-data":
                game_details.set("Checking save compatibility…")
            elif action == "export":
                game_details.set("Exporting the selected game data for a device…")
            else:
                status.set({"import": "Importing game files…", "archive": "Organizing verified archives…"}
                           .get(action, "Looking for game files…"))
                details.set("")
            for button in buttons:
                button.state(["disabled"])
            mobile.state(["disabled"])
            if action in ("profile", "verify"):
                pending = worker.submit(prepare_launch_profile, workspace, "android", install, force=action == "verify")
            elif action == "check-data":
                pending = worker.submit(check_save_data, executable, checked[0], save)
            elif action == "export":
                mobile_folder = checked[1] if export_mobile.get() else None
                pending = worker.submit(export_device_package, executable, checked[0], save, mobile_folder)
            elif action == "import":
                # Review drafts are optional conversions; the checkbox picks all or none.
                pending = worker.submit(import_files, install, workspace, folder, include_drafts.get(), phone_style.get())
            else:
                pending = worker.submit(convert_command, install, workspace, action, folder)
            window.after(60, complete, action)

        def choose_folder():
            nonlocal folder
            chosen = filedialog.askdirectory(initialdir=folder or install)
            if chosen:
                if ready(Path(chosen)):
                    select_game_data(workspace, chosen)
                    work("profile")
                    return
                folder = Path(chosen)
            work("scan")

        def use_imported():
            choice = existing_game_data(workspace)
            if choice == "imported" or (read_profile(workspace) is None and not ready(install / "obb_data")):
                select_game_data(workspace, "auto")
            else:
                if any((user_data() / "saves").glob("save-*.ffsave")) and not messagebox.askyesno(
                    "Use imported game data?",
                    "Existing saves may need the current data. Switch to the imported data?",
                    parent=window,
                ):
                    return
                select_game_data(workspace, "imported")
            work("profile")

        def check_save():
            chosen = filedialog.askopenfilename(parent=window, initialdir=user_data() / "saves",
                                                filetypes=[("FFSeraph saves", "*.ffsave")])
            if chosen:
                work("check-data", Path(chosen))

        def export_device():
            chosen = filedialog.askdirectory(parent=window, initialdir=install,
                                             title="Choose where to put the FFSeraph-data folder")
            if chosen:
                work("export", Path(chosen))

        play_button = ttk.Button(actions, text="Play", command=play)
        import_button = ttk.Button(actions, text="Import found files", command=lambda: work("import"))
        folder_button = ttk.Button(actions, text="Choose folder…", command=choose_folder)
        checks = ttk.Frame(pane)
        checks.pack(fill="x", pady=(6, 0))
        imported_button = ttk.Button(checks, text="Use imported data", command=use_imported)
        verify_button = ttk.Button(checks, text="Check save…", command=check_save)
        verify_assets_button = ttk.Button(checks, text="Verify assets", command=lambda: work("verify"))
        archive_button = ttk.Button(checks, text="Organize archives", command=lambda: work("archive"))
        export_button = ttk.Button(checks, text="Export for device…", command=export_device)
        buttons = [play_button, import_button, folder_button, imported_button, verify_assets_button, archive_button,
                   verify_button, export_button]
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
        window.after(1, work, "profile" if profile else "scan")
        window.mainloop()


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    install = installation()
    windows = sys.platform == "win32"
    if getattr(sys, "frozen", False):
        default_game = install / ("FFSeraphGame.exe" if windows else "FFSeraphGame")
    elif windows:
        # The SDL game (build-game.ps1); the GDI+ build if only that exists.
        sdl = REPO / "build" / "sdl" / "Release" / "ffseraph_desktop.exe"
        default_game = sdl if sdl.is_file() else REPO / "build" / "Release" / "ffseraph_narration.exe"
    else:
        default_game = REPO / "build" / ("macos" if sys.platform == "darwin" else "") / "ffseraph_desktop"
    # Data (imports, saves, launcher state) lives in user_data(): the portable
    # folder on Windows and Linux, Application Support in the Mac app.
    install = user_data()
    parser.add_argument("--workspace", type=Path, default=install / "launcher-data")
    parser.add_argument("--game", type=Path, default=default_game)
    parser.add_argument("--use-game-data", metavar="FOLDER", help="Select an extracted folder, 'auto', or 'imported'")
    parser.add_argument("--smoke-report", type=Path, help=argparse.SUPPRESS)
    actions = parser.add_subparsers(dest="action")
    launch = actions.add_parser("play")
    launch.add_argument("profile", choices=PROFILES)
    launch.add_argument("game_args", nargs=argparse.REMAINDER)
    export = actions.add_parser("export-device", help="Copy the selected game data into FOLDER/FFSeraph-data")
    export.add_argument("folder", type=Path)
    export.add_argument("--without-mobile", action="store_true", help="Leave the Mobile assets out")
    args = parser.parse_args(argv)
    try:
        if args.use_game_data:
            select_game_data(args.workspace, args.use_game_data)
        if args.action == "play":
            game_args = args.game_args[1:] if args.game_args[:1] == ["--"] else args.game_args
            checked = prepare_launch_profile(args.workspace, args.profile, install)
            return start_game(args.workspace, args.profile, args.game.resolve(), install, game_args, prepared=checked).wait()
        if args.action == "export-device":
            root, overlay, _ = prepare_launch_profile(args.workspace, "android", install)
            report = export_device_package(args.game.resolve(), root, args.folder,
                                           None if args.without_mobile else overlay)
            print(json.dumps(report))
            return 0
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
