"""DIND Studio — native scene, node-flow and timeline workbench."""
from __future__ import annotations

import json
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

class DINDStudio(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("DIND / Motion Picture Studio")
        self.geometry("1440x900")
        self.minsize(1120, 700)
        self.configure(bg="#0A1118")
        self.project = {"schema": "dind.project.v1", "name": "Untitled Film", "scenes": [
            {"name": "Scene 01 · Opening", "duration": 8.0, "prompt": "Establishing frame — dusk, atmospheric depth."},
            {"name": "Scene 02 · Detail", "duration": 5.0, "prompt": "Close-up — controlled camera movement."},
        ]}
        self.selected = 0
        self.playing = False
        self.playhead = 0.0
        self._build()
        self._refresh_scenes()
        self._draw_viewer()
        self._draw_timeline()
        self._draw_graph()

    def _build(self) -> None:
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure(".", font=("Segoe UI", 10), background="#111C26", foreground="#E7F0F7")
        style.configure("TFrame", background="#0A1118")
        style.configure("Panel.TFrame", background="#111C26", relief="ridge", borderwidth=1)
        style.configure("TLabel", background="#111C26", foreground="#E7F0F7")
        style.configure("Muted.TLabel", foreground="#93A9B9")
        style.configure("Hero.TLabel", background="#0A1118", foreground="#F6FAFD", font=("Segoe UI Semibold", 22))
        style.configure("TButton", background="#1C2B38", foreground="#EAF3F9", padding=(12, 8), bordercolor="#344958")
        style.map("TButton", background=[("active", "#294254"), ("pressed", "#16232D")])
        style.configure("Accent.TButton", background="#56C7D7", foreground="#07151B", padding=(13, 9), font=("Segoe UI Semibold", 10))
        style.map("Accent.TButton", background=[("active", "#8CE2EB"), ("pressed", "#3DA9B8")])
        style.configure("Treeview", background="#0F1A23", fieldbackground="#0F1A23", foreground="#E7F0F7", rowheight=30)
        style.configure("Treeview.Heading", background="#1B2C39", foreground="#A9DDE3", padding=(8, 7), relief="flat")
        style.map("Treeview", background=[("selected", "#194451")], foreground=[("selected", "#FFFFFF")])

        shell = ttk.Frame(self, padding=16)
        shell.pack(fill="both", expand=True)
        head = ttk.Frame(shell)
        head.pack(fill="x", pady=(0, 12))
        ttk.Label(head, text="DIND", style="Hero.TLabel").pack(side="left")
        ttk.Label(head, text="MOTION PICTURE STUDIO   /   SCENE · COMPOSITE · TIME", style="Muted.TLabel").pack(side="left", padx=18, pady=(9, 0))
        ttk.Button(head, text="New", command=self.new_project).pack(side="right")
        ttk.Button(head, text="Open", command=self.open_project).pack(side="right", padx=6)
        ttk.Button(head, text="Save", command=self.save_project).pack(side="right")
        ttk.Button(head, text="Render plan", style="Accent.TButton", command=self.render_plan).pack(side="right", padx=6)

        body = ttk.Frame(shell)
        body.pack(fill="both", expand=True)
        left = ttk.Frame(body, style="Panel.TFrame", padding=12)
        left.pack(side="left", fill="y")
        left.configure(width=230)
        left.pack_propagate(False)
        ttk.Label(left, text="SHOT LIST", font=("Segoe UI Semibold", 11)).pack(anchor="w")
        self.scene_tree = ttk.Treeview(left, show="tree", selectmode="browse", height=18)
        self.scene_tree.pack(fill="both", expand=True, pady=(10, 8))
        self.scene_tree.bind("<<TreeviewSelect>>", self._select_scene)
        ttk.Button(left, text="+ Add scene", command=self.add_scene).pack(fill="x")

        centre = ttk.Frame(body, style="Panel.TFrame", padding=12)
        centre.pack(side="left", fill="both", expand=True, padx=12)
        toolbar = ttk.Frame(centre)
        toolbar.pack(fill="x", pady=(0, 8))
        self.scene_title = ttk.Label(toolbar, text="Scene 01 · Opening", font=("Segoe UI Semibold", 12))
        self.scene_title.pack(side="left")
        ttk.Button(toolbar, text="Node graph", command=self.show_graph).pack(side="right")
        ttk.Button(toolbar, text="Preview", command=self.toggle_preview).pack(side="right", padx=6)
        self.viewer = tk.Canvas(centre, height=420, bg="#070D13", highlightthickness=0)
        self.viewer.pack(fill="both", expand=True)
        self.viewer.bind("<Configure>", lambda _event: self._draw_viewer())
        footer = ttk.Frame(centre)
        footer.pack(fill="x", pady=(9, 0))
        self.time_label = ttk.Label(footer, text="00:00.000", style="Muted.TLabel")
        self.time_label.pack(side="left")
        self.prompt = tk.Text(footer, height=3, wrap="word", bg="#0C1720", fg="#DDEAF2", insertbackground="#56C7D7",
                              relief="flat", padx=10, pady=8, font=("Segoe UI", 9))
        self.prompt.pack(side="left", fill="x", expand=True, padx=(12, 0))
        self.prompt.bind("<FocusOut>", self._save_prompt)

        right = ttk.Frame(body, style="Panel.TFrame", padding=14)
        right.pack(side="left", fill="y")
        right.configure(width=260)
        right.pack_propagate(False)
        ttk.Label(right, text="SHOT INSPECTOR", font=("Segoe UI Semibold", 11)).pack(anchor="w")
        for label, value in (("FORMAT", "3840 × 2160"), ("FRAME RATE", "24 fps"), ("COLOR PIPELINE", "ACEScg"), ("DELIVERY", "Local review")):
            card = ttk.Frame(right, style="Panel.TFrame", padding=9)
            card.pack(fill="x", pady=(10, 0))
            ttk.Label(card, text=label, style="Muted.TLabel").pack(anchor="w")
            ttk.Label(card, text=value, font=("Segoe UI Semibold", 10)).pack(anchor="w", pady=(3, 0))
        ttk.Separator(right).pack(fill="x", pady=14)
        ttk.Label(right, text="PIPELINE", style="Muted.TLabel").pack(anchor="w")
        self.graph = tk.Canvas(right, height=220, bg="#0B1620", highlightthickness=0)
        self.graph.pack(fill="x", pady=(8, 0))

        timeline = ttk.Frame(shell, style="Panel.TFrame", padding=10)
        timeline.pack(fill="x", pady=(12, 0))
        ttk.Label(timeline, text="TIMELINE  /  EDIT DECISION LIST", style="Muted.TLabel").pack(anchor="w")
        self.timeline = tk.Canvas(timeline, height=126, bg="#0B151E", highlightthickness=0)
        self.timeline.pack(fill="x", pady=(7, 0))
        self.timeline.bind("<Button-1>", self._seek)
        self.status = ttk.Label(shell, text="LOCAL PROJECT · NO REMOTE GENERATION REQUESTS", style="Muted.TLabel")
        self.status.pack(anchor="w", pady=(10, 0))

    def _refresh_scenes(self) -> None:
        self.scene_tree.delete(*self.scene_tree.get_children())
        for index, scene in enumerate(self.project["scenes"]):
            self.scene_tree.insert("", "end", iid=str(index), text=scene["name"])
        if self.project["scenes"]:
            self.scene_tree.selection_set(str(self.selected))
            self._load_selected()

    def _load_selected(self) -> None:
        if not self.project["scenes"]:
            return
        scene = self.project["scenes"][self.selected]
        self.scene_title.configure(text=scene["name"])
        self.prompt.delete("1.0", "end")
        self.prompt.insert("1.0", scene.get("prompt", ""))
        self._draw_viewer()
        self._draw_timeline()

    def _select_scene(self, _event=None) -> None:
        selected = self.scene_tree.selection()
        if selected:
            self._save_prompt()
            self.selected = int(selected[0])
            self._load_selected()

    def _save_prompt(self, _event=None) -> None:
        if self.project["scenes"] and hasattr(self, "prompt"):
            self.project["scenes"][self.selected]["prompt"] = self.prompt.get("1.0", "end-1c")

    def add_scene(self) -> None:
        self._save_prompt()
        number = len(self.project["scenes"]) + 1
        self.project["scenes"].append({"name": f"Scene {number:02d} · New shot", "duration": 6.0, "prompt": ""})
        self.selected = len(self.project["scenes"]) - 1
        self._refresh_scenes()

    def _draw_viewer(self) -> None:
        if not hasattr(self, "viewer"):
            return
        c = self.viewer
        c.delete("all")
        w, h = max(640, c.winfo_width()), max(320, c.winfo_height())
        for y in range(0, h, 5):
            shade = 12 + int(12 * y / h)
            c.create_rectangle(0, y, w, y + 5, fill=f"#{shade:02x}{shade+7:02x}{shade+15:02x}", outline="")
        c.create_rectangle(18, 18, w-18, h-18, outline="#496676", width=2)
        c.create_rectangle(24, 24, w-24, h-24, outline="#182D3B", width=1)
        horizon = int(h * 0.63)
        c.create_polygon(24, horizon, w*0.28, h*0.30, w*0.48, h*0.57, w*0.72, h*0.23, w-24, horizon,
                         fill="#203C4B", outline="#5AA0AE", width=2)
        c.create_polygon(24, h-24, 24, horizon, w*0.32, h*0.72, w*0.52, h*0.58, w*0.72, h*0.79, w-24, horizon, w-24, h-24,
                         fill="#101E2B", outline="")
        c.create_oval(w*0.72, h*0.20, w*0.81, h*0.35, fill="#5AC1D0", outline="")
        c.create_line(w*0.5, 24, w*0.5, h-24, fill="#416173", dash=(3, 7))
        c.create_line(24, h*0.5, w-24, h*0.5, fill="#416173", dash=(3, 7))
        c.create_text(38, 38, text="DIND  /  VIEWER", anchor="nw", fill="#A7DCE3", font=("Segoe UI", 9, "bold"))
        scene = self.project["scenes"][self.selected] if self.project["scenes"] else {"name": "No scene"}
        c.create_text(38, h-40, text=scene["name"], anchor="sw", fill="#FFFFFF", font=("Segoe UI Semibold", 13))
        c.create_text(w-38, 38, text="LOCAL PREVIS  ·  FRAME 0001", anchor="ne", fill="#8EA9B8", font=("Cascadia Mono", 8))

    def _draw_timeline(self) -> None:
        if not hasattr(self, "timeline"):
            return
        c = self.timeline
        c.delete("all")
        w = max(600, c.winfo_width())
        c.create_rectangle(0, 0, w, 126, fill="#0B151E", outline="")
        for i in range(9):
            x = 110 + i * (w - 130) / 8
            c.create_line(x, 10, x, 120, fill="#213745")
            c.create_text(x, 8, text=f"{i*5:02d}s", anchor="n", fill="#7895A6", font=("Cascadia Mono", 8))
        y = 38
        for index, scene in enumerate(self.project["scenes"]):
            x1 = 110 + index * 150
            x2 = x1 + max(110, min(210, scene.get("duration", 6.0) * 16))
            c.create_rectangle(x1, y, min(x2, w-8), y+28, fill="#204957" if index == self.selected else "#1B303F", outline="#56C7D7" if index == self.selected else "#405C6B", width=2 if index == self.selected else 1)
            c.create_text(x1+8, y+14, text=scene["name"][:18], anchor="w", fill="#EAF7F8", font=("Segoe UI", 8))
            y += 36
            if y > 112: break
        px = 110 + self.playhead * 16
        c.create_line(px, 20, px, 122, fill="#F27BAA", width=2)

    def _draw_graph(self) -> None:
        c = self.graph
        c.delete("all")
        nodes = [("INGEST", 14, 18), ("COMPOSE", 14, 70), ("RENDER", 14, 122), ("REVIEW", 14, 174)]
        for index, (name, x, y) in enumerate(nodes):
            if index:
                c.create_line(82, y-27, 82, y-5, fill="#56C7D7", width=2)
            c.create_rectangle(x, y, 150, y+30, fill="#1B3442", outline="#56C7D7")
            c.create_text(82, y+15, text=name, fill="#E9F6F8", font=("Segoe UI", 8, "bold"))

    def _seek(self, event) -> None:
        self.playhead = max(0.0, min(30.0, (event.x - 110) / 16))
        self.time_label.configure(text=f"{int(self.playhead//60):02d}:{int(self.playhead)%60:02d}.{int(self.playhead*1000)%1000:03d}")
        self._draw_timeline()

    def toggle_preview(self) -> None:
        self.playing = not self.playing
        self.status.configure(text="LOCAL PREVIEW CLOCK RUNNING" if self.playing else "LOCAL PREVIEW PAUSED")
        if self.playing:
            self._tick()

    def _tick(self) -> None:
        if not self.playing:
            return
        self.playhead = (self.playhead + 0.04) % 30.0
        self.time_label.configure(text=f"{int(self.playhead//60):02d}:{int(self.playhead)%60:02d}.{int(self.playhead*1000)%1000:03d}")
        self._draw_timeline()
        self.after(40, self._tick)

    def new_project(self) -> None:
        self.playing = False
        self.project = {"schema": "dind.project.v1", "name": "Untitled Film", "scenes": []}
        self.selected = 0
        self._refresh_scenes()
        self._draw_viewer()
        self._draw_timeline()
        self.status.configure(text="NEW LOCAL PROJECT")

    def open_project(self) -> None:
        path = filedialog.askopenfilename(title="Open DIND project", filetypes=(("DIND project", "*.dind.json"), ("JSON", "*.json")))
        if not path: return
        try:
            candidate = json.loads(Path(path).read_text(encoding="utf-8"))
            if candidate.get("schema") != "dind.project.v1" or not isinstance(candidate.get("scenes"), list):
                raise ValueError("Unsupported DIND project schema.")
            self.project = candidate
            self.selected = 0
            self._refresh_scenes()
            self.status.configure(text=f"OPENED  ·  {Path(path).name}")
        except (OSError, json.JSONDecodeError, ValueError, AttributeError) as error:
            messagebox.showerror("Open failed", str(error), parent=self)

    def save_project(self) -> None:
        self._save_prompt()
        path = filedialog.asksaveasfilename(title="Save DIND project", defaultextension=".dind.json", filetypes=(("DIND project", "*.dind.json"),))
        if not path: return
        try:
            Path(path).write_text(json.dumps(self.project, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
            self.status.configure(text=f"SAVED  ·  {Path(path).name}")
        except OSError as error:
            messagebox.showerror("Save failed", str(error), parent=self)

    def render_plan(self) -> None:
        self._save_prompt()
        total = sum(float(scene.get("duration", 0)) for scene in self.project["scenes"])
        messagebox.showinfo("Render plan", f"Project: {self.project['name']}\nScenes: {len(self.project['scenes'])}\nPlanned duration: {total:.1f} s\n\nThis creates no render and sends no remote generation request.", parent=self)

    def show_graph(self) -> None:
        messagebox.showinfo("Pipeline graph", "Ingest → Compose → Render → Review\n\nThe graph is a native visual map of this local workflow; rendering services are not invoked.", parent=self)

if __name__ == "__main__":
    DINDStudio().mainloop()
