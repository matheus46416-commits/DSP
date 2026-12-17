#!/usr/bin/env python3
"""Apply the user's exact 234 character heights to the live external catalog."""
import argparse
import collections
import json
import os
from pathlib import Path
import shutil
import tempfile

ROOT = Path(__file__).resolve().parents[1]
MAPPINGS = (("nocturne_target_heights.json", 197), ("extra_target_heights.json", 37))

def read_heights():
    heights = {}
    for filename, expected in MAPPINGS:
        pairs = json.loads((ROOT / "tools" / filename).read_text(encoding="utf-8"),
                           object_pairs_hook=lambda items: items)
        values = dict(pairs)
        if len(pairs) != expected or len(values) != expected or heights.keys() & values.keys():
            raise ValueError(f"Expected {expected} unique IDs in {filename}, without overlaps")
        heights.update(values)
    if len(heights) != 234:
        raise ValueError("Expected exactly 234 unique character IDs")
    for ident, value in heights.items():
        if not ident.isalnum() or type(value) is not int or not 48 <= value <= 260:
            raise ValueError(f"Invalid height entry: {ident}: {value}")
    return heights

def prepare(root, heights):
    catalog = root / "catalog/characters"
    missing = [ident for ident in heights if not (catalog / f"{ident}.json").is_file()]
    if missing:
        raise ValueError("Missing JSONs (nothing changed): " + ", ".join(missing))
    changes = []
    for ident, height in heights.items():
        path = catalog / f"{ident}.json"
        if path.is_symlink():
            raise ValueError(f"Refusing symbolic link: {path}")
        original = path.read_bytes()
        data = json.loads(original)
        if not isinstance(data, dict) or data.get("id") != ident or data.get("version") != 1:
            raise ValueError(f"Invalid character definition: {path}")
        previous = data.get("targetHeightPx")
        if type(previous) is int and previous == height:
            continue
        data["targetHeightPx"] = height
        updated = (json.dumps(data, ensure_ascii=False, indent=2) + "\n").encode("utf-8")
        changes.append((path, original, updated, previous, height))
    return changes

def atomic_write(path, content):
    fd, temp_name = tempfile.mkstemp(prefix="." + path.name + ".", dir=path.parent)
    temp = Path(temp_name)
    try:
        with os.fdopen(fd, "wb") as out:
            out.write(content)
        shutil.copymode(path, temp)
        os.replace(temp, path)
    finally:
        temp.unlink(missing_ok=True)

def apply(changes, backup_parent):
    if not changes:
        return None
    backup_parent.mkdir(parents=True, exist_ok=True)
    backup = Path(tempfile.mkdtemp(prefix="character-heights-", dir=backup_parent))
    for path, original, _, _, _ in changes:
        if path.read_bytes() != original:
            raise ValueError(f"File changed during preflight: {path}")
        shutil.copy2(path, backup / path.name)
    written = []
    try:
        for path, original, updated, _, _ in changes:
            if path.read_bytes() != original:
                raise ValueError(f"File changed during application: {path}")
            atomic_write(path, updated)
            written.append((path, original))
    except Exception:
        for path, original in reversed(written):
            atomic_write(path, original)
        raise
    return backup

def self_test(heights):
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        folder = root / "catalog/characters"
        folder.mkdir(parents=True)
        original_fields = {"version": 1, "targetHeightPx": 101,
                           "airborne": True, "sex": "object",
                           "visual": {"scale": 1.2}, "animationClips": {"idle": "b00"}}
        for ident in heights:
            (folder / f"{ident}.json").write_text(json.dumps(dict(original_fields, id=ident)), encoding="utf-8")
        unrelated = folder / "UnlistedOtherGame.json"
        unrelated.write_text(json.dumps(dict(original_fields, id="UnlistedOtherGame")), encoding="utf-8")
        omitted = folder / "UnlistedCharacter.json"
        omitted.write_text(json.dumps(dict(original_fields, id="UnlistedCharacter")), encoding="utf-8")
        untouched = {p: p.read_bytes() for p in (unrelated, omitted)}
        changes = prepare(root, heights)
        assert len(changes) == 234
        assert heights["CaveSpider"] == 74 and heights["DoomMarine"] == 132
        assert heights["HollowKnight"] == 94 and heights["EnderDragon"] == 235
        assert heights["Arahabaki"] == 144 and heights["Kagutsuchi"] == 240
        backup = apply(changes, root / "backup")
        assert len(list(backup.glob("*.json"))) == 234
        for ident, value in heights.items():
            assert json.loads((folder / f"{ident}.json").read_bytes()) == dict(original_fields, id=ident, targetHeightPx=value)
        assert all(p.read_bytes() == content for p, content in untouched.items())
        assert prepare(root, heights) == []
        missing = folder / "Pixie.json"
        missing.unlink()
        try:
            prepare(root, heights)
        except ValueError as error:
            assert "Pixie" in str(error)
        else:
            raise AssertionError("Missing JSON accepted")
        print("PASS: 234 exact heights, other fields untouched, backup, idempotence and missing-file preflight")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--apply", action="store_true", help="update all 234 local JSONs")
    modes.add_argument("--self-test", action="store_true", help="test with temporary synthetic JSONs only")
    args = parser.parse_args()
    heights = read_heights()
    if args.self_test:
        self_test(heights)
        return
    changes = prepare(ROOT, heights)
    for path, _, _, old, new in changes:
        print(f"{path.stem}: {old} -> {new} px")
    if args.apply:
        backup = apply(changes, Path.home() / "DSP-backups")
        # Verify the files that the live catalog actually reads.
        for ident, height in heights.items():
            data = json.loads((ROOT / "catalog/characters" / f"{ident}.json").read_bytes())
            if data.get("targetHeightPx") != height:
                raise ValueError(f"Verification failed: {ident}")
        print(f"Verified {len(heights)}/234 JSON heights; changed {len(changes)}.")
        if backup:
            print(f"Original JSON backups: {backup}")
        print("Restart DSP to load the updated heights. No rebuild needed.")
    else:
        print(f"234 matched; {len(changes)} pending; no files changed. Use --apply.")
    print("Heights: " + ", ".join(f"{h}px: {n}" for h, n in sorted(collections.Counter(heights.values()).items())))

if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as error:
        raise SystemExit(str(error))
