#!/usr/bin/env python3
"""Fast-forward the DSP worktree while keeping the locally imported roster."""
import collections
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

root = Path.cwd().resolve()
def git(*args, capture=False):
    return subprocess.run(["git", "-C", str(root), *args],
                          check=True, stdout=subprocess.PIPE if capture else None)
def read(path):
    return json.loads(path.read_text(encoding="utf-8"))
def write(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n",
                    encoding="utf-8")
def head_json(path):
    return json.loads(git("show", "HEAD:" + path, capture=True).stdout)
def retired(d):
    return (str(d.get("id", "")).casefold() in {"shadow", "shadowsmt"} or
            str(d.get("name", "")).casefold() == "shadow" or
            str(d.get("nocturneSource", {}).get("modelCode", "")).lower() in {"0x84", "0x152"})
def retired_path(name):
    s = name.lower()
    return s.startswith("models/roster2d/shadow/") or s == "models/nocturne/shadowsmt.glb"

if Path(git("rev-parse", "--show-toplevel", capture=True).stdout.decode().strip()).resolve() != root:
    raise SystemExit("Execute na raiz do projeto DSP.")
if git("diff", "--cached", "--name-only", capture=True).stdout.strip():
    raise SystemExit("Há arquivos no stage; preserve-os antes de atualizar.")
catalog_rel = "catalog/demons.json"
manifest_rel = "tests/asset-baseline.json"
catalog = read(root / catalog_rel)
local_manifest = read(root / manifest_rel)
old_manifest = head_json(manifest_rel)
backup_root = Path.home() / "DSP-backups"
backup_root.mkdir(parents=True, exist_ok=True)
backup = Path(tempfile.mkdtemp(prefix="shadow-retirement-", dir=backup_root))
print("Backup:", backup, flush=True)
def save(path):
    p = root / path
    if p.is_file():
        dest = backup / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(p, dest)

overlap = [catalog_rel, manifest_rel]
shadow_definition = "catalog/characters/Shadow.json"
tracked = git("ls-tree", "HEAD", "--", shadow_definition, capture=True).stdout
if tracked:
    overlap.append(shadow_definition)
for path in overlap:
    save(path)
for p in (root / "catalog/characters").glob("*.json"):
    if retired(read(p)):
        save(p.relative_to(root))
report_path = root / "catalog/nocturne-import-report.json"
if report_path.exists():
    save(report_path.relative_to(root))

# Only these overlapping tracked files are temporarily reset. All other
# imported definitions, local animation edits and untracked models stay put.
try:
    git("restore", "--source=HEAD", "--worktree", "--", *overlap)
    git("merge", "--ff-only", "origin/portable/windows-benchmark")
except subprocess.CalledProcessError:
    for path in overlap:
        saved = backup / path
        if saved.exists():
            shutil.copy2(saved, root / path)
        else:
            (root / path).unlink(missing_ok=True)
    raise

# Keep the local roster (including earlier SMT sprite retirements).
catalog["demons"] = [d for d in catalog["demons"] if not retired(d)]
write(root / catalog_rel, catalog)

remaining_models = set()
to_remove = []
for p in sorted((root / "catalog/characters").glob("*.json")):
    d = read(p)
    if retired(d):
        to_remove.append((p, d.get("model", "")))
    else:
        remaining_models.add(d.get("model", ""))

for p, model in to_remove:
    save(p.relative_to(root))
    p.unlink()
    print("REMOVIDO:", p.stem)
    model_path = root / model
    if (model and model not in remaining_models and
        model_path.is_file() and
        model_path.resolve().is_relative_to((root / "models/Nocturne").resolve())):
        save(model_path.relative_to(root))
        model_path.unlink()
        print("MODELO REMOVIDO:", model)

for model in ["models/Nocturne/ShadowSMT.glb"]:
    if model not in remaining_models and (root / model).is_file():
        save(model)
        (root / model).unlink()
shadow_dir = root / "models/Roster2D/Shadow"
if shadow_dir.is_dir():
    dest = backup / "models/Roster2D/Shadow"
    dest.parent.mkdir(parents=True, exist_ok=True)
    shutil.move(str(shadow_dir), str(dest))

if report_path.is_file():
    report = read(report_path)
    rows = report["characters"]
    removed = [x for x in rows if retired(x) or str(x.get("code", "")).lower() in {"84", "152"}]
    rows = [x for x in rows if x not in removed]
    report.update(characters=rows, models=len(rows),
                  profiles=dict(collections.Counter(x["profile"] for x in rows)),
                  replaced=sum(bool(x["replaced"]) for x in rows),
                  new=sum(not x["replaced"] for x in rows))
    report["removedVariants"] = sorted(set(report.get("removedVariants", [])) |
                                      {x["id"] for x in removed})
    report["excluded"] = sorted(set(report.get("excluded", [])) |
                                {"Shadow (0x84, 0x152)"})
    write(report_path, report)

# Keep new upstream hashes and all nonconflicting local manifest changes.
manifest = read(root / manifest_rel)
for name in old_manifest.keys() | local_manifest.keys():
    if name == catalog_rel or retired_path(name):
        continue
    if local_manifest.get(name) != old_manifest.get(name):
        if manifest.get(name) == old_manifest.get(name):
            if name in local_manifest:
                manifest[name] = local_manifest[name]
            else:
                manifest.pop(name, None)
        elif manifest.get(name) != local_manifest.get(name):
            print("Mantido hash upstream:", name)
for name in list(manifest):
    if retired_path(name):
        del manifest[name]
manifest[catalog_rel] = hashlib.sha256((root / catalog_rel).read_bytes()).hexdigest()
write(root / manifest_rel, manifest)
print("Catálogo local preservado. Shadow e ShadowSMT retirados.")
print("Execute a compilação e o CTest.")
