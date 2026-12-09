#!/usr/bin/env python3
"""Suggest reference heights for external definitions; dry-run unless --apply."""
import argparse
import json
import re
import shutil
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

def references(root):
    result = {}
    for line in (root/"docs/ESCALAS.md").read_text(encoding="utf-8").splitlines():
        columns = [part.strip() for part in line.strip("|").split("|")]
        if len(columns) != 4:
            continue
        match = re.match(r"^(\d+(?:\.\d+)?)\s*(.*)$", columns[1])
        if not match:
            continue
        value = float(match.group(1))
        if match.group(2).startswith("u."):
            value *= 1.8/56
        result[columns[0]] = value
    return result

def compressed_height(reference):
    # Interpolate the desktop presentation, not real-world anatomical size.
    points = [(0., 48), (.4, 72), (.55, 80), (1.0, 100),
              (1.8, 140), (2.7, 190), (3.6, 235), (4.8, 260)]
    for (a, h1), (b, h2) in zip(points, points[1:]):
        if reference <= b:
            return int(round(h1+(h2-h1)*(max(a,reference)-a)/(b-a)))
    return 260

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apply", action="store_true", help="write proposed heights to individual JSONs")
    args=parser.parse_args()
    refs=references(ROOT)
    changes=[]
    for path in sorted((ROOT/"catalog/characters").glob("*.json")):
        data=json.loads(path.read_text(encoding="utf-8"))
        if "targetHeightPx" in data:
            continue
        ident=data["id"]
        known=ident in refs
        height=compressed_height(refs[ident]) if known else 140
        print(f"{ident}: {height} px ({'ESCALAS.md' if known else 'provisional default'})")
        data["targetHeightPx"]=height
        data.pop("size", None)
        changes.append((path,data))
    if not args.apply:
        print(f"{len(changes)} proposals; no files changed. Use --apply to save.")
        return
    if not changes:
        print("All active definitions already have a height.")
        return
    backup_root=Path.home()/"DSP-backups"
    backup_root.mkdir(exist_ok=True,parents=True)
    backup=Path(tempfile.mkdtemp(prefix="character-heights-",dir=backup_root))
    for path,data in changes:
        shutil.copy2(path,backup/path.name)
        path.write_text(json.dumps(data,ensure_ascii=False,indent=2)+"\n",encoding="utf-8")
    print(f"Updated {len(changes)} definitions. Original files: {backup}")
    print("Restart DSP to apply. Unknown lore references used a provisional 140px.")

if __name__=="__main__":
    main()
