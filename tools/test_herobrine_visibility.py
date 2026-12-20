#!/usr/bin/env python3
"""Pixel-level native desktop regression, with a disposable DSP session.

Requires Pillow, NumPy and Tk on a real graphical X11/Windows desktop.
Each checkpoint is emitted by the production renderer regression; only
acknowledge it after the expected body, HP/SP and bottom-aligned item are
visible in an OS screenshot. No user's save or sprite files are modified.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def match_color(image, rect, color, monitor):
    import numpy as np
    mx, my, mw, mh = monitor
    height, width = image.shape[:2]
    sx, sy = width / mw, height / mh
    x, y, w, h = rect
    left = max(0, round((x - mx) * sx))
    top = max(0, round((y - my) * sy))
    right = min(width, round((x + w - mx) * sx))
    bottom = min(height, round((y + h - my) * sy))
    if right <= left or bottom <= top:
        return 0, None
    rgb = np.array([int(color[i:i+2], 16) for i in (1, 3, 5)], dtype=np.int16)
    crop = image[top:bottom, left:right].astype(np.int16)
    ys, xs = np.where(np.max(np.abs(crop - rgb), axis=2) <= 15)
    if not len(xs):
        return 0, None
    return len(xs), (left + int(xs.min()), top + int(ys.min()),
                     left + int(xs.max()), top + int(ys.max()))


def verify(image, manifest):
    failures = []
    monitor = manifest["monitor"]
    for entry in manifest["expected"]:
        name = entry["id"]
        count, box = match_color(image, entry["bounds"], entry["color"], monitor)
        if count < 40 or box is None or box[2] - box[0] < 4 or box[3] - box[1] < 8:
            failures.append(f"{name}: body/sprite not visible ({count} matching pixels)")
        if entry.get("floor") and (box is None or box[3] < image.shape[0] - 2):
            failures.append(f"{name}: visible sprite does not reach physical floor")
        if "hud" in entry:
            for label, color in (("HP", "#51f777"), ("SP", "#ca83ff")):
                count, hud_box = match_color(image, entry["hud"], color, monitor)
                if count < 8:
                    failures.append(f"{name}: {label} not visible ({count} pixels)")
                if label == "SP" and manifest.get("stage","").endswith("floor-hud") and entry["hud"][1] + entry["hud"][3] == monitor[1] + monitor[3]:
                    # The bitmap glyphs end two logical pixels above the
                    # black panel edge; permit DPI rounding, not a dock gap.
                    tolerance = max(4, round(4 * image.shape[0]/monitor[3]))
                    if hud_box is None or hud_box[3] < image.shape[0] - tolerance:
                        failures.append(f"{name}: SP too far above physical floor")
    return failures


def self_test():
    import numpy as np
    img = np.zeros((100, 150, 3), dtype=np.uint8)
    img[10:50, 10:30] = [35, 160, 90]
    img[53:58, 10:30] = [81, 247, 119]
    img[61:66, 10:30] = [202, 131, 255]
    img[80:100, 120:140] = [230, 173, 40]
    manifest = {"monitor": [0, 0, 150, 100], "expected": [
        {"id": "character", "bounds": [0, 0, 60, 70], "color": "#23a05a",
         "hud": [4, 50, 50, 20]},
        {"id": "item", "bounds": [110, 70, 40, 30], "color": "#e6ad28", "floor": True}]}
    assert not verify(img, manifest)
    missing = img.copy()
    missing[10:50, 10:30] = 0
    assert any("body/sprite" in x for x in verify(missing, manifest))
    missing = img.copy()
    missing[61:66, 10:30] = 0
    assert any("SP not visible" in x for x in verify(missing, manifest))
    missing = img.copy()
    missing[98:100] = 0
    assert any("physical floor" in x for x in verify(missing, manifest))
    print("Vision detector self-test passed (body, HUD, item floor and negative cases).")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build", default="build-linux")
    parser.add_argument("--output", default="native-herobrine-vision")
    parser.add_argument("--rounds", type=int, default=2, choices=range(1, 11))
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    try:
        import numpy as np
        from PIL import ImageGrab
        if args.self_test:
            self_test()
            return 0
        import tkinter as tk
    except ImportError as exc:
        print(f"SKIP: missing vision dependency: {exc}", file=sys.stderr)
        return 77
    if sys.platform.startswith("linux") and not os.environ.get("DISPLAY"):
        print("SKIP: requires a graphical X11 display", file=sys.stderr)
        return 77
    if os.environ.get("QT_QPA_PLATFORM", "").split(":")[0] in ("offscreen", "minimal"):
        print("SKIP: native screenshots require a real desktop", file=sys.stderr)
        return 77
    target = Path(args.build).resolve()
    executable = "dsp-desktop-tests.exe" if os.name == "nt" else "dsp-desktop-tests"
    binary = next((p for p in (target / executable, target / "Release" / executable,
                               target / "Debug" / executable) if p.is_file()), None)
    if binary is None:
        parser.error(f"Compile dsp-desktop-tests first in {target}")
    output = Path(args.output).resolve()
    output.mkdir(parents=True, exist_ok=True)
    try:
        root = tk.Tk()
        root.configure(background="#242424")
        root.attributes("-fullscreen", True)
        root.update()
        time.sleep(.4)
        root.update()
        initial = ImageGrab.grab().convert("RGB")
    except Exception as exc:
        print(f"SKIP: desktop capture unavailable: {exc}", file=sys.stderr)
        return 77
    # An isolated neutral backdrop avoids matching wallpaper or desktop icons.
    # The test does not iconify other applications, and closes this backdrop.
    initial.save(output / "00-background.png")
    base = np.asarray(initial)
    mid = base[base.shape[0]//8:-base.shape[0]//8, base.shape[1]//8:-base.shape[1]//8]
    if mid.size == 0 or np.mean(np.max(np.abs(mid.astype(np.int16) - 36), axis=2) <= 4) < .95:
        root.destroy()
        print("FAIL: neutral test backdrop not visible; close overlapping applications first", file=sys.stderr)
        return 1
    proc = None
    seen = set()
    try:
        with tempfile.TemporaryDirectory(prefix="dsp-vision-") as probe:
            env = dict(os.environ, DSP_VISUAL_PROBE_DIR=probe,
                       DSP_VISIBILITY_ROUNDS=str(args.rounds))
            with (output / "dsp.log").open("w", encoding="utf-8") as log:
                proc = subprocess.Popen([str(binary), "--presentation-regression",
                                         "herobrine-visibility"],
                                        cwd=str(binary.parent), env=env,
                                        stdout=log, stderr=subprocess.STDOUT)
                deadline = time.monotonic() + 90 + args.rounds * 30
                while proc.poll() is None and time.monotonic() < deadline:
                    root.update()
                    for path in sorted(Path(probe).glob("*.json")):
                        if path.stem in seen:
                            continue
                        manifest = json.loads(path.read_text(encoding="utf-8"))
                        monitor = manifest["monitor"]
                        # Pillow captures the primary monitor on Windows, and
                        # the X root on Linux. Require an equivalent aspect ratio
                        # rather than silently validating the wrong monitor.
                        timeout = time.monotonic() + 10
                        errors = ["no screenshot"]
                        while time.monotonic() < timeout:
                            root.update()
                            capture = ImageGrab.grab().convert("RGB")
                            img = np.asarray(capture)
                            if abs(img.shape[1]/img.shape[0] - monitor[2]/monitor[3]) > .03:
                                raise RuntimeError("Use a single monitor for this native test")
                            errors = verify(img, manifest)
                            capture.save(output / (path.stem + ".png"))
                            if not errors:
                                break
                            time.sleep(.15)
                        (output / path.name).write_text(json.dumps(manifest, indent=2), encoding="utf-8")
                        if errors:
                            raise RuntimeError(f"{path.stem}: {'; '.join(errors)}")
                        (path.with_suffix(".ack")).touch()
                        seen.add(path.stem)
                        print(f"PASS {path.stem}", flush=True)
                    time.sleep(.05)
                if proc.poll() is None:
                    raise RuntimeError("DSP regression timed out")
                expected_count = 1 + args.rounds * 4 + 1 + 3
                if proc.returncode or len(seen) != expected_count:
                    raise RuntimeError(f"DSP exit={proc.returncode}; verified {len(seen)}/{expected_count} checkpoints")
    except Exception as exc:
        print(f"FAIL: {exc}; artifacts: {output}", file=sys.stderr)
        return 1
    finally:
        if proc is not None and proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
        root.destroy()
    print(f"PASS: {len(seen)} native screenshots; artifacts: {output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
