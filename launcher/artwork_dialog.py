"""Browse converted artwork and choose what the next game launch will use."""
from __future__ import annotations

import tkinter as tk
from tkinter import messagebox, ttk

from artwork_options import artwork_rows, read_options, write_options
from profile_store import artwork_path, profile_path


def open_artwork_dialog(parent, workspace, profile, selection):
    rows = artwork_rows(profile, selection.get("catalog", {}))
    disabled, recipes = read_options(workspace)
    if recipes is None:
        recipes = set(selection.get("enabled", ()))
    by_key = {row.key: row for row in rows}
    popup = tk.Toplevel(parent)
    popup.title("Mobile Artwork")
    popup.transient(parent)
    popup.grab_set()
    popup.minsize(910, 550)
    popup.columnconfigure(0, weight=1)
    popup.rowconfigure(1, weight=1)

    tools = ttk.Frame(popup, padding=10)
    tools.grid(row=0, column=0, sticky="ew")
    tools.columnconfigure(1, weight=1)
    search = tk.StringVar()
    category = tk.StringVar(value="All categories")
    ttk.Label(tools, text="Search").grid(row=0, column=0, padx=(0, 6))
    query = ttk.Entry(tools, textvariable=search)
    query.grid(row=0, column=1, sticky="ew", padx=(0, 12))
    categories = ["All categories", *sorted({row.category for row in rows})]
    ttk.Combobox(tools, textvariable=category, values=categories, state="readonly", width=22).grid(row=0, column=2)

    content = ttk.Frame(popup, padding=(10, 0, 10, 0))
    content.grid(row=1, column=0, sticky="nsew")
    content.columnconfigure(0, weight=1)
    content.rowconfigure(0, weight=1)
    view = ttk.Treeview(content, columns=("texture", "status"), selectmode="extended")
    view.heading("#0", text="Asset")
    view.heading("texture", text="Texture / recipe")
    view.heading("status", text="Selection")
    view.column("#0", width=205, minwidth=140)
    view.column("texture", width=145, minwidth=104, stretch=False)
    view.column("status", width=100, stretch=False)
    view.grid(row=0, column=0, sticky="nsew")
    scroll = ttk.Scrollbar(content, orient="vertical", command=view.yview)
    scroll.grid(row=0, column=1, sticky="ns")
    view.configure(yscrollcommand=scroll.set)

    preview = ttk.Frame(content, padding=(12, 0, 0, 0), width=390)
    preview.grid(row=0, column=2, sticky="nsew")
    about = tk.StringVar(value="Select an asset to see its source and preview.")
    ttk.Label(preview, textvariable=about, wraplength=375, justify="left").grid(row=0, column=0, columnspan=2, sticky="w")
    picture = []
    for column, caption in enumerate(("Android", "Mobile")):
        pane = ttk.LabelFrame(preview, text=caption, padding=6, width=184, height=198)
        pane.grid(row=1, column=column, sticky="n", pady=12)
        pane.pack_propagate(False)
        image = ttk.Label(pane, anchor="center")
        image.pack(expand=True, fill="both")
        picture.append(image)
    total = tk.StringVar()
    footer = ttk.Frame(popup, padding=10)
    footer.grid(row=2, column=0, sticky="ew")
    active_overlay = artwork_path(workspace, profile)
    android = profile_path(workspace, profile["android"]) if profile else None
    shown = []

    def status(row):
        if row.texture:
            return "Android" if row.key in disabled else "Mobile"
        if row.optional:
            return "On import" if row.recipe in recipes else "Optional"
        return "Unavailable"

    def paint_preview(widget, root, name):
        photo = None
        if root and name:
            try:
                original = tk.PhotoImage(master=popup, file=profile_path(root, name))
                shrink = max((original.width() + 167) // 168, (original.height() + 163) // 164)
                photo = original.subsample(shrink, shrink) if shrink > 1 else original
            except (OSError, ValueError, tk.TclError):
                pass
        widget.configure(image=photo or "", text="" if photo else "No preview")
        widget.photo = photo

    def inspect(_event=None):
        selected = view.selection()
        row = by_key.get(selected[0]) if len(selected) == 1 else None
        if row:
            label = f"{row.label}\n{row.category} · {row.texture or row.recipe}"
            details = [row.size, row.source, row.reason]
            if row.optional:
                details.append("Import game files to apply this conversion choice.")
            about.set("\n".join([label, *(detail for detail in details if detail)]))
        elif len(selected) > 1:
            about.set(f"{len(selected)} assets selected")
        else:
            about.set("Select an asset to see its source and preview.")
        for widget, root in zip(picture, (android, active_overlay)):
            paint_preview(widget, root, row.texture if row else None)

    def rebuild(*_):
        keep = view.selection()
        view.delete(*view.get_children())
        shown.clear()
        groups = {}
        words = search.get().casefold().split()
        for row in rows:
            if category.get() not in ("All categories", row.category):
                continue
            description = " ".join((row.label, row.texture or "", row.category, row.recipe, row.source, status(row))).casefold()
            if not all(word in description for word in words):
                continue
            if row.category not in groups:
                groups[row.category] = view.insert("", "end", text=row.category, open=True)
            view.insert(groups[row.category], "end", iid=row.key, text=row.label,
                        values=(row.texture or row.recipe, status(row)))
            shown.append(row.key)
        view.selection_set([key for key in keep if key in by_key and view.exists(key)])
        count = sum(status(row) == "Mobile" for row in rows)
        total.set(f"{count} Mobile textures enabled · {len(shown)} results")
        inspect()

    def choose(enabled, all_visible=False):
        keys = shown if all_visible else view.selection()
        for key in keys:
            row = by_key.get(key)
            if row is None:
                continue
            if row.texture:
                (disabled.discard if enabled else disabled.add)(row.key)
            elif row.optional:
                (recipes.add if enabled else recipes.discard)(row.recipe)
        rebuild()

    def apply():
        try:
            write_options(workspace, disabled, recipes)
        except OSError as error:
            messagebox.showerror("Could not save artwork choices", str(error), parent=popup)
            return
        popup.destroy()

    for text, action in (("Enable selected", lambda: choose(True)), ("Disable selected", lambda: choose(False)),
                         ("Enable filtered", lambda: choose(True, True)), ("Disable filtered", lambda: choose(False, True))):
        ttk.Button(footer, text=text, command=action).pack(side="left", padx=(0, 5))
    ttk.Button(footer, text="Apply", command=apply).pack(side="right")
    ttk.Label(footer, textvariable=total).pack(side="right", padx=10)
    for variable in (search, category):
        variable.trace_add("write", rebuild)
    view.bind("<<TreeviewSelect>>", inspect)
    popup.bind("<Escape>", lambda _event: popup.destroy())
    query.focus_set()
    rebuild()
