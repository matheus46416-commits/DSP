#!/usr/bin/env python3
"""Remove retired Nocturne species from a locally imported roster."""
import collections
import hashlib
import json
from pathlib import Path
import shutil
import tempfile

ROOT = Path(__file__).resolve().parents[1]
CODES = {"b2", "101", "126", "127", "128", "88", "89"}
IDS = {"phantom", "spectersmt", "mouryo", "moryo", "willowisp"}
NOTICES = {"Phantom (0xb2)", "Specter (0x101, 0x126, 0x127, 0x128)", "Mou-Ryo (0x88)", "Will o' Wisp (0x89)"}

def read(path):
    return json.loads(path.read_text(encoding="utf-8"))

def retired(d):
    ident = "".join(c for c in str(d.get("id", "")).casefold() if c.isalnum())
    name = str(d.get("name", "")).casefold()
    if "".join(c for c in name if c.isalnum())=="willowisp": return True
    code = str(d.get("nocturneSource", {}).get("modelCode", d.get("code", ""))).lower().removeprefix("0x")
    model = str(d.get("model", "")).lower()
    return ident in IDS or code in CODES or (
        (name in {"specter", "phantom", "mou-ryo", "mouryo", "moryo"}) and model.startswith("models/nocturne/")
    )

def main(root=ROOT):
    chars = root / "catalog/characters"
    active = [(p, read(p)) for p in sorted(chars.glob("*.json"))]
    removed = [(p, d) for p, d in active if retired(d)]
    kept = [d for p, d in active if not retired(d)]
    referenced = {d.get(k) for d in kept for k in ("model", "portrait", "clipPath")}
    for d in kept:
        for gear in d.get("gearProgression", []):
            referenced.update(gear.get(k) for k in ("model","texture","skin"))
    removals = {p for p, d in removed}
    ids = {d["id"] for p,d in removed}
    candidates = {d.get(k) for p,d in removed for k in ("model","portrait")}
    candidates.update({"models/Nocturne/Phantom.glb", "models/Nocturne/SpecterSMT.glb", "models/Nocturne/MouRyo.glb", "models/Nocturne/WillOWisp.glb", "models/Nocturne/Willowisp.glb"})
    for model in candidates - referenced - {None, ""}:
        p = root / model
        if p.is_file() and (p.resolve().is_relative_to((root/"models/Nocturne").resolve()) or
                p.resolve().is_relative_to((root/"catalog/portraits").resolve())):
            removals.add(p)
    updates = {}
    catalog = root/"catalog/demons.json"
    if catalog.exists():
        doc=read(catalog)
        rows=doc["demons"]
        doc["demons"]=[d for d in rows if not retired(d)]
        if len(doc["demons"])!=len(rows): updates[catalog]=doc
    report_path=root/"catalog/nocturne-import-report.json"
    if report_path.exists():
        report=read(report_path)
        rows=report["characters"]
        gone=[d for d in rows if retired(d)]
        ids.update(d["id"] for d in gone)
        report["characters"]=[d for d in rows if not retired(d)]
        report.update(models=len(report["characters"]),
                      profiles=dict(collections.Counter(x["profile"] for x in report["characters"])),
                      replaced=sum(bool(x["replaced"]) for x in report["characters"]),
                      new=sum(not x["replaced"] for x in report["characters"]))
        report["excluded"]=sorted(set(report.get("excluded",[]))|NOTICES)
        report["removedVariants"]=sorted(set(report.get("removedVariants",[]))|ids)
        if gone or report!=read(report_path): updates[report_path]=report
    manifest_path=root/"tests/asset-baseline.json"
    def encode(d): return (json.dumps(d,ensure_ascii=False,indent=2)+"\n").encode()
    if manifest_path.exists():
        manifest=read(manifest_path)
        original=dict(manifest)
        for p in removals: manifest.pop(p.relative_to(root).as_posix(),None)
        for p,d in updates.items():
            key=p.relative_to(root).as_posix()
            if key in manifest: manifest[key]=hashlib.sha256(encode(d)).hexdigest()
        if manifest!=original: updates[manifest_path]=manifest
    if not removals and not updates:
        print("Personagens retirados já estão ausentes.")
        return
    backup_root=Path.home()/"DSP-backups"
    backup_root.mkdir(parents=True,exist_ok=True)
    backup=Path(tempfile.mkdtemp(prefix="nocturne-retirement-",dir=backup_root))
    for p in sorted(removals|set(updates)):
        dest=backup/p.relative_to(root)
        dest.parent.mkdir(parents=True,exist_ok=True)
        shutil.copy2(p,dest)
    for p in sorted(removals):
        p.unlink()
        print("REMOVIDO:",p.relative_to(root))
    for p,d in updates.items(): p.write_bytes(encode(d))
    print("Backup fora do projeto:",backup)
    print("Spectre de Doom e demais fichas preservados.")

if __name__=="__main__":
    main()
