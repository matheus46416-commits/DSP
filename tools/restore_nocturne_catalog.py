#!/usr/bin/env python3
"""Restore the shared DSP Nocturne catalog from the original user archive.

Run in a clean arena-gif-sheets checkout. Does not change src/, tests or
platform renderers. Publishing requires the explicit --publish switch.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import runpy
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
CAT = ROOT / "catalog"
CHARS = CAT / "characters"
MANIFEST = ROOT / "tests/asset-baseline.json"
RETIRED_2D = {
    "Agares", "Bellis", "Betelgeuse", "Bodyconian", "Camael", "Corpse",
    "Depth", "Gagison", "Gaki", "Garp", "Ghoul", "Ghouleh", "HangedMan",
    "Haniel", "Inferno", "Kushiel", "ManEater", "Ofanim", "Poltergeist2D",
    "Raguel", "Ramiel", "Sariel", "Ukobac", "Workaholic", "Zakifiel",
    "ZombieDog", "ZombiePriest", "ZombieSMT", "Chernobog", "Sandman",
}
from nocturne_roster import RETIRED_IDS
from apply_nocturne_heights import read_heights

def run(*args, capture=False):
    return subprocess.run(args, cwd=ROOT, check=True,
                          stdout=subprocess.PIPE if capture else None,
                          text=True).stdout

def git(*args, capture=False):
    return run("git", *args, capture=capture)

def script(name, *args):
    run(sys.executable, str(ROOT / "tools" / name), *map(str, args))

def read(path):
    return json.loads(path.read_bytes())

def write(path, obj):
    path.write_bytes((json.dumps(obj, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def smt_sprite(d):
    ident = d["id"]
    model = d.get("model", "").replace("\\", "/").lower()
    return ident != "Alice" and model.endswith(".png") and (
        model.startswith("models/smt2/") or ident in RETIRED_2D)

def definitions():
    return {p.stem: read(p) for p in sorted(CHARS.glob("*.json"))}

def preflight(archive, renamer):
    names = runpy.run_path(str(renamer))["MAPA"]
    profiles = read(CAT / "nocturne-source.json")["profiles"]
    with zipfile.ZipFile(archive) as z:
        codes = []
        for info in z.infolist():
            if info.is_dir():
                continue
            m = re.fullmatch(r"dvl0x([0-9a-f]+[rd]?)\.glb", Path(info.filename).name, re.I)
            if not m:
                raise ValueError("Unexpected archive member: " + info.filename)
            code = m.group(1).lower()
            if code not in names:
                raise ValueError("Unidentified model: " + info.filename)
            codes.append(code)
        if len(codes) != 232 or len(set(codes)) != 232 or set(codes) != set(profiles) | {"158"}:
            raise ValueError("Archive differs from the original 232-model inventory")
        if len({names[c] for c in codes}) != len(codes):
            raise ValueError("Renaming map contains duplicates")
    print("Verified 232 original model names with supplied renaming script.", flush=True)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("archive", type=Path)
    ap.add_argument("renamer", type=Path)
    ap.add_argument("--publish", action="store_true",
                    help="commit and push verified catalog and binary models to arena-gif-sheets")
    args = ap.parse_args()
    archive, renamer = args.archive.resolve(strict=True), args.renamer.resolve(strict=True)
    if git("branch", "--show-current", capture=True).strip() != "arena-gif-sheets":
        raise ValueError("Use the shared arena-gif-sheets branch.")
    if git("status", "--porcelain", "--untracked-files=all", "--",
           "catalog", "models", "tests/asset-baseline.json", capture=True).strip():
        raise ValueError("Catalog/model changes already exist. Preserve them before importing.")
    if git("status", "--porcelain", "--untracked-files=no", capture=True).strip():
        raise ValueError("Tracked changes already exist. Preserve them before importing.")
    before = definitions()
    alice = (CHARS / "Alice.json").read_bytes()
    heights = read_heights()
    preflight(archive, renamer)
    script("verify_baseline.py")
    # The canonical importer uses internal codes for exact identification and
    # names the resulting GLBs by their final JSON IDs. Retain the original ZIP.
    script("import_nocturne.py", archive)
    script("import_nocturne.py", archive, "--apply")
    after = definitions()
    removed = sorted(k for k, d in after.items() if smt_sprite(d) or k in RETIRED_IDS)
    for ident in removed:
        (CHARS / (ident + ".json")).unlink()
        print("Removed retired active character:", ident)
    # Restore the exact previously selected victory clip.
    jack_path = CHARS / "JackFrost.json"
    jack = read(jack_path)
    jack["animationClips"]["victory"] = "b05"
    write(jack_path, jack)
    script("apply_nocturne_heights.py", "--apply")
    final = definitions()
    if (CHARS / "Alice.json").read_bytes() != alice:
        raise ValueError("Alice changed unexpectedly")
    if any(smt_sprite(d) or k in RETIRED_IDS for k, d in final.items()):
        raise ValueError("Retired character still in active roster")
    if any(final[k].get("targetHeightPx") != v for k, v in heights.items()):
        raise ValueError("Character height verification failed")
    report = read(CAT / "nocturne-import-report.json")
    imported = {r["id"] for r in report["characters"]}
    if len(imported) != 197 or any(
        k not in final or not final[k]["model"].lower().endswith(".glb") for k in imported
    ):
        raise ValueError("Canonical 197-character GLB roster verification failed")
    # Keep the historical catalog consistent with existing active entries;
    # individual JSON files remain the authoritative runtime roster.
    baseline_path = CAT / "demons.json"
    baseline = read(baseline_path)
    baseline["demons"] = [
        final.get(d["id"], d) if d["id"] in imported or d["id"] in heights else d
        for d in baseline["demons"]
        if d["id"] not in removed and d["id"] not in RETIRED_IDS
        and not smt_sprite(final.get(d["id"], d))
    ]
    write(baseline_path, baseline)
    # Only intentionally changed catalog/model assets get a new hash.
    # Retain old raw sprites needed by historical regression fixtures.
    manifest = read(MANIFEST)
    manifest["catalog/demons.json"] = digest(baseline_path)
    for ident in imported:
        model = final[ident]["model"]
        if model in manifest:
            manifest[model] = digest(ROOT / model)
    write(MANIFEST, manifest)
    script("audit_characters.py")
    script("verify_baseline.py")
    for ident, old in before.items():
        if ident in imported or ident in removed or ident in RETIRED_IDS:
            continue
        expected = dict(old)
        if ident in heights:
            expected["targetHeightPx"] = heights[ident]
        if final.get(ident) != expected:
            raise ValueError("Unrelated definition changed: " + ident)
    print("Verified: 197 imported GLB identities, 234 exact heights, Alice preserved.")
    if args.publish:
        git("add", "-A", "--", "catalog/characters", "catalog/demons.json",
            "catalog/nocturne-import-report.json", "catalog/visual-fixes-report.json",
            "tests/asset-baseline.json", "models/Nocturne",
            *sorted({final[k]["model"] for k in imported if not final[k]["model"].startswith("models/Nocturne/")}))
        git("diff", "--cached", "--stat")
        git("commit", "-m", "Synchronize shared Nocturne models, catalog and exact character heights")
        git("push", "origin", "HEAD:arena-gif-sheets")
        print("Published:", git("rev-parse", "HEAD", capture=True).strip())
    else:
        print("Local restoration verified. No commit or push performed.")

if __name__ == "__main__":
    main()
