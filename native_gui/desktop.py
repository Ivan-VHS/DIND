"""DIND native desktop editor. Tk/ttk + Canvas; no HTML, CSS, browser or WebView."""
from __future__ import annotations

import copy
import json
import sys
import uuid
from pathlib import Path
import tkinter as tk
from tkinter import filedialog, messagebox, ttk

from tools.dind_core import validate_project
from .visuals import mix_colour, rounded_points

try:
    from PIL import Image, ImageTk
except ImportError:
    Image = ImageTk = None

VERSION = "0.3.0"
PALETTE = {
    "bg": "#080a0d", "panel": "#12161b", "panel2": "#1a2027", "panel3": "#252d36",
    "line": "#3a434d", "line_soft": "#242b32", "text": "#efede7", "muted": "#9fa6aa",
    "dim": "#69737a", "gold": "#dfbd67", "gold_hi": "#fff0b2", "gold_mid": "#a9823e",
    "gold_dark": "#57411f", "shadow": "#020304", "green": "#83c4a1", "red": "#d77c72",
}
TRACK_COLOURS = {
    "video": ("#e6c96d", "#655124", "#fff0aa"),
    "audio": ("#74bda2", "#244d42", "#c4ebdd"),
    "animation": ("#b69bdf", "#48395e", "#e6daf8"),
    "effects": ("#80b6d5", "#29495b", "#d1efff"),
}


def new_project(name: str = "Untitled production") -> dict:
    def ident(prefix: str) -> str:
        return f"{prefix}-{uuid.uuid4().hex[:10]}"
    return {
        "schema": "dind.project.v1", "version": "1.0.0",
        "project": {"id": ident("project"), "name": name, "width": 1920, "height": 1080,
                    "fps": {"numerator": 24, "denominator": 1},
                    "colour_pipeline": "srgb-preview", "duration_frames": 240},
        "assets": [],
        "tracks": [
            {"id": ident("track"), "name": "V1 · Picture", "kind": "video", "enabled": True, "locked": False, "clips": []},
            {"id": ident("track"), "name": "V2 · Overlay", "kind": "video", "enabled": True, "locked": False, "clips": []},
            {"id": ident("track"), "name": "A1 · Sound", "kind": "audio", "enabled": True, "locked": False, "clips": []},
            {"id": ident("track"), "name": "AN · Motion", "kind": "animation", "enabled": True, "locked": False, "clips": []},
        ],
    }


def fps_of(project: dict) -> float:
    rate = project["project"]["fps"]
    return rate["numerator"] / rate["denominator"]


def timecode(frame: int, rate: float) -> str:
    frame = max(0, int(frame))
    whole, sub = divmod(frame, max(1, round(rate)))
    hh, rest = divmod(whole, 3600)
    mm, ss = divmod(rest, 60)
    return f"{hh:02d}:{mm:02d}:{ss:02d}:{sub:02d}"


def locate_clip(project: dict, clip_id: str):
    for track in project["tracks"]:
        for clip in track["clips"]:
            if clip["id"] == clip_id:
                return track, clip
    return None


def max_frame(project: dict) -> int:
    end = int(project["project"].get("duration_frames", 240))
    for track in project["tracks"]:
        for clip in track["clips"]:
            end = max(end, clip["start_frame"] + clip["duration_frames"])
    return max(1, end)


class RaisedButton(tk.Canvas):
    """Canvas-painted control with a stamped label and animated bevel response."""
    def __init__(self, master, text, command, kind="normal", width=110, **kwargs):
        super().__init__(master, width=width, height=34, highlightthickness=0,
                         bg=kwargs.pop("bg", PALETTE["panel"]), bd=0, cursor="hand2")
        self.text, self.command, self.kind = text, command, kind
        self.hover = 0.0
        self.pressed = False
        self.bind("<Enter>", lambda _e: self._animate(1.0))
        self.bind("<Leave>", lambda _e: self._animate(0.0))
        self.bind("<ButtonPress-1>", self._press)
        self.bind("<ButtonRelease-1>", self._release)
        self.bind("<Configure>", lambda _e: self.draw())
        self.draw()

    def _animate(self, target: float):
        start = self.hover
        steps = 5
        def tick(i=1):
            t = i / steps
            eased = t * t * (3 - 2 * t)
            self.hover = start + (target - start) * eased
            self.draw()
            if i < steps:
                self.after(18, lambda: tick(i + 1))
        tick()

    def _press(self, event):
        self.pressed = True
        self.draw()

    def _release(self, event):
        active = 0 <= event.x <= self.winfo_width() and 0 <= event.y <= self.winfo_height()
        self.pressed = False
        self.draw()
        if active and self.command:
            self.after(35, self.command)

    def draw(self):
        self.delete("all")
        w, h = max(40, self.winfo_width()), max(28, self.winfo_height())
        accent = self.kind == "accent"
        quiet = self.kind == "quiet"
        face = PALETTE["gold_dark"] if accent else (PALETTE["panel2"] if not quiet else PALETTE["panel"])
        face = mix_colour(face, PALETTE["gold_mid"] if accent else PALETTE["panel3"], self.hover * (0.28 if accent else 0.48))
        y = 3 if self.pressed else 1
        pts = rounded_points(3, y + 2, w - 3, h - 5, 7)
        self.create_polygon([x + 2 if i % 2 == 0 else x for i, x in enumerate(pts)], fill=PALETTE["shadow"], outline="")
        self.create_polygon(pts, smooth=True, splinesteps=10, fill=face, outline=PALETTE["gold_mid"] if accent else PALETTE["line"], width=1)
        self.create_line(10, y + 2, w - 10, y + 2, fill=mix_colour(face, PALETTE["gold_hi"], 0.62 if accent else 0.25), width=1)
        self.create_line(10, h - 5, w - 10, h - 5, fill=PALETTE["shadow"], width=1)
        self.create_text(w / 2 + 1, h / 2 + 1 + y, text=self.text, fill=PALETTE["shadow"], font=("Segoe UI", 8, "bold"))
        self.create_text(w / 2, h / 2 + y - (1 if self.hover else 0), text=self.text,
                         fill=PALETTE["gold_hi"] if accent else PALETTE["text"], font=("Segoe UI", 8, "bold"))


class DINDDesktop(tk.Tk):
    def __init__(self, project_path: str | None = None, demo: bool = False):
        super().__init__()
        self.title(f"DIND Studio · Native Desktop {VERSION}")
        self.geometry("1640x1000")
        self.minsize(1180, 760)
        self.configure(bg=PALETTE["bg"])
        self.project = new_project()
        self.current_frame = 0
        self.selected_asset = None
        self.selected_clip = None
        self.selected_layer = 0
        self.snap = tk.BooleanVar(value=True)
        self.playing = False
        self._play_after = None
        self.undo_stack = []
        self.image_refs = {}
        self.pages = {}
        self.nav = {}
        self.status = tk.StringVar(value="Ready · local-first production workspace")
        self._style()
        self._build_shell()
        self._shortcuts()
        self.show("EDIT")
        if demo:
            self._demo()
        elif project_path:
            self.load_project(Path(project_path))
        self.refresh()

    def _style(self):
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure("DIND.TEntry", fieldbackground=PALETTE["panel2"], foreground=PALETTE["text"], insertcolor=PALETTE["gold_hi"], bordercolor=PALETTE["line"], padding=6)
        style.configure("DIND.TCombobox", fieldbackground=PALETTE["panel2"], background=PALETTE["panel3"], foreground=PALETTE["text"], arrowcolor=PALETTE["gold"])
        style.configure("DIND.TCheckbutton", background=PALETTE["panel"], foreground=PALETTE["muted"])
        style.map("DIND.TCheckbutton", background=[("active", PALETTE["panel"])], foreground=[("active", PALETTE["gold_hi"])])

    def button(self, parent, text, command, kind="normal", width=110):
        return RaisedButton(parent, text, command, kind, width)

    def panel(self, parent, title, subtitle):
        frame = tk.Frame(parent, bg=PALETTE["panel"], highlightthickness=1, highlightbackground=PALETTE["line"])
        head = tk.Frame(frame, bg=PALETTE["panel"])
        head.pack(fill="x", padx=12, pady=(10, 7))
        tk.Label(head, text=title.upper(), bg=PALETTE["panel"], fg=PALETTE["gold"], font=("Segoe UI", 9, "bold")).pack(anchor="w")
        tk.Label(head, text=subtitle, bg=PALETTE["panel"], fg=PALETTE["dim"], font=("Segoe UI", 7, "bold")).pack(anchor="w", pady=(3, 0))
        tk.Frame(frame, bg=PALETTE["line_soft"], height=1).pack(fill="x")
        return frame

    def _build_shell(self):
        self.grid_rowconfigure(2, weight=1)
        self.grid_columnconfigure(0, weight=1)
        top = tk.Frame(self, bg=PALETTE["bg"], height=62)
        top.grid(row=0, column=0, sticky="ew")
        top.grid_propagate(False)
        logo = tk.Canvas(top, width=42, height=42, bg=PALETTE["bg"], highlightthickness=0)
        logo.pack(side="left", padx=(14, 8), pady=8)
        logo.create_oval(3, 3, 39, 39, outline=PALETTE["gold_mid"], width=2)
        logo.create_text(21, 21, text="D", fill=PALETTE["gold_hi"], font=("Segoe UI", 22, "bold"))
        brand = tk.Frame(top, bg=PALETTE["bg"])
        brand.pack(side="left", padx=(0, 18))
        tk.Label(brand, text="DIND", bg=PALETTE["bg"], fg=PALETTE["text"], font=("Segoe UI", 12, "bold")).pack(anchor="w", pady=(11, 0))
        tk.Label(brand, text="NATIVE PRODUCTION STUDIO", bg=PALETTE["bg"], fg=PALETTE["dim"], font=("Segoe UI", 6, "bold")).pack(anchor="w")
        tk.Frame(top, bg=PALETTE["line"], width=1).pack(side="left", fill="y", pady=10, padx=8)
        self.project_name = tk.StringVar(value=self.project["project"]["name"])
        ttk.Entry(top, textvariable=self.project_name, width=28, style="DIND.TEntry").pack(side="left", padx=8)
        self.saved_label = tk.Label(top, text="● SAVED", bg=PALETTE["bg"], fg=PALETTE["green"], font=("Segoe UI", 7, "bold"))
        self.saved_label.pack(side="left", padx=8)
        actions = tk.Frame(top, bg=PALETTE["bg"])
        actions.pack(side="right", padx=10)
        for label, fn, kind in (("New", self.new, "normal"), ("Open", self.open, "normal"), ("Save", self.save, "accent"), ("Import media", self.import_media, "normal"), ("Preflight", self.preflight, "quiet")):
            self.button(actions, label, fn, kind, 98 if label == "Import media" else 72).pack(side="left", padx=3)

        nav = tk.Frame(self, bg=PALETTE["bg"], height=40)
        nav.grid(row=1, column=0, sticky="ew")
        nav.grid_propagate(False)
        for i, name in enumerate(("EDIT", "ANIMATE", "GENERATE", "COMPOSITE", "DELIVER")):
            btn = self.button(nav, f"{i + 1:02d}  {name}", lambda value=name: self.show(value), "accent" if i == 0 else "normal", 118)
            btn.pack(side="left", padx=(12 if i == 0 else 3, 2), pady=3)
            self.nav[name] = btn
        tk.Label(nav, text="FRAME-ACCURATE  ·  LOCAL-FIRST  ·  DIND PROJECT v1", bg=PALETTE["bg"], fg=PALETTE["dim"], font=("Segoe UI", 7, "bold")).pack(side="right", padx=16)
        tk.Frame(self, bg=PALETTE["gold_dark"], height=1).grid(row=2, column=0, sticky="new")
        self.host = tk.Frame(self, bg=PALETTE["bg"])
        self.host.grid(row=2, column=0, sticky="nsew", padx=9, pady=(5, 7))
        self.host.grid_rowconfigure(0, weight=1)
        self.host.grid_columnconfigure(0, weight=1)
        self._build_edit()
        self._build_animate()
        self._build_generate()
        self._build_composite()
        self._build_deliver()
        footer = tk.Frame(self, bg=PALETTE["panel2"], height=27)
        footer.grid(row=3, column=0, sticky="ew")
        footer.grid_propagate(False)
        tk.Label(footer, text="● LOCAL SESSION", bg=PALETTE["panel2"], fg=PALETTE["green"], font=("Segoe UI", 7, "bold")).pack(side="left", padx=12)
        tk.Label(footer, textvariable=self.status, bg=PALETTE["panel2"], fg=PALETTE["muted"], font=("Segoe UI", 8)).pack(side="left", padx=12)
        tk.Label(footer, text=f"DIND NATIVE {VERSION}  ·  HOST RENDERER: NOT CONNECTED", bg=PALETTE["panel2"], fg=PALETTE["dim"], font=("Segoe UI", 7, "bold")).pack(side="right", padx=12)

    def _page(self, name, weights):
        page = tk.Frame(self.host, bg=PALETTE["bg"])
        for col, weight in enumerate(weights):
            page.grid_columnconfigure(col, weight=weight, minsize=0)
        page.grid_rowconfigure(0, weight=1)
        self.pages[name] = page
        return page

    def _build_edit(self):
        page = self._page("EDIT", (0, 1, 0))
        page.grid_columnconfigure(0, minsize=220)
        page.grid_columnconfigure(2, minsize=270)
        media = self.panel(page, "Media Pool", "PROJECT ASSETS  /  LOCAL SOURCES")
        media.grid(row=0, column=0, sticky="nsew", padx=(0, 7))
        self.media_search = tk.StringVar()
        search = ttk.Entry(media, textvariable=self.media_search, style="DIND.TEntry")
        search.pack(fill="x", padx=10, pady=9)
        search.bind("<KeyRelease>", lambda _e: self.refresh_media())
        self.media_list = tk.Listbox(media, bg=PALETTE["panel"], fg=PALETTE["text"], selectbackground="#514222", selectforeground=PALETTE["gold_hi"], relief="flat", bd=0, highlightthickness=0, font=("Segoe UI", 8))
        self.media_list.pack(fill="both", expand=True, padx=8, pady=(0, 8))
        self.media_list.bind("<<ListboxSelect>>", self.select_asset)
        controls = tk.Frame(media, bg=PALETTE["panel"], padx=9, pady=8)
        controls.pack(fill="x")
        self.button(controls, "+ Import", self.import_media, "accent").pack(fill="x", pady=2)
        self.button(controls, "Add to timeline", self.add_asset_clip).pack(fill="x", pady=2)
        self.media_count = tk.Label(media, text="0 ASSETS", bg=PALETTE["panel"], fg=PALETTE["dim"], font=("Segoe UI", 7, "bold"), padx=10, pady=8)
        self.media_count.pack(fill="x", side="bottom")

        center = tk.Frame(page, bg=PALETTE["bg"])
        center.grid(row=0, column=1, sticky="nsew", padx=(0, 7))
        center.grid_columnconfigure(0, weight=1)
        center.grid_rowconfigure(0, weight=5, minsize=280)
        center.grid_rowconfigure(1, weight=4, minsize=250)
        viewer = self.panel(center, "Program Monitor", "FRAME VIEW  /  16:9  /  OPTICAL BEZEL")
        viewer.grid(row=0, column=0, sticky="nsew", pady=(0, 7))
        self.monitor = tk.Canvas(viewer, bg=PALETTE["bg"], highlightthickness=0, height=240)
        self.monitor.pack(fill="both", expand=True, padx=10, pady=9)
        self.monitor.bind("<Configure>", lambda _e: self.draw_monitor())
        transport = tk.Frame(viewer, bg=PALETTE["panel2"], height=42)
        transport.pack(fill="x", side="bottom")
        transport.pack_propagate(False)
        for label, fn in (("|◀", lambda: self.seek(0)), ("−1", lambda: self.seek(self.current_frame - 1)), ("▶", self.toggle_play), ("+1", lambda: self.seek(self.current_frame + 1)), ("▶|", lambda: self.seek(max_frame(self.project)))):
            self.button(transport, label, fn, "accent" if label == "▶" else "normal", 38).pack(side="left", padx=2, pady=4)
        self.time_label = tk.Label(transport, text="00:00:00:00", bg=PALETTE["panel2"], fg=PALETTE["gold_hi"], font=("Consolas", 10, "bold"))
        self.time_label.pack(side="left", padx=14)

        timeline = self.panel(center, "Timeline", "EDIT  /  FRAME DOMAIN  /  SNAP + MAGNETIC ALIGNMENT")
        timeline.grid(row=1, column=0, sticky="nsew")
        tools = tk.Frame(timeline, bg=PALETTE["panel"], padx=8, pady=6)
        tools.pack(fill="x")
        for label, fn in (("＋ Video", lambda: self.add_track("video")), ("＋ Audio", lambda: self.add_track("audio")), ("＋ Motion", lambda: self.add_track("animation")), ("Split", self.split_clip), ("Undo", self.undo)):
            self.button(tools, label, fn, "quiet", 76).pack(side="left", padx=2)
        ttk.Checkbutton(tools, text="SNAP", variable=self.snap, style="DIND.TCheckbutton").pack(side="right", padx=8)
        self.timeline = tk.Canvas(timeline, bg=PALETTE["bg"], highlightthickness=0, height=220)
        self.timeline.pack(fill="both", expand=True, padx=5, pady=(0, 4))
        self.timeline.bind("<Configure>", lambda _e: self.draw_timeline())
        self.timeline.bind("<Button-1>", self.timeline_press)
        self.timeline.bind("<B1-Motion>", self.timeline_move)
        self.timeline.bind("<ButtonRelease-1>", self.timeline_release)

        inspector = self.panel(page, "Inspector", "SEQUENCE  /  CLIP  /  TRANSFORM")
        inspector.grid(row=0, column=2, sticky="nsew")
        body = tk.Frame(inspector, bg=PALETTE["panel"], padx=12, pady=10)
        body.pack(fill="both", expand=True)
        self.width_var, self.height_var, self.fps_var = (tk.StringVar() for _ in range(3))
        for label, variable in (("WIDTH", self.width_var), ("HEIGHT", self.height_var), ("FPS", self.fps_var)):
            tk.Label(body, text=label, bg=PALETTE["panel"], fg=PALETTE["muted"], font=("Segoe UI", 7, "bold")).pack(anchor="w", pady=(7, 2))
            ttk.Entry(body, textvariable=variable, style="DIND.TEntry").pack(fill="x")
        self.button(body, "Apply sequence", self.apply_sequence, "quiet").pack(fill="x", pady=7)
        tk.Frame(body, bg=PALETTE["line"], height=1).pack(fill="x", pady=9)
        tk.Label(body, text="SELECTED CLIP", bg=PALETTE["panel"], fg=PALETTE["gold"], font=("Segoe UI", 8, "bold")).pack(anchor="w")
        self.clip_label = tk.Label(body, text="No clip selected", bg=PALETTE["panel2"], fg=PALETTE["muted"], justify="left", anchor="w", padx=9, pady=8, font=("Segoe UI", 8))
        self.clip_label.pack(fill="x", pady=6)
        self.start_var, self.length_var = tk.StringVar(value="0"), tk.StringVar(value="96")
        for label, variable in (("START FRAME", self.start_var), ("DURATION", self.length_var)):
            tk.Label(body, text=label, bg=PALETTE["panel"], fg=PALETTE["muted"], font=("Segoe UI", 7, "bold")).pack(anchor="w", pady=(4, 2))
            ttk.Entry(body, textvariable=variable, style="DIND.TEntry").pack(fill="x")
        self.button(body, "Apply clip timing", self.apply_clip_timing, "quiet").pack(fill="x", pady=6)
        self.button(body, "＋ Keyframe at playhead", self.add_keyframe, "accent").pack(fill="x", pady=2)
        self.button(body, "Remove selected clip", self.remove_clip, "quiet").pack(fill="x", pady=2)

    def _build_animate(self):
        page = self._page("ANIMATE", (3, 2))
        sheet = self.panel(page, "Exposure Sheet", "POSE-TO-POSE  /  FRAME KEYS  /  HOLD + LINEAR")
        sheet.grid(row=0, column=0, sticky="nsew", padx=(0, 7))
        tools = tk.Frame(sheet, bg=PALETTE["panel"], padx=9, pady=7)
        tools.pack(fill="x")
        self.button(tools, "Add keyframe", self.add_keyframe, "accent").pack(side="left", padx=3)
        self.button(tools, "Previous key", lambda: self.seek_key(-1), "quiet").pack(side="left", padx=3)
        self.button(tools, "Next key", lambda: self.seek_key(1), "quiet").pack(side="left", padx=3)
        self.exposure = tk.Canvas(sheet, bg=PALETTE["bg"], highlightthickness=0)
        self.exposure.pack(fill="both", expand=True, padx=8, pady=8)
        self.exposure.bind("<Configure>", lambda _e: self.draw_exposure())
        controls = self.panel(page, "Motion Controls", "LOCAL KEYFRAMES  /  INTERPOLATION METADATA")
        controls.grid(row=0, column=1, sticky="nsew")
        tk.Label(controls, text="POSITION  ·  SCALE  ·  ROTATION  ·  OPACITY\n\nLINEAR  /  HOLD  /  BEZIER\n\nKeyframes remain local to the selected clip. The host evaluates motion and renders the final frame.", bg=PALETTE["panel"], fg=PALETTE["muted"], justify="left", anchor="nw", padx=14, pady=14, font=("Segoe UI", 9)).pack(fill="both", expand=True)

    def _build_generate(self):
        page = self._page("GENERATE", (3, 2))
        direction = self.panel(page, "Shot Direction", "PROMPT BUILDER  /  WORK ORDER DRAFT")
        direction.grid(row=0, column=0, sticky="nsew", padx=(0, 7))
        form = tk.Frame(direction, bg=PALETTE["panel"], padx=14, pady=12)
        form.pack(fill="both", expand=True)
        tk.Label(form, text="SHOT PROMPT", bg=PALETTE["panel"], fg=PALETTE["gold"], font=("Segoe UI", 8, "bold")).pack(anchor="w", pady=5)
        self.prompt = tk.Text(form, height=9, bg=PALETTE["panel2"], fg=PALETTE["text"], insertbackground=PALETTE["gold"], relief="flat", bd=0, padx=10, pady=10, wrap="word", font=("Segoe UI", 10), highlightthickness=1, highlightbackground=PALETTE["line"])
        self.prompt.pack(fill="both", expand=True)
        row = tk.Frame(form, bg=PALETTE["panel"])
        row.pack(fill="x", pady=10)
        self.style_var, self.provider_var = tk.StringVar(value="anime"), tk.StringVar(value="ComfyUI Local")
        for label, variable, values in (("STYLE", self.style_var, ("anime", "live-action", "cartoon", "hybrid", "stop-motion")), ("PROVIDER", self.provider_var, ("ComfyUI Local", "Comfy API v2", "External host"))):
            cell = tk.Frame(row, bg=PALETTE["panel"])
            cell.pack(side="left", fill="x", expand=True, padx=(0, 8))
            tk.Label(cell, text=label, bg=PALETTE["panel"], fg=PALETTE["muted"], font=("Segoe UI", 7, "bold")).pack(anchor="w")
            ttk.Combobox(cell, textvariable=variable, values=values, state="readonly", style="DIND.TCombobox").pack(fill="x", pady=4)
        self.button(form, "Save generation brief…", self.save_brief, "accent", 170).pack(anchor="w")
        pipeline = self.panel(page, "Generation Pipeline", "PLAN  →  VALIDATE  →  HOST DISPATCH")
        pipeline.grid(row=0, column=1, sticky="nsew")
        for n, title, detail in (("01", "Creative intent", "Prompt, genre, camera and visual direction"), ("02", "Shot breakdown", "Storyboard, lens, duration and framing"), ("03", "Continuity locks", "Character, costume and palette"), ("04", "Provider binding", "Validated graph and model capability"), ("05", "Host dispatch", "Requires explicit host approval")):
            tile = tk.Frame(pipeline, bg=PALETTE["panel2"], padx=10, pady=9)
            tile.pack(fill="x", padx=10, pady=4)
            tk.Label(tile, text=n, bg=PALETTE["panel2"], fg=PALETTE["gold"], font=("Consolas", 10, "bold")).pack(side="left", padx=(0, 10))
            labels = tk.Frame(tile, bg=PALETTE["panel2"])
            labels.pack(side="left", fill="x", expand=True)
            tk.Label(labels, text=title, bg=PALETTE["panel2"], fg=PALETTE["text"], font=("Segoe UI", 8, "bold")).pack(anchor="w")
            tk.Label(labels, text=detail, bg=PALETTE["panel2"], fg=PALETTE["muted"], font=("Segoe UI", 7), wraplength=240, justify="left").pack(anchor="w")

    def _build_composite(self):
        page = self._page("COMPOSITE", (2, 3))
        layers = self.panel(page, "Layer Stack", "ORDER  /  ENABLE  /  LOCK")
        layers.grid(row=0, column=0, sticky="nsew", padx=(0, 7))
        self.layer_list = tk.Listbox(layers, bg=PALETTE["panel"], fg=PALETTE["text"], selectbackground="#514222", selectforeground=PALETTE["gold_hi"], relief="flat", bd=0, highlightthickness=0, font=("Segoe UI", 9))
        self.layer_list.pack(fill="both", expand=True, padx=10, pady=10)
        self.layer_list.bind("<<ListboxSelect>>", self.select_layer)
        actions = tk.Frame(layers, bg=PALETTE["panel"], padx=8, pady=8)
        actions.pack(fill="x")
        self.button(actions, "Move up", lambda: self.move_layer(-1), "quiet", 80).pack(side="left", padx=2)
        self.button(actions, "Move down", lambda: self.move_layer(1), "quiet", 90).pack(side="left", padx=2)
        self.button(actions, "Toggle enabled", self.toggle_layer, "quiet", 110).pack(side="left", padx=2)
        graph = self.panel(page, "Compositing Overview", "LAYERED FRAME ASSEMBLY")
        graph.grid(row=0, column=1, sticky="nsew")
        self.graph = tk.Canvas(graph, bg=PALETTE["bg"], highlightthickness=0)
        self.graph.pack(fill="both", expand=True, padx=10, pady=10)
        self.graph.bind("<Configure>", lambda _e: self.draw_graph())

    def _build_deliver(self):
        page = self._page("DELIVER", (2, 3))
        settings = self.panel(page, "Master Delivery", "OUTPUT PROFILE  /  PREFLIGHT")
        settings.grid(row=0, column=0, sticky="nsew", padx=(0, 7))
        form = tk.Frame(settings, bg=PALETTE["panel"], padx=14, pady=12)
        form.pack(fill="x")
        self.format_var, self.range_var, self.size_var = (tk.StringVar() for _ in range(3))
        self.format_var.set("ProRes 4444 · host required")
        self.range_var.set("Full sequence")
        self.size_var.set("Project resolution")
        for label, variable, values in (("MASTER FORMAT", self.format_var, ("ProRes 4444 · host required", "H.264 · host required", "H.265 · host required", "OpenEXR sequence · host required")), ("FRAME RANGE", self.range_var, ("Full sequence", "Work area", "Selected shots")), ("RESOLUTION", self.size_var, ("Project resolution", "Half resolution", "Quarter resolution"))):
            tk.Label(form, text=label, bg=PALETTE["panel"], fg=PALETTE["muted"], font=("Segoe UI", 7, "bold")).pack(anchor="w", pady=(8, 3))
            ttk.Combobox(form, textvariable=variable, values=values, state="readonly", style="DIND.TCombobox").pack(fill="x")
        self.button(form, "Run delivery preflight", self.preflight, "accent", 180).pack(anchor="w", pady=(14, 4))
        self.button(form, "Save delivery manifest…", self.save_delivery, "quiet", 180).pack(anchor="w", pady=4)
        report = self.panel(page, "Delivery Gates", "FAIL-CLOSED RELEASE CHECK")
        report.grid(row=0, column=1, sticky="nsew")
        self.report = tk.Text(report, bg=PALETTE["bg"], fg=PALETTE["text"], relief="flat", bd=0, padx=14, pady=14, font=("Consolas", 9), wrap="word", state="disabled")
        self.report.pack(fill="both", expand=True, padx=8, pady=8)

    def _shortcuts(self):
        self.bind_all("<Control-s>", lambda _e: self.save())
        self.bind_all("<Control-o>", lambda _e: self.open())
        self.bind_all("<Control-n>", lambda _e: self.new())
        self.bind_all("<Control-z>", lambda _e: self.undo())
        self.bind_all("<space>", self.space_key)
        self.bind_all("<Left>", lambda _e: self.seek(self.current_frame - 1))
        self.bind_all("<Right>", lambda _e: self.seek(self.current_frame + 1))
        self.bind_all("<Delete>", lambda _e: self.remove_clip())
        self.protocol("WM_DELETE_WINDOW", self.close)

    def space_key(self, _event):
        focus = self.focus_get()
        if focus is not None and focus.winfo_class() in {"Entry", "TEntry", "Text", "TCombobox"}:
            return None
        self.toggle_play()
        return "break"

    def show(self, name):
        for key, page in self.pages.items():
            page.grid_remove()
            self.nav[key].draw_active = key == name
            self.nav[key].kind = "accent" if key == name else "normal"
            self.nav[key].draw()
        self.pages[name].grid(row=0, column=0, sticky="nsew")
        if name == "ANIMATE":
            self.draw_exposure()
        elif name == "COMPOSITE":
            self.refresh_layers()
            self.draw_graph()
        elif name == "DELIVER":
            self.preflight(silent=True)
        self.status.set(f"Workspace · {name.title()}")

    def mark_dirty(self, message="Project changed · save to persist"):
        self.saved_label.configure(text="● UNSAVED", fg=PALETTE["gold"])
        self.status.set(message)

    def snapshot(self):
        self.undo_stack.append(copy.deepcopy(self.project))
        if len(self.undo_stack) > 30:
            self.undo_stack.pop(0)

    def undo(self):
        if not self.undo_stack:
            return
        self.project = self.undo_stack.pop()
        self.selected_clip = None
        self.mark_dirty("Last project operation undone")
        self.refresh()

    def new(self):
        if self.saved_label.cget("text") == "● UNSAVED" and not messagebox.askyesno("DIND Studio", "Discard unsaved project changes?", parent=self):
            return
        self.project = new_project()
        self.current_frame = 0
        self.selected_clip = self.selected_asset = None
        self.undo_stack.clear()
        self.saved_label.configure(text="● SAVED", fg=PALETTE["green"])
        self.refresh()

    def open(self):
        path = filedialog.askopenfilename(parent=self, title="Open DIND project", filetypes=[("DIND project", "*.dind.json *.json"), ("All files", "*.*")])
        if path:
            self.load_project(Path(path))

    def load_project(self, path: Path):
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
            errors = validate_project(data)
            if errors:
                raise ValueError("\n".join(errors[:12]))
            self.project = data
            self.project_path = path
            self.selected_clip = self.selected_asset = None
            self.undo_stack.clear()
            self.saved_label.configure(text="● SAVED", fg=PALETTE["green"])
            self.status.set(f"Opened · {path.name}")
            self.refresh()
        except (OSError, ValueError, json.JSONDecodeError) as exc:
            messagebox.showerror("Cannot open project", str(exc), parent=self)

    def save(self):
        self.project["project"]["name"] = self.project_name.get().strip() or "Untitled production"
        path = getattr(self, "project_path", None)
        if not path:
            chosen = filedialog.asksaveasfilename(parent=self, title="Save DIND project", defaultextension=".dind.json", initialfile="sequence.dind.json", filetypes=[("DIND project", "*.dind.json"), ("JSON", "*.json")])
            if not chosen:
                return
            path = Path(chosen)
            self.project_path = path
        errors = validate_project(self.project)
        if errors:
            messagebox.showerror("Project validation failed", "\n".join(errors[:15]), parent=self)
            return
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            temporary = path.with_name(path.name + ".tmp")
            temporary.write_text(json.dumps(self.project, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
            temporary.replace(path)
            self.saved_label.configure(text="● SAVED", fg=PALETTE["green"])
            self.status.set(f"Saved · {path.name}")
        except OSError as exc:
            messagebox.showerror("Cannot save project", str(exc), parent=self)

    def import_media(self):
        paths = filedialog.askopenfilenames(parent=self, title="Import local media", filetypes=[("Media", "*.mp4 *.mov *.mkv *.webm *.avi *.png *.jpg *.jpeg *.tif *.tiff *.bmp *.wav *.mp3 *.flac *.aac"), ("All files", "*.*")])
        if not paths:
            return
        self.snapshot()
        for raw in paths:
            path = Path(raw)
            ext = path.suffix.lower()
            kind = "image" if ext in {".png", ".jpg", ".jpeg", ".tif", ".tiff", ".bmp"} else ("audio" if ext in {".wav", ".mp3", ".flac", ".aac"} else "video")
            self.project["assets"].append({"id": f"asset-{uuid.uuid4().hex[:10]}", "name": path.name, "kind": kind, "mime_type": "application/octet-stream", "size_bytes": path.stat().st_size, "uri": path.resolve().as_uri(), "online": True})
            self.selected_asset = self.project["assets"][-1]["id"]
        self.mark_dirty(f"Imported {len(paths)} local media item(s)")
        self.refresh()

    def select_asset(self, _event=None):
        selection = self.media_list.curselection()
        if selection:
            filtered = [a for a in self.project["assets"] if self.media_search.get().lower() in a["name"].lower()]
            if selection[0] < len(filtered):
                self.selected_asset = filtered[selection[0]]["id"]
                self.draw_monitor()

    def add_asset_clip(self):
        asset = next((a for a in self.project["assets"] if a["id"] == self.selected_asset), None)
        if not asset:
            messagebox.showinfo("Media Pool", "Select an asset first.", parent=self)
            return
        kind = "audio" if asset["kind"] == "audio" else "video"
        track = next((t for t in self.project["tracks"] if t["kind"] == kind and not t.get("locked", False)), None)
        if not track:
            track = self.add_track(kind, refresh=False)
        self.snapshot()
        clip = {"id": f"clip-{uuid.uuid4().hex[:10]}", "media_id": asset["id"], "name": asset["name"], "kind": kind, "start_frame": self.current_frame, "duration_frames": 96, "source_in_frame": 0, "keyframes": []}
        track["clips"].append(clip)
        self.selected_clip = clip["id"]
        self.mark_dirty("Media added to timeline")
        self.refresh()

    def add_track(self, kind, refresh=True):
        self.snapshot()
        prefix = {"video": "V", "audio": "A", "animation": "AN", "effects": "FX"}[kind]
        count = sum(t["kind"] == kind for t in self.project["tracks"]) + 1
        track = {"id": f"track-{uuid.uuid4().hex[:10]}", "name": f"{prefix}{count} · {kind.title()}", "kind": kind, "enabled": True, "locked": False, "clips": []}
        self.project["tracks"].append(track)
        if refresh:
            self.mark_dirty(f"Created {track['name']}")
            self.refresh()
        return track

    def selected(self):
        return locate_clip(self.project, self.selected_clip) if self.selected_clip else None

    def apply_sequence(self):
        try:
            width, height, rate = int(self.width_var.get()), int(self.height_var.get()), int(self.fps_var.get())
            if not 16 <= width <= 16384 or not 16 <= height <= 16384 or not 1 <= rate <= 240:
                raise ValueError("Use dimensions 16–16384 and FPS 1–240.")
        except ValueError as exc:
            messagebox.showerror("Invalid sequence", str(exc), parent=self)
            return
        self.snapshot()
        self.project["project"].update({"width": width, "height": height, "fps": {"numerator": rate, "denominator": 1}})
        self.mark_dirty("Sequence settings applied")
        self.refresh()

    def apply_clip_timing(self):
        found = self.selected()
        if not found:
            return
        try:
            start, length = int(self.start_var.get()), int(self.length_var.get())
            if start < 0 or length < 1:
                raise ValueError("Start must be non-negative; duration must be positive.")
        except ValueError as exc:
            messagebox.showerror("Invalid clip timing", str(exc), parent=self)
            return
        self.snapshot()
        found[1]["start_frame"], found[1]["duration_frames"] = start, length
        self.mark_dirty("Clip timing updated")
        self.refresh()

    def add_keyframe(self):
        found = self.selected()
        if not found:
            self.status.set("Select a timeline clip before adding a keyframe")
            return
        track, clip = found
        local = max(0, min(clip["duration_frames"] - 1, self.current_frame - clip["start_frame"]))
        self.snapshot()
        values = {"frame": local, "x": 0.0, "y": 0.0, "scale_x": 1.0, "scale_y": 1.0, "rotation_deg": 0.0, "opacity": 1.0, "interpolation": "bezier"}
        existing = next((k for k in clip["keyframes"] if k["frame"] == local), None)
        if existing:
            existing.update(values)
        else:
            clip["keyframes"].append(values)
            clip["keyframes"].sort(key=lambda k: k["frame"])
        self.mark_dirty(f"Keyframe · local frame {local}")
        self.refresh()

    def split_clip(self):
        found = self.selected()
        if not found:
            self.status.set("Select a clip to split")
            return
        track, clip = found
        offset = self.current_frame - clip["start_frame"]
        if offset <= 0 or offset >= clip["duration_frames"]:
            self.status.set("Playhead must sit inside the selected clip")
            return
        self.snapshot()
        right = copy.deepcopy(clip)
        right["id"] = f"clip-{uuid.uuid4().hex[:10]}"
        right["name"] = (clip.get("name") or "Clip") + " · B"
        right["start_frame"] = self.current_frame
        right["duration_frames"] = clip["duration_frames"] - offset
        right["source_in_frame"] = int(clip.get("source_in_frame", 0)) + offset
        right["keyframes"] = [{**k, "frame": k["frame"] - offset} for k in clip["keyframes"] if k["frame"] >= offset]
        clip["keyframes"] = [k for k in clip["keyframes"] if k["frame"] < offset]
        clip["duration_frames"] = offset
        track["clips"].append(right)
        self.selected_clip = right["id"]
        self.mark_dirty("Clip split at playhead")
        self.refresh()

    def remove_clip(self):
        found = self.selected()
        if not found:
            return
        self.snapshot()
        found[0]["clips"].remove(found[1])
        self.selected_clip = None
        self.mark_dirty("Clip removed")
        self.refresh()

    def seek(self, frame):
        self.current_frame = max(0, min(max_frame(self.project), int(frame)))
        self.refresh_transport()
        self.draw_timeline()
        self.draw_monitor()

    def seek_key(self, direction):
        found = self.selected()
        if not found or not found[1]["keyframes"]:
            return
        absolute = [found[1]["start_frame"] + item["frame"] for item in found[1]["keyframes"]]
        next_items = [v for v in absolute if v < self.current_frame] if direction < 0 else [v for v in absolute if v > self.current_frame]
        if next_items:
            self.seek(max(next_items) if direction < 0 else min(next_items))

    def toggle_play(self):
        self.playing = not self.playing
        if self.playing:
            self._play_tick()
        elif self._play_after:
            self.after_cancel(self._play_after)
            self._play_after = None
        self.draw_monitor()
        self.status.set("Transport · playing (host video decoder not connected)" if self.playing else "Transport · paused")

    def _play_tick(self):
        if not self.playing:
            return
        self.current_frame += max(1, round(fps_of(self.project) * 0.04))
        if self.current_frame >= max_frame(self.project):
            self.current_frame = 0
        self.refresh_transport()
        self.draw_timeline()
        self.draw_monitor()
        self._play_after = self.after(40, self._play_tick)

    def timeline_press(self, event):
        x, y = self.timeline.canvasx(event.x), self.timeline.canvasy(event.y)
        row_h, gutter, scale, ruler = 45, 128, 2.0, 28
        if y < ruler:
            self.current_frame = max(0, int((x - gutter) / scale))
            self.refresh()
            return
        row = int((y - ruler) // row_h)
        if 0 <= row < len(self.project["tracks"]):
            track = self.project["tracks"][row]
            local_x = x - gutter
            hit = next((c for c in track["clips"] if c["start_frame"] * scale <= local_x <= (c["start_frame"] + c["duration_frames"]) * scale), None)
            if hit:
                self.selected_clip = hit["id"]
                self.drag_state = (hit["id"], event.x, hit["start_frame"], copy.deepcopy(self.project))
                self.current_frame = max(hit["start_frame"], min(hit["start_frame"] + hit["duration_frames"], int(local_x / scale)))
            else:
                self.selected_clip = None
                self.current_frame = max(0, int(local_x / scale))
            self.refresh()

    def timeline_move(self, event):
        if not getattr(self, "drag_state", None):
            return
        clip_id, x0, frame0, _before = self.drag_state
        found = locate_clip(self.project, clip_id)
        if not found:
            return
        pixels = event.x - x0
        frames = round(pixels / 2.0)
        new_start = max(0, frame0 + frames)
        if self.snap.get():
            quantum = max(1, round(fps_of(self.project) / 4))
            new_start = round(new_start / quantum) * quantum
        found[1]["start_frame"] = new_start
        self.draw_timeline()
        self.refresh_transport()

    def timeline_release(self, _event):
        if getattr(self, "drag_state", None):
            clip_id, _x0, frame0, before = self.drag_state
            found = locate_clip(self.project, clip_id)
            moved = bool(found and found[1]["start_frame"] != frame0)
            self.drag_state = None
            if moved:
                self.undo_stack.append(before)
                if len(self.undo_stack) > 30:
                    self.undo_stack.pop(0)
                self.mark_dirty("Timeline clip moved")
            self.refresh()

    def draw_timeline(self):
        if not hasattr(self, "timeline") or not self.timeline.winfo_exists():
            return
        c = self.timeline
        c.delete("all")
        w = max(600, c.winfo_width())
        gutter, ruler, row_h, scale = 128, 28, 45, 2.0
        width = max(w, gutter + (max_frame(self.project) + 48) * scale)
        c.configure(scrollregion=(0, 0, width, ruler + row_h * len(self.project["tracks"]) + 30))
        c.create_rectangle(0, 0, width, ruler, fill=PALETTE["panel2"], outline="")
        c.create_rectangle(0, ruler, gutter, ruler + row_h * len(self.project["tracks"]), fill=PALETTE["panel"], outline="")
        for frame in range(0, max_frame(self.project) + 1, max(1, round(fps_of(self.project) * 2))):
            x = gutter + frame * scale
            c.create_line(x, ruler, x, ruler + row_h * len(self.project["tracks"]), fill=PALETTE["line_soft"])
            c.create_text(x + 4, 14, text=timecode(frame, fps_of(self.project))[3:8], anchor="w", fill=PALETTE["muted"], font=("Consolas", 7))
        for i, track in enumerate(self.project["tracks"]):
            y = ruler + i * row_h
            c.create_rectangle(0, y, width, y + row_h - 1, fill=PALETTE["panel"] if i % 2 == 0 else PALETTE["bg"], outline=PALETTE["line_soft"])
            tint, fill, ink = TRACK_COLOURS[track["kind"]]
            c.create_text(10, y + 16, text=f"{i + 1:02d}  {track['name']}", anchor="w", fill=PALETTE["text"] if track.get("enabled", True) else PALETTE["dim"], font=("Segoe UI", 7, "bold"))
            for clip in track["clips"]:
                x0 = gutter + clip["start_frame"] * scale
                x1 = x0 + clip["duration_frames"] * scale
                top = y + 7
                c.create_rectangle(x0 + 2, top + 2, x1 + 2, y + row_h - 8, fill=PALETTE["shadow"], outline="")
                c.create_polygon(rounded_points(x0, top, x1, y + row_h - 10, 5), fill=fill, outline=tint, smooth=True)
                c.create_line(x0 + 5, top + 1, x1 - 5, top + 1, fill=ink)
                c.create_text(x0 + 8, top + 10, text=clip.get("name", track["kind"]).upper(), anchor="w", fill=ink, font=("Segoe UI", 7, "bold"))
                for key in clip.get("keyframes", []):
                    kx = x0 + key["frame"] * scale
                    ky = y + row_h / 2
                    c.create_polygon(kx, ky - 4, kx + 4, ky, kx, ky + 4, kx - 4, ky, fill=PALETTE["gold_hi"], outline=PALETTE["gold_mid"])
                if clip["id"] == self.selected_clip:
                    c.create_rectangle(x0 - 1, top - 1, x1 + 1, y + row_h - 9, outline=PALETTE["gold_hi"], width=2)
        play_x = gutter + self.current_frame * scale
        c.create_line(play_x, 0, play_x, ruler + row_h * len(self.project["tracks"]), fill=PALETTE["gold_hi"], width=2)
        c.create_polygon(play_x - 5, 0, play_x + 5, 0, play_x, 8, fill=PALETTE["gold"])
        c.xview_moveto(max(0, (play_x - w * 0.45) / max(1, width)))

    def draw_monitor(self):
        if not hasattr(self, "monitor") or not self.monitor.winfo_exists():
            return
        c = self.monitor
        c.delete("all")
        w, h = max(120, c.winfo_width()), max(100, c.winfo_height())
        c.create_rectangle(3, 3, w - 3, h - 3, fill=PALETTE["black"], outline=PALETTE["gold_dark"], width=2)
        c.create_rectangle(8, 8, w - 8, h - 8, outline=PALETTE["line"], width=1)
        for inset in range(14, 30, 5):
            c.create_rectangle(inset, inset, w - inset, h - inset, outline=PALETTE["line_soft"])
        found = next((a for a in self.project["assets"] if a["id"] == self.selected_asset), None)
        displayed = False
        if found and found["kind"] == "image" and Image and ImageTk:
            try:
                from urllib.parse import unquote, urlparse
                uri = found["uri"]
                path = Path(unquote(urlparse(uri).path)) if uri.startswith("file:") else Path(uri)
                image = Image.open(path).convert("RGB")
                image.thumbnail((max(10, w - 64), max(10, h - 64)))
                self.preview_ref = ImageTk.PhotoImage(image)
                c.create_image(w / 2, h / 2, image=self.preview_ref)
                displayed = True
            except (OSError, ValueError):
                pass
        if not displayed:
            c.create_text(w / 2, h / 2 - 8, text="VIDEO DECODER / AUDIO HOST REQUIRED", fill=PALETTE["gold"], font=("Segoe UI", 9, "bold"))
            c.create_text(w / 2, h / 2 + 14, text="Native monitor · still-image preview path", fill=PALETTE["muted"], font=("Segoe UI", 7))
        c.create_text(w - 14, h - 15, text=timecode(self.current_frame, fps_of(self.project)), anchor="e", fill=PALETTE["gold_hi"], font=("Consolas", 8, "bold"))
        if self.playing:
            y = 30 + (self.current_frame * 3) % max(40, h - 60)
            c.create_line(12, y, w - 12, y, fill=mix_colour(PALETTE["gold_dark"], PALETTE["gold_hi"], 0.6), width=1)

    def draw_exposure(self):
        if not hasattr(self, "exposure") or not self.exposure.winfo_exists():
            return
        c = self.exposure
        c.delete("all")
        w, h = max(300, c.winfo_width()), max(200, c.winfo_height())
        c.create_text(16, 16, text="FRAME / EXPOSURE", anchor="w", fill=PALETTE["gold"], font=("Segoe UI", 8, "bold"))
        for i in range(0, 16):
            x = 130 + i * 46
            c.create_line(x, 34, x, h - 12, fill=PALETTE["line_soft"])
            c.create_text(x, 25, text=f"{i * 6:03d}", fill=PALETTE["muted"], font=("Consolas", 7))
        found = self.selected()
        if not found:
            c.create_text(w / 2, h / 2, text="Select a timeline clip to edit its exposure sheet.", fill=PALETTE["muted"], font=("Segoe UI", 9))
            return
        clip = found[1]
        for row, name in enumerate(("GENGA / KEY", "DOUGA / INBETWEEN", "CAMERA / MOTION")):
            y = 58 + row * 52
            c.create_text(12, y + 12, text=name, anchor="w", fill=PALETTE["text"], font=("Segoe UI", 7, "bold"))
            c.create_line(130, y + 12, w - 18, y + 12, fill=PALETTE["line"])
        for key in clip.get("keyframes", []):
            x = 130 + key["frame"] * 46 / 6
            c.create_polygon(x, 58, x + 7, 65, x, 72, x - 7, 65, fill=PALETTE["gold"], outline=PALETTE["gold_hi"])
        c.create_line(130 + (self.current_frame - clip["start_frame"]) * 46 / 6, 38, 130 + (self.current_frame - clip["start_frame"]) * 46 / 6, h - 12, fill=PALETTE["gold_hi"], width=2)
        if hasattr(self, "motion_info"):
            self.motion_info.configure(text=f"CLIP  {clip.get('name', clip['id'])}\nKEYS  {len(clip.get('keyframes', []))}\nLOCAL FRAME  {max(0, self.current_frame - clip['start_frame'])}\n\nPosition / scale / rotation / opacity\nInterpolation metadata: linear · hold · bezier")

    def refresh_media(self):
        if not hasattr(self, "media_list"):
            return
        self.media_list.delete(0, "end")
        query = self.media_search.get().lower()
        filtered = [a for a in self.project["assets"] if query in a["name"].lower()]
        for asset in filtered:
            prefix = {"image": "IMG", "video": "VID", "audio": "AUD", "sequence": "SEQ"}.get(asset["kind"], "FILE")
            self.media_list.insert("end", f"{prefix}  {asset['name']}")
            if asset["id"] == self.selected_asset:
                self.media_list.selection_set("end")
        self.media_count.configure(text=f"{len(self.project['assets'])} ASSETS  ·  LOCAL MEDIA")

    def refresh_inspector(self):
        meta = self.project["project"]
        self.width_var.set(str(meta["width"]))
        self.height_var.set(str(meta["height"]))
        self.fps_var.set(str(round(fps_of(self.project))))
        found = self.selected()
        if found:
            clip = found[1]
            self.clip_label.configure(text=f"{clip.get('name', clip['id'])}\n{found[0]['name']}\n{len(clip['keyframes'])} keyframes")
            self.start_var.set(str(clip["start_frame"]))
            self.length_var.set(str(clip["duration_frames"]))
        else:
            self.clip_label.configure(text="No clip selected")
        if hasattr(self, "project_name"):
            self.project_name.set(meta["name"])

    def refresh_transport(self):
        if hasattr(self, "time_label"):
            self.time_label.configure(text=timecode(self.current_frame, fps_of(self.project)))

    def refresh_layers(self):
        if not hasattr(self, "layer_list"):
            return
        self.layer_list.delete(0, "end")
        for track in reversed(self.project["tracks"]):
            enabled = "●" if track.get("enabled", True) else "○"
            self.layer_list.insert("end", f"{enabled}  {track['name']}  ·  {track['kind']}")
        self.draw_graph()

    def select_layer(self, _event=None):
        rows = self.layer_list.curselection()
        if rows:
            self.selected_layer = rows[0]

    def move_layer(self, direction):
        index = len(self.project["tracks"]) - 1 - self.selected_layer
        target = index + direction
        if not 0 <= target < len(self.project["tracks"]):
            return
        self.snapshot()
        tracks = self.project["tracks"]
        tracks[index], tracks[target] = tracks[target], tracks[index]
        self.selected_layer = len(tracks) - 1 - target
        self.mark_dirty("Compositing layer order changed")
        self.refresh_layers()

    def toggle_layer(self):
        index = len(self.project["tracks"]) - 1 - self.selected_layer
        if not 0 <= index < len(self.project["tracks"]):
            return
        self.snapshot()
        track = self.project["tracks"][index]
        track["enabled"] = not track.get("enabled", True)
        self.mark_dirty("Compositing layer visibility changed")
        self.refresh_layers()

    def draw_graph(self):
        if not hasattr(self, "graph") or not self.graph.winfo_exists():
            return
        c = self.graph
        c.delete("all")
        w, h = max(300, c.winfo_width()), max(240, c.winfo_height())
        for i, track in enumerate(reversed(self.project["tracks"])):
            x, y = 24 + (i % 2) * 22, 32 + i * 88
            tint, fill, ink = TRACK_COLOURS[track["kind"]]
            c.create_rectangle(x + 3, y + 4, w - 24, y + 58, fill=PALETTE["shadow"], outline="")
            c.create_polygon(rounded_points(x, y, w - 28, y + 54, 7), fill=PALETTE["panel2"] if track.get("enabled", True) else PALETTE["bg"], outline=tint, smooth=True)
            c.create_line(x + 8, y + 1, w - 38, y + 1, fill=ink)
            c.create_text(x + 12, y + 27, text=track["name"].upper(), anchor="w", fill=PALETTE["text"], font=("Segoe UI", 8, "bold"))
            c.create_text(w - 42, y + 27, text="ENABLED" if track.get("enabled", True) else "BYPASSED", anchor="e", fill=tint, font=("Segoe UI", 7, "bold"))
            if i < len(self.project["tracks"]) - 1:
                c.create_line(w / 2, y + 59, w / 2, y + 80, fill=PALETTE["muted"], arrow="last")

    def save_brief(self):
        prompt = self.prompt.get("1.0", "end").strip()
        if not prompt:
            messagebox.showwarning("Prompt required", "Enter a shot prompt before saving.", parent=self)
            return
        path = filedialog.asksaveasfilename(parent=self, title="Save generation brief", defaultextension=".json", initialfile="dind-generation-brief.json", filetypes=[("JSON", "*.json")])
        if not path:
            return
        record = {"schema": "dind.generation-brief.v1", "project_id": self.project["project"]["id"], "style": self.style_var.get(), "provider": self.provider_var.get(), "prompt": prompt, "status": "draft", "execution": "not-submitted"}
        Path(path).write_text(json.dumps(record, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        self.status.set("Generation brief saved · no inference job submitted")

    def preflight(self, silent=False):
        errors = validate_project(self.project)
        checks = [
            ("PROJECT MANIFEST", "FAIL" if errors else "PASS"),
            ("RATIONAL TIMEBASE", "PASS" if fps_of(self.project) > 0 else "FAIL"),
            ("MEDIA REGISTRY", "PASS" if isinstance(self.project.get("assets"), list) else "FAIL"),
            ("VIDEO DECODER", "HOST REQUIRED"), ("AUDIO PLAYBACK", "HOST REQUIRED"),
            ("GPU COMPOSITOR", "HOST REQUIRED"), ("ENCODER / MUX", "HOST REQUIRED"),
        ]
        lines = ["DIND DELIVERY PREFLIGHT", "=" * 48, f"Project: {self.project['project']['name']}", f"Frames: 0–{max_frame(self.project)}", ""]
        lines.extend(f"[{state:^14}]  {name}" for name, state in checks)
        lines.extend(["", f"Manifest diagnostics: {len(errors)}"])
        lines.extend(f"  • {item}" for item in errors[:20])
        lines.extend(["", "PROJECT DATA CHECKED; MEDIA MASTER NOT RENDERED", "Configured host required for decode, composition, encoding and mux."])
        if hasattr(self, "report"):
            self.report.configure(state="normal")
            self.report.delete("1.0", "end")
            self.report.insert("1.0", "\n".join(lines))
            self.report.configure(state="disabled")
        if not silent:
            self.status.set("Preflight complete · renderer and codec gates remain host-required")

    def save_delivery(self):
        path = filedialog.asksaveasfilename(parent=self, title="Save delivery manifest", defaultextension=".json", initialfile="dind-delivery-manifest.json", filetypes=[("JSON", "*.json")])
        if not path:
            return
        record = {"schema": "dind.delivery-request.v1", "project_id": self.project["project"]["id"], "format": self.format_var.get(), "frame_range": self.range_var.get(), "resolution": self.size_var.get(), "preflight": "passed" if not validate_project(self.project) else "failed", "render_state": "not-submitted", "host_required": ["video-decoder", "audio-host", "compositor", "encoder", "mux"]}
        Path(path).write_text(json.dumps(record, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        self.status.set("Delivery manifest saved · render not started")

    def refresh(self):
        if not hasattr(self, "media_list"):
            return
        self.refresh_media()
        self.refresh_inspector()
        self.refresh_transport()
        self.draw_timeline()
        self.draw_monitor()
        self.refresh_layers()
        self.draw_exposure()

    def _demo(self):
        self.project = new_project("Neon Blade · Sequence 01")
        self.project["project"].update({"width": 2560, "height": 1440, "duration_frames": 480})
        self.project["assets"] = [
            {"id": "asset-demo-01", "name": "citadel_establishing.png", "kind": "image", "mime_type": "image/png", "size_bytes": 0, "uri": "demo://citadel"},
            {"id": "asset-demo-02", "name": "courier_chase_01.mov", "kind": "video", "mime_type": "video/quicktime", "size_bytes": 0, "uri": "demo://courier"},
            {"id": "asset-demo-03", "name": "atmosphere_ambience.wav", "kind": "audio", "mime_type": "audio/wav", "size_bytes": 0, "uri": "demo://ambience"},
        ]
        self.project["tracks"][0]["clips"] = [{"id": "clip-demo-01", "media_id": "asset-demo-02", "name": "CHASE / MASTER", "kind": "video", "start_frame": 0, "duration_frames": 144, "source_in_frame": 0, "keyframes": [{"frame": 0, "x": 0}, {"frame": 72, "x": 32, "scale_x": 1.12, "scale_y": 1.12}]}]
        self.project["tracks"][1]["clips"] = [{"id": "clip-demo-02", "media_id": "asset-demo-01", "name": "CITADEL / PLATE", "kind": "video", "start_frame": 144, "duration_frames": 144, "source_in_frame": 0, "keyframes": []}]
        self.project["tracks"][2]["clips"] = [{"id": "clip-demo-03", "media_id": "asset-demo-03", "name": "CITY / AMBIENCE", "kind": "audio", "start_frame": 0, "duration_frames": 480, "source_in_frame": 0, "keyframes": []}]
        self.project["tracks"][3]["clips"] = [{"id": "clip-demo-04", "name": "CAMERA PUSH", "kind": "animation", "start_frame": 0, "duration_frames": 144, "source_in_frame": 0, "keyframes": [{"frame": 0}, {"frame": 72, "x": 32, "scale_x": 1.12, "scale_y": 1.12}]}]
        self.selected_clip, self.selected_asset = "clip-demo-01", "asset-demo-02"
        self.current_frame = 36
        self.saved_label.configure(text="● SAVED", fg=PALETTE["green"])

    def close(self):
        self.playing = False
        if self._play_after:
            self.after_cancel(self._play_after)
        self.destroy()


def main():
    args = sys.argv[1:]
    demo = "--demo" in args
    args = [item for item in args if item != "--demo"]
    app = DINDDesktop(project_path=args[0] if args else None, demo=demo)
    app.mainloop()


if __name__ == "__main__":
    main()
