#!/usr/bin/env python3
"""DSP character catalog editor (Phase 9.6 foundation).

Edits catalog/characters/*.json without changing the runtime or asset files.
Requires Python 3.10+ and Tk (normally included with Windows Python).
"""
from __future__ import annotations

import json
import os
import tempfile
import tkinter as tk
from pathlib import Path
from tkinter import messagebox, ttk

ROOT = Path(__file__).resolve().parents[1]
CATALOG = (ROOT / "catalog" / "characters").resolve()
REQUIRED = {
    "id": str, "name": str, "race": str, "minLevel": int,
    "baseStats": dict, "affinities": dict, "skills": list,
}


def validate_character(data: object, expected_id: str) -> list[str]:
    errors: list[str] = []
    if not isinstance(data, dict):
        return ["Top-level JSON must be an object."]
    for key, kind in REQUIRED.items():
        if key not in data:
            errors.append(f"Missing required field: {key}")
        elif not isinstance(data[key], kind) or (kind is int and isinstance(data[key], bool)):
            errors.append(f"{key} must be {kind.__name__}.")
    if data.get("id") != expected_id:
        errors.append(f"id must remain {expected_id!r}; use a separate file to add a character.")
    if "targetHeightPx" in data and (type(data["targetHeightPx"]) is not int or not 48 <= data["targetHeightPx"] <= 260):
        errors.append("targetHeightPx must be an integer between 48 and 260.")
    size = data.get("size", 1)
    if type(size) not in (int, float) or not .25 <= size <= 3:
        errors.append("size must be a number between 0.25 and 3.")
    if type(data.get("airborne", False)) is not bool:
        errors.append("airborne must be true or false.")
    if data.get("sex", "object") not in ("male", "female", "object"):
        errors.append("sex must be male, female or object.")
    stats = data.get("baseStats")
    if isinstance(stats, dict):
        for key, value in stats.items():
            if not isinstance(value, int) or isinstance(value, bool) or value < 0:
                errors.append(f"baseStats.{key} must be a non-negative integer.")
    if isinstance(data.get("minLevel"), int) and not isinstance(data.get("minLevel"), bool):
        if data["minLevel"] < 1:
            errors.append("minLevel must be at least 1.")
    if isinstance(data.get("skills"), list):
        for i, skill in enumerate(data["skills"]):
            if not isinstance(skill, dict) or not isinstance(skill.get("name"), str):
                errors.append(f"skills[{i}] must be an object with a string name.")
                break
    return errors


class CharacterEditor(tk.Tk):
    def __init__(self) -> None:
        super().__init__()
        self.title("DSP — Editor de fichas (9.6)")
        self.geometry("1120x760")
        self.minsize(800, 520)
        self.current_path: Path | None = None
        self.current_id: str | None = None
        self.dirty = False

        outer = ttk.Panedwindow(self, orient=tk.HORIZONTAL)
        outer.pack(fill=tk.BOTH, expand=True, padx=8, pady=8)
        left = ttk.Frame(outer, width=260)
        right = ttk.Frame(outer)
        outer.add(left, weight=1)
        outer.add(right, weight=4)

        ttk.Label(left, text="Personagens do catálogo").pack(anchor="w")
        self.filter_var = tk.StringVar()
        self.filter_var.trace_add("write", lambda *_: self.refresh_list())
        ttk.Entry(left, textvariable=self.filter_var).pack(fill=tk.X, pady=(4, 6))
        self.listbox = tk.Listbox(left, exportselection=False)
        self.listbox.pack(fill=tk.BOTH, expand=True)
        self.listbox.bind("<<ListboxSelect>>", self.select_character)
        ttk.Button(left, text="Recarregar catálogo", command=self.refresh_list).pack(fill=tk.X, pady=(6, 0))

        toolbar = ttk.Frame(right)
        toolbar.pack(fill=tk.X, pady=(0, 6))
        ttk.Button(toolbar, text="Altura / voo / sexo", command=self.edit_properties).pack(side=tk.LEFT, padx=(0,6))
        ttk.Button(toolbar, text="Validar JSON", command=self.validate).pack(side=tk.LEFT)
        ttk.Button(toolbar, text="Salvar ficha", command=self.save).pack(side=tk.LEFT, padx=6)
        self.status = ttk.Label(toolbar, text="Selecione uma ficha.")
        self.status.pack(side=tk.LEFT, padx=8)

        self.editor = tk.Text(right, wrap="none", undo=True, font=("Consolas", 10))
        ybar = ttk.Scrollbar(right, orient=tk.VERTICAL, command=self.editor.yview)
        xbar = ttk.Scrollbar(right, orient=tk.HORIZONTAL, command=self.editor.xview)
        self.editor.configure(yscrollcommand=ybar.set, xscrollcommand=xbar.set)
        self.editor.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
        ybar.pack(side=tk.RIGHT, fill=tk.Y)
        xbar.pack(side=tk.BOTTOM, fill=tk.X)
        self.editor.bind("<<Modified>>", self.mark_dirty)
        self.protocol("WM_DELETE_WINDOW", self.close)
        self.refresh_list()

    def refresh_list(self) -> None:
        query = self.filter_var.get().casefold()
        self.paths = sorted(CATALOG.glob("*.json"))
        self.listbox.delete(0, tk.END)
        self.visible_paths = [p for p in self.paths if query in p.stem.casefold()]
        for path in self.visible_paths:
            self.listbox.insert(tk.END, path.stem)

    def mark_dirty(self, _event=None) -> None:
        if self.editor.edit_modified():
            self.dirty = True
            self.status.configure(text="Alterações não salvas")
            self.editor.edit_modified(False)

    def confirm_discard(self) -> bool:
        if not self.dirty:
            return True
        return messagebox.askyesno("Alterações pendentes", "Descartar as alterações não salvas?")

    def select_character(self, _event=None) -> None:
        selection = self.listbox.curselection()
        if not selection:
            return
        path = self.visible_paths[selection[0]]
        if path == self.current_path:
            return
        if not self.confirm_discard():
            return
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            messagebox.showerror("Não foi possível abrir", str(exc))
            return
        self.current_path = path
        self.current_id = path.stem
        self.editor.delete("1.0", tk.END)
        self.editor.insert("1.0", json.dumps(data, ensure_ascii=False, indent=2) + "\n")
        self.editor.edit_modified(False)
        self.dirty = False
        self.status.configure(text=path.name)

    def parsed(self):
        if self.current_path is None or self.current_id is None:
            raise ValueError("Selecione uma ficha primeiro.")
        raw = self.editor.get("1.0", "end-1c")
        try:
            data = json.loads(raw)
        except json.JSONDecodeError as exc:
            raise ValueError(f"JSON inválido na linha {exc.lineno}, coluna {exc.colno}: {exc.msg}") from exc
        # Normalize retired values on save; do not guess male or female.
        if isinstance(data, dict) and data.get("sex", "object") in ("sexless", "unspecified"):
            data["sex"] = "object"
        errors = validate_character(data, self.current_id)
        if errors:
            raise ValueError("\n".join(errors))
        return data

    def edit_properties(self) -> None:
        # Read the current text rather than the file, so uncommitted changes
        # to skills, animations and arbitrary additional JSON fields survive.
        if self.current_path is None:
            messagebox.showerror("Propriedades", "Selecione uma ficha primeiro.")
            return
        try:
            data = json.loads(self.editor.get("1.0", "end-1c"))
            if not isinstance(data, dict):
                raise ValueError("A ficha precisa ser um objeto JSON.")
        except (ValueError, json.JSONDecodeError) as exc:
            messagebox.showerror("JSON inválido", str(exc))
            return

        dialog = tk.Toplevel(self)
        dialog.title("Propriedades do personagem")
        dialog.transient(self)
        dialog.resizable(False, False)
        panel = ttk.Frame(dialog, padding=16)
        panel.pack(fill=tk.BOTH, expand=True)
        size_var = tk.StringVar(value=str(data.get("targetHeightPx", 140)))
        flight_var = tk.BooleanVar(value=data.get("airborne", False) is True)
        choices = {"Macho": "male", "Fêmea": "female", "Objeto": "object"}
        sex_var = tk.StringVar(value=next(
            (label for label, value in choices.items() if value == data.get("sex")),
            "Objeto"))
        ttk.Label(panel, text="Altura (48–260 px):").grid(row=0, column=0, sticky="w", pady=6)
        size_input = ttk.Spinbox(panel, from_=48, to=260, increment=1,
                                 textvariable=size_var, width=12)
        size_input.grid(row=0, column=1, sticky="ew")
        ttk.Checkbutton(panel, text="Voa / flutua (sem queda normal)",
                        variable=flight_var).grid(row=1, column=0, columnspan=2, sticky="w", pady=6)
        ttk.Label(panel, text="Sexo:").grid(row=2, column=0, sticky="w", pady=6)
        ttk.Combobox(panel, textvariable=sex_var, values=list(choices),
                     state="readonly", width=20).grid(row=2, column=1, sticky="ew")
        ttk.Label(panel, text="Aplicar modifica o JSON; Salvar ficha grava o arquivo.",
                  wraplength=330).grid(row=3, column=0, columnspan=2, sticky="w", pady=(8,12))

        def apply():
            try:
                size = int(size_var.get())
                if not 48 <= size <= 260:
                    raise ValueError("A altura precisa ser um inteiro entre 48 e 260 pixels.")
            except ValueError as exc:
                messagebox.showerror("Tamanho inválido", str(exc), parent=dialog)
                return
            data.pop("size", None)
            data.update(targetHeightPx=size, airborne=flight_var.get(), sex=choices[sex_var.get()])
            self.editor.delete("1.0", tk.END)
            self.editor.insert("1.0", json.dumps(data, ensure_ascii=False, indent=2) + "\n")
            self.dirty = True
            self.status.configure(text="Alterações não salvas")
            dialog.destroy()

        buttons = ttk.Frame(panel)
        buttons.grid(row=4, column=0, columnspan=2, sticky="e")
        ttk.Button(buttons, text="Cancelar", command=dialog.destroy).pack(side=tk.LEFT, padx=6)
        ttk.Button(buttons, text="Aplicar ao JSON", command=apply).pack(side=tk.LEFT)
        dialog.grab_set()
        size_input.focus_set()

    def validate(self) -> bool:
        try:
            self.parsed()
        except ValueError as exc:
            messagebox.showerror("Validação falhou", str(exc))
            self.status.configure(text="JSON inválido")
            return False
        self.status.configure(text="JSON válido")
        messagebox.showinfo("Validação", "Ficha válida. Nenhum arquivo foi alterado.")
        return True

    def save(self) -> None:
        try:
            data = self.parsed()
        except ValueError as exc:
            messagebox.showerror("Não foi possível salvar", str(exc))
            return
        assert self.current_path is not None
        target = self.current_path.resolve()
        if target.parent != CATALOG or target.suffix != ".json":
            messagebox.showerror("Caminho recusado", "A ficha precisa permanecer em catalog/characters.")
            return
        payload = json.dumps(data, ensure_ascii=False, indent=2) + "\n"
        fd, temp_name = tempfile.mkstemp(prefix=target.name + ".", suffix=".tmp", dir=CATALOG)
        try:
            with os.fdopen(fd, "w", encoding="utf-8", newline="\n") as stream:
                stream.write(payload)
                stream.flush()
                os.fsync(stream.fileno())
            os.replace(temp_name, target)
        except OSError as exc:
            try:
                os.unlink(temp_name)
            except OSError:
                pass
            messagebox.showerror("Falha ao salvar", str(exc))
            return
        self.dirty = False
        self.status.configure(text=f"Salvo: {target.name}")
        messagebox.showinfo("Salvo", f"Ficha salva em:\n{target.relative_to(ROOT)}")

    def close(self) -> None:
        if self.confirm_discard():
            self.destroy()


if __name__ == "__main__":
    if not CATALOG.is_dir():
        raise SystemExit(f"Catálogo não encontrado: {CATALOG}")
    CharacterEditor().mainloop()
